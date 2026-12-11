#include "DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QList>
#include <QVariant>

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initDatabase(const QString &dbPath)
{
    // On recupere la connection par defaur si elle est deja ouverte.
    if (QSqlDatabase::contains(QSqlDatabase::defaultConnection)) {
        m_db = QSqlDatabase::database(QSqlDatabase::defaultConnection, false);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE");
    }

    if (m_db.isOpen()) m_db.close();
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        return false;
    }

    // On a besoin d'active manuellement les cles etrangeres cote SQLite
    if (!executeQuery("PRAGMA foreign_keys = ON;")) {
        return false;
    }

    QSqlQuery version(m_db);
    if (!version.exec("PRAGMA user_version;") || !version.next()) {
        m_lastError = version.lastError().text();
        return false;
    }
    const int numeroVersion = version.value(0).toInt();
    version.finish();
    constexpr int VersionSchema = 2;
    if (numeroVersion > VersionSchema) {
        m_lastError = QStringLiteral("Base créée par une version plus récente de Cashflood.");
        return false;
    }
    const bool migrationNecessaire = numeroVersion < VersionSchema;
    if (migrationNecessaire && !executeQuery("PRAGMA foreign_keys = OFF;")) {
        return false;
    }
    if (!beginTransaction()) {
        const QString erreur = m_lastError;
        if (migrationNecessaire && !executeQuery("PRAGMA foreign_keys = ON;")) {
            return false;
        }
        m_lastError = erreur;
        return false;
    }
    if (!createTables() || !migrerSchema(numeroVersion) || !insererDonneesParDefaut() ||
        !executeQuery("PRAGMA user_version = 2;") || !commitTransaction()) {
        const QString erreur = m_lastError;
        if (!rollbackTransaction()) {
            return false;
        }
        if (migrationNecessaire && !executeQuery("PRAGMA foreign_keys = ON;")) {
            return false;
        }
        m_lastError = erreur;
        return false;
    }
    if (migrationNecessaire && !executeQuery("PRAGMA foreign_keys = ON;")) {
        return false;
    }
    return true;
}

bool DatabaseManager::possedeColonne(const QString &table, const QString &colonne, bool &presente)
{
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("PRAGMA table_info(") + table + QStringLiteral(");"))) {
        m_lastError = q.lastError().text();
        return false;
    }
    presente = false;
    while (q.next()) {
        if (q.value(1).toString() == colonne) presente = true;
    }
    return true;
}

bool DatabaseManager::migrerSchema(int numeroVersion)
{
    // Schéma historique de novembre : ajouts sans effacer les données.
    bool presente = false;
    if (!possedeColonne("accounts", "couleur", presente)) return false;
    if (!presente && !executeQuery("ALTER TABLE accounts ADD COLUMN couleur TEXT;")) return false;
    if (!possedeColonne("accounts", "ordre", presente)) return false;
    if (!presente && (!executeQuery("ALTER TABLE accounts ADD COLUMN ordre INTEGER NOT NULL DEFAULT 0;") ||
                      !executeQuery("UPDATE accounts SET ordre = id;"))) return false;
    if (!possedeColonne("categories", "type", presente)) return false;
    if (!presente) {
        if (!executeQuery("ALTER TABLE categories ADD COLUMN type TEXT NOT NULL DEFAULT 'depense' CHECK (type IN ('depense', 'revenu'));")) return false;
        if (!executeQuery("UPDATE categories SET type = 'revenu' WHERE EXISTS (SELECT 1 FROM transactions t WHERE t.category_id = categories.id AND t.type IN ('revenu', 'approvisionnement')) AND NOT EXISTS (SELECT 1 FROM transactions t WHERE t.category_id = categories.id AND t.type = 'depense');")) return false;
    }
    if (!possedeColonne("transactions", "recurrence_id", presente)) return false;
    if (!presente && !executeQuery("ALTER TABLE transactions ADD COLUMN recurrence_id INTEGER REFERENCES recurrences(id) ON DELETE SET NULL;")) return false;

    // Conserver les ancrages après février ou une année non bissextile.
    if (!possedeColonne("recurrences", "jour_semaine", presente)) return false;
    if (!presente && (!executeQuery("ALTER TABLE recurrences ADD COLUMN jour_semaine INTEGER;") ||
        !executeQuery("UPDATE recurrences SET jour_semaine = ((CAST(strftime('%w', prochaine_date) AS INTEGER)+6)%7)+1;"))) return false;
    if (!possedeColonne("recurrences", "jour_mois", presente)) return false;
    if (!presente && (!executeQuery("ALTER TABLE recurrences ADD COLUMN jour_mois INTEGER;") ||
        !executeQuery("UPDATE recurrences SET jour_mois = CAST(strftime('%d', prochaine_date) AS INTEGER);"))) return false;
    if (!possedeColonne("recurrences", "mois_annee", presente)) return false;
    if (!presente && (!executeQuery("ALTER TABLE recurrences ADD COLUMN mois_annee INTEGER;") ||
        !executeQuery("UPDATE recurrences SET mois_annee = CAST(strftime('%m', prochaine_date) AS INTEGER);"))) return false;

    if (!executeQuery("CREATE INDEX IF NOT EXISTS idx_transactions_recurrence_date ON transactions(recurrence_id,date);")) return false;
    // Ancien modèle : un budget par catégorie. Préserver les IDs, dates et plafonds.
    bool ancienBudget = false;
    if (!possedeColonne("budgets", "category_id", ancienBudget)) return false;
    if (ancienBudget) {
        const QStringList sql = {
            "CREATE TEMP TABLE cashflood_liens_migration (budget_id INTEGER, category_id INTEGER, PRIMARY KEY(budget_id, category_id));",
            "INSERT OR IGNORE INTO cashflood_liens_migration SELECT budget_id, category_id FROM budget_categories;",
            "INSERT OR IGNORE INTO cashflood_liens_migration SELECT id, category_id FROM budgets;",
            "CREATE TABLE cashflood_budgets_migration (id INTEGER PRIMARY KEY AUTOINCREMENT, nom TEXT NOT NULL, plafond INTEGER NOT NULL, periode TEXT NOT NULL DEFAULT 'mensuelle' CHECK (periode IN ('hebdomadaire','mensuelle','annuelle')), date_debut DATE NOT NULL, date_fin DATE NOT NULL, seuil_alerte INTEGER NOT NULL DEFAULT 80);",
            "INSERT INTO cashflood_budgets_migration (id, nom, plafond, periode, date_debut, date_fin) SELECT b.id, 'Budget ' || b.id || ' - ' || COALESCE(c.nom, ''), b.plafond, CASE WHEN julianday(b.date_fin)-julianday(b.date_debut) BETWEEN 0 AND 6 THEN 'hebdomadaire' WHEN julianday(b.date_fin)-julianday(b.date_debut) >= 364 THEN 'annuelle' ELSE 'mensuelle' END, b.date_debut, b.date_fin FROM budgets b LEFT JOIN categories c ON c.id=b.category_id;",
            "DROP TABLE budget_categories;",
            "DROP TABLE budgets;",
            "ALTER TABLE cashflood_budgets_migration RENAME TO budgets;",
            "CREATE TABLE budget_categories (budget_id INTEGER NOT NULL REFERENCES budgets(id) ON DELETE CASCADE, category_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE CASCADE, PRIMARY KEY (budget_id, category_id));",
            "INSERT INTO budget_categories SELECT budget_id, category_id FROM cashflood_liens_migration;",
            "DROP TABLE cashflood_liens_migration;"
        };
        for (const QString &requete : sql) if (!executeQuery(requete)) return false;
    }
    if (numeroVersion < 2) {
        QSqlQuery types(m_db);
        if (!types.exec(
                "SELECT 1 FROM categories WHERE type NOT IN ('depense', 'revenu', 'approvisionnement') "
                "UNION ALL SELECT 1 FROM recurrences WHERE type NOT IN ('depense', 'revenu', 'approvisionnement') "
                "UNION ALL SELECT 1 FROM transactions WHERE type NOT IN ('depense', 'revenu', 'approvisionnement') "
                "LIMIT 1;")) {
            m_lastError = types.lastError().text();
            return false;
        }
        if (types.next()) {
            m_lastError = QStringLiteral(
                "Migration refusée : la base contient un type de transaction non pris en charge.");
            return false;
        }

        // Schema v2 persists income as "revenu" and preserves existing IDs and links.
        const QStringList sql = {
            "CREATE TABLE categories_revenu_migration (id INTEGER PRIMARY KEY AUTOINCREMENT, nom TEXT NOT NULL, couleur TEXT, type TEXT NOT NULL DEFAULT 'depense' CHECK (type IN ('depense', 'revenu')));",
            "INSERT INTO categories_revenu_migration (id, nom, couleur, type) SELECT id, nom, couleur, CASE WHEN type = 'approvisionnement' THEN 'revenu' ELSE type END FROM categories;",
            "DROP TABLE categories;",
            "ALTER TABLE categories_revenu_migration RENAME TO categories;",
            "CREATE TABLE recurrences_revenu_migration (id INTEGER PRIMARY KEY AUTOINCREMENT, nom TEXT NOT NULL, montant INTEGER NOT NULL, type TEXT NOT NULL CHECK (type IN ('depense', 'revenu')), account_id INTEGER NOT NULL, category_id INTEGER NOT NULL, frequence TEXT NOT NULL CHECK (frequence IN ('quotidienne', 'hebdomadaire', 'mensuelle', 'annuelle')), intervalle INTEGER NOT NULL DEFAULT 1, prochaine_date DATE NOT NULL, date_fin DATE, active INTEGER NOT NULL DEFAULT 1, jour_semaine INTEGER, jour_mois INTEGER, mois_annee INTEGER, FOREIGN KEY (account_id) REFERENCES accounts(id) ON DELETE CASCADE, FOREIGN KEY (category_id) REFERENCES categories(id) ON DELETE RESTRICT);",
            "INSERT INTO recurrences_revenu_migration (id, nom, montant, type, account_id, category_id, frequence, intervalle, prochaine_date, date_fin, active, jour_semaine, jour_mois, mois_annee) SELECT id, nom, montant, CASE WHEN type = 'approvisionnement' THEN 'revenu' ELSE type END, account_id, category_id, frequence, intervalle, prochaine_date, date_fin, active, jour_semaine, jour_mois, mois_annee FROM recurrences;",
            "DROP TABLE recurrences;",
            "ALTER TABLE recurrences_revenu_migration RENAME TO recurrences;",
            "CREATE TABLE transactions_revenu_migration (id INTEGER PRIMARY KEY AUTOINCREMENT, date DATE NOT NULL, time VARCHAR(5), nom VARCHAR(255) NOT NULL, description TEXT, montant INTEGER NOT NULL, category_id INTEGER NOT NULL, account_id INTEGER NOT NULL, type VARCHAR(20) NOT NULL CHECK (type IN ('depense', 'revenu')), recurrence_id INTEGER, FOREIGN KEY (category_id) REFERENCES categories(id) ON DELETE RESTRICT, FOREIGN KEY (account_id) REFERENCES accounts(id) ON DELETE CASCADE, FOREIGN KEY (recurrence_id) REFERENCES recurrences(id) ON DELETE SET NULL);",
            "INSERT INTO transactions_revenu_migration (id, date, time, nom, description, montant, category_id, account_id, type, recurrence_id) SELECT id, date, time, nom, description, montant, category_id, account_id, CASE WHEN type = 'approvisionnement' THEN 'revenu' ELSE type END, recurrence_id FROM transactions;",
            "DROP TABLE transactions;",
            "ALTER TABLE transactions_revenu_migration RENAME TO transactions;",
            "CREATE INDEX IF NOT EXISTS idx_transactions_date ON transactions(date);",
            "CREATE INDEX IF NOT EXISTS idx_transactions_account ON transactions(account_id);",
            "CREATE INDEX IF NOT EXISTS idx_transactions_recurrence_date ON transactions(recurrence_id, date);"
        };
        for (const QString &requete : sql) {
            if (!executeQuery(requete)) return false;
        }
    }
    QSqlQuery q(m_db);
    if (!q.exec("PRAGMA foreign_key_check;")) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (q.next()) {
        m_lastError = QStringLiteral("Migration refusée : relation invalide dans %1.").arg(q.value(0).toString());
        return false;
    }
    return true;
}

bool DatabaseManager::isOpen() const
{
    return m_db.isValid() && m_db.isOpen();
}

bool DatabaseManager::resetAllData(bool garderCategories)
{
    if (!isOpen()) {
        m_lastError = "La base de données n'est pas ouverte.";
        return false;
    }

    // Ordre important : d'abord les tables qui pointent vers les autres
    QStringList tables = {
        "transaction_etiquettes", "transactions", "budget_categories", "budgets",
        "recurrences", "bourse_cache", "cours_bourse", "actions_suivies", "accounts"
    };
    if (!garderCategories) {
        tables << "etiquettes" << "categories";
    }

    if (!beginTransaction()) {
        return false;
    }

    const auto annuler = [this]() -> bool {
        const QString erreur = m_lastError;
        rollbackTransaction();
        m_lastError = erreur;
        return false;
    };
    for (const QString &table : tables) {
        if (!executeQuery("DELETE FROM " + table + ";")) return annuler();
    }

    // Remet les compteurs d'identifiants a zero pour les tables videes
    if (!executeQuery("DELETE FROM sqlite_sequence WHERE name IN ('" + tables.join("', '") + "');")) {
        return annuler();
    }

    // Les catégories par défaut sont recréées AVANT le commit du reset.
    if (!insererDonneesParDefaut() || !commitTransaction()) return annuler();
    return true;
}

bool DatabaseManager::beginTransaction()
{
    if (!isOpen()) {
        m_lastError = "La base de données n'est pas ouverte.";
        return false;
    }

    if (!m_db.transaction()) {
        m_lastError = m_db.lastError().text();
        return false;
    }

    m_lastError.clear();
    return true;
}

bool DatabaseManager::commitTransaction()
{
    if (!isOpen()) {
        m_lastError = "La base de données n'est pas ouverte.";
        return false;
    }

    if (!m_db.commit()) {
        m_lastError = m_db.lastError().text();
        return false;
    }

    m_lastError.clear();
    return true;
}

bool DatabaseManager::rollbackTransaction()
{
    if (!isOpen()) {
        return false;
    }

    if (!m_db.rollback()) {
        m_lastError = m_db.lastError().text();
        return false;
    }

    m_lastError.clear();
    return true;
}

QSqlDatabase DatabaseManager::database() const
{
    return m_db;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

bool DatabaseManager::createTables()
{
    // Ordre respectant les clés étrangères
    const QStringList tables = {
        R"(
            CREATE TABLE IF NOT EXISTS accounts (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                nom TEXT NOT NULL,
                type_de_compte TEXT NOT NULL,
                solde_initial INTEGER NOT NULL DEFAULT 0,
                couleur TEXT,
                ordre INTEGER NOT NULL DEFAULT 0
            );
        )",
        R"(
            CREATE TABLE IF NOT EXISTS categories (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                nom TEXT NOT NULL,
                couleur TEXT,
                type TEXT NOT NULL DEFAULT 'depense' CHECK (type in ('depense', 'revenu'))
            );
        )",
        R"(
            CREATE TABLE IF NOT EXISTS etiquettes(
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                nom TEXT NOT NULL UNIQUE,
                couleur TEXT
            );
        )",
        R"(
            CREATE TABLE IF NOT EXISTS recurrences (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                nom TEXT NOT NULL,
                montant INTEGER NOT NULL,
                type TEXT NOT NULL CHECK (type IN ('depense', 'revenu')),
                account_id INTEGER NOT NULL,
                category_id INTEGER NOT NULL,
                frequence TEXT NOT NULL CHECK (frequence IN ('quotidienne', 'hebdomadaire', 'mensuelle', 'annuelle')),
                intervalle INTEGER NOT NULL DEFAULT 1,
                prochaine_date DATE NOT NULL,
                date_fin DATE,
                active INTEGER NOT NULL DEFAULT 1,
                FOREIGN KEY (account_id) REFERENCES accounts(id) ON DELETE CASCADE,
                FOREIGN KEY (category_id) REFERENCES categories(id) ON DELETE RESTRICT
            );
        )",

        R"(
                CREATE TABLE IF NOT EXISTS transactions (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    date DATE NOT NULL,
                    time VARCHAR(5),
                    nom VARCHAR(255) NOT NULL,
                    description TEXT,
                    montant INTEGER NOT NULL,
                    category_id INTEGER NOT NULL,
                    account_id INTEGER NOT NULL,
                    type VARCHAR(20) NOT NULL CHECK (type IN ('depense', 'revenu')),
                    recurrence_id INTEGER,
                    FOREIGN KEY (category_id) REFERENCES categories(id) ON DELETE RESTRICT,
                    FOREIGN KEY (account_id) REFERENCES accounts(id) ON DELETE CASCADE,
                    FOREIGN KEY (recurrence_id) REFERENCES recurrences(id) ON DELETE SET NULL
                );
        )",
        R"(
                CREATE TABLE IF NOT EXISTS transaction_etiquettes (
                    transaction_id INTEGER NOT NULL,
                    etiquette_id INTEGER NOT NULL,
                    PRIMARY KEY (transaction_id, etiquette_id),
                    FOREIGN KEY (transaction_id) REFERENCES transactions(id) ON DELETE CASCADE,
                    FOREIGN KEY (etiquette_id) REFERENCES etiquettes(id) ON DELETE CASCADE
                );
        )",
        R"(
                CREATE TABLE IF NOT EXISTS budgets (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    nom TEXT NOT NULL,
                    plafond INTEGER NOT NULL,
                    periode TEXT NOT NULL DEFAULT 'mensuelle' CHECK (periode IN ('hebdomadaire', 'mensuelle', 'annuelle')),
                    date_debut DATE NOT NULL,
                    date_fin DATE NOT NULL,
                    seuil_alerte INTEGER NOT NULL DEFAULT 80
                );

        )",
        R"(
                CREATE TABLE IF NOT EXISTS budget_categories (
                    budget_id INTEGER NOT NULL,
                    category_id INTEGER NOT NULL,
                    PRIMARY KEY (budget_id, category_id),
                    FOREIGN KEY (budget_id) REFERENCES budgets(id) ON DELETE CASCADE,
                    FOREIGN KEY (category_id) REFERENCES categories(id) ON DELETE CASCADE
                );

        )",
        R"(
                CREATE TABLE IF NOT EXISTS actions_suivies (
                    symbole TEXT PRIMARY KEY,
                    nom TEXT,
                    ordre INTEGER NOT NULL DEFAULT 0
                );
        )",
        R"(
                CREATE TABLE IF NOT EXISTS cours_bourse (
                    symbole TEXT NOT NULL,
                    date DATE NOT NULL,
                    ouverture REAL,
                    plus_haut REAL,
                    plus_bas REAL,
                    cloture REAL NOT NULL,
                    volume INTEGER,
                    PRIMARY KEY (symbole, date),
                    FOREIGN KEY (symbole) REFERENCES actions_suivies(symbole) ON DELETE CASCADE
                );
        )",
        R"(
                CREATE TABLE IF NOT EXISTS bourse_cache (
                    symbole TEXT PRIMARY KEY REFERENCES actions_suivies(symbole) ON DELETE CASCADE,
                    place TEXT, devise TEXT, source TEXT, reception TEXT,
                    cours REAL, variation_abs REAL, variation_pct REAL
                );
        )",
        R"(CREATE TABLE IF NOT EXISTS bourse_initialisation (id INTEGER PRIMARY KEY CHECK(id = 1));)",
        R"(
                INSERT OR IGNORE INTO actions_suivies(symbole, nom, ordre)
                SELECT 'AAPL', 'Apple', 0 WHERE NOT EXISTS (SELECT 1 FROM bourse_initialisation)
                UNION ALL SELECT 'MSFT', 'Microsoft', 1 WHERE NOT EXISTS (SELECT 1 FROM bourse_initialisation)
                UNION ALL SELECT 'TSLA', 'Tesla', 2 WHERE NOT EXISTS (SELECT 1 FROM bourse_initialisation)
                UNION ALL SELECT 'NVDA', 'NVIDIA', 3 WHERE NOT EXISTS (SELECT 1 FROM bourse_initialisation);
        )",
        R"(INSERT OR IGNORE INTO bourse_initialisation(id) VALUES (1);)",
        R"(
                CREATE INDEX IF NOT EXISTS idx_transactions_date ON transactions(date);

        )",
        R"(
                CREATE INDEX IF NOT EXISTS idx_transactions_account ON transactions(account_id);

        )"

    };

    for (const QString &sql : tables) {
        if (!executeQuery(sql)) {
            return false;
        }
    }

    return true;
}

bool DatabaseManager::insererDonneesParDefaut()
{
    // 1. Si des categories existent deja, on ne fait rien (sinon doublons a chaque lancement)
    QSqlQuery compte(m_db);
    if (!compte.exec("SELECT COUNT(*) FROM categories;") || !compte.next()) {
        m_lastError = compte.lastError().text();
        return false;
    }
    if (compte.value(0).toInt() > 0) {
        return true;
    }

    // 2. Sinon, on insere les categories par defaut : { nom, type, couleur }
    struct CategorieParDefaut { const char *nom; const char *type; const char *couleur; };
    const QList<CategorieParDefaut> categories = {
        { "Alimentation",  "depense",           "#0F766E" },
        { "Logement",      "depense",           "#1D4ED8" },
        { "Transport",     "depense",           "#D97706" },
        { "Factures",      "depense",           "#7C3AED" },
        { "Communication", "depense",           "#DB2777" },
        { "Loisirs",       "depense",           "#65A30D" },
        { "Santé",         "depense",           "#DC2626" },
        { "Autre",         "depense",           "#5B6B6A" },
        { "Salaire",       "revenu",           "#047857" },
        { "Freelance",     "revenu",           "#0891B2" },
        { "Cadeaux reçus", "revenu",           "#9333EA" }
    };

    compte.finish();
    // Le demandeur (initialisation ou reset) possède la transaction SQL.
    QSqlQuery insertion(m_db);
    insertion.prepare("INSERT INTO categories (nom, type, couleur) VALUES (:nom, :type, :couleur);");
    for (const CategorieParDefaut &c : categories) {
        insertion.bindValue(":nom", QString::fromUtf8(c.nom));
        insertion.bindValue(":type", QString::fromUtf8(c.type));
        insertion.bindValue(":couleur", QString::fromUtf8(c.couleur));
        if (!insertion.exec()) {
            m_lastError = insertion.lastError().text();
            return false;
        }
    }

    return true;
}

bool DatabaseManager::executeQuery(const QString &sql)
{
    if (!isOpen()) {
        m_lastError = "La base de données n'est pas ouverte.";
        return false;
    }

    QSqlQuery query(m_db);
    if (!query.exec(sql)) {
        m_lastError = query.lastError().text();
        return false;
    }

    m_lastError.clear();
    return true;
}

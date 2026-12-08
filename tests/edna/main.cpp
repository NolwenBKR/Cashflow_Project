#include <QCoreApplication>
#include <QTemporaryDir>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QFile>
#include <QDebug>
#include <cstdlib>
#include "../../src/database/DatabaseManager.h"
#include "../../src/core/services/ImportExportService.h"

static void check(bool ok, const QString &message)
{
    if (!ok) { qCritical().noquote() << "ECHEC:" << message; std::exit(1); }
    qInfo().noquote() << "OK:" << message;
}
static void sql(const QString &s, QSqlDatabase db = QSqlDatabase::database())
{
    QSqlQuery q(db);
    if (!q.exec(s)) { qCritical().noquote() << s << q.lastError().text(); std::exit(1); }
}
static qint64 nombre(const QString &s)
{
    QSqlQuery q;
    if (!q.exec(s) || !q.next()) { qCritical() << s << q.lastError(); std::exit(1); }
    return q.value(0).toLongLong();
}
static void legacy(const QString &path)
{
    {
        auto db = QSqlDatabase::addDatabase("QSQLITE", "legacy_fixture");
        db.setDatabaseName(path);
        check(db.open(), "Ouverture fixture historique");
        sql("CREATE TABLE accounts(id INTEGER PRIMARY KEY AUTOINCREMENT, nom VARCHAR(255) NOT NULL, solde INTEGER NOT NULL DEFAULT 0, solde_initial INTEGER NOT NULL DEFAULT 0, type_de_compte TEXT NOT NULL)",db);
        sql("CREATE TABLE categories(id INTEGER PRIMARY KEY AUTOINCREMENT, nom VARCHAR(255) NOT NULL, couleur VARCHAR(7))",db);
        sql("CREATE TABLE budgets(id INTEGER PRIMARY KEY AUTOINCREMENT, plafond INTEGER NOT NULL, avancement INTEGER NOT NULL DEFAULT 0, category_id INTEGER NOT NULL, date_debut DATE NOT NULL, date_fin DATE NOT NULL, FOREIGN KEY(category_id) REFERENCES categories(id) ON DELETE CASCADE)",db);
        sql("CREATE TABLE transactions(id INTEGER PRIMARY KEY AUTOINCREMENT, date DATE NOT NULL, time VARCHAR(5), nom VARCHAR(255) NOT NULL, description TEXT, montant INTEGER NOT NULL, category_id INTEGER NOT NULL, account_id INTEGER NOT NULL, type VARCHAR(20) NOT NULL CHECK(type IN ('depense','approvisionnement')), FOREIGN KEY(category_id) REFERENCES categories(id) ON DELETE RESTRICT, FOREIGN KEY(account_id) REFERENCES accounts(id) ON DELETE CASCADE)",db);
        sql("INSERT INTO accounts(id,nom,solde_initial,type_de_compte) VALUES(17,'Ancien compte',50000,'Espèces')",db);
        sql("INSERT INTO categories(id,nom,couleur) VALUES(19,'Ancien revenu','#047857')",db);
        sql("INSERT INTO budgets(id,plafond,category_id,date_debut,date_fin) VALUES(23,25000,19,'2026-12-01','2026-12-31')",db);
        sql("INSERT INTO transactions(id,date,nom,montant,category_id,account_id,type) VALUES(29,'2026-12-08','Ancienne opération',4000,19,17,'approvisionnement')",db);
        db.close();
    }
    QSqlDatabase::removeDatabase("legacy_fixture");
}
int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);
    QTemporaryDir dir;
    check(dir.isValid(), "Répertoire temporaire isolé");
    const QString path = dir.filePath("test.db");
    const bool ancien = app.arguments().contains("--legacy");
    if (ancien) legacy(path);
    auto &base = DatabaseManager::instance();
    const bool ouvert = base.initDatabase(path);
    check(ouvert, "Initialisation : " + base.lastError());
    check(nombre("PRAGMA user_version") == 1, "Version du schéma = 1");
    check(nombre("SELECT COUNT(*) FROM pragma_foreign_key_check") == 0, "Intégrité référentielle");
    if (ancien) {
        check(nombre("SELECT COUNT(*) FROM accounts WHERE id=17 AND solde_initial=50000 AND ordre=17") == 1,"Compte historique préservé");
        check(nombre("SELECT COUNT(*) FROM transactions WHERE id=29 AND montant=4000 AND recurrence_id IS NULL") == 1,"Transaction historique préservée");
        check(nombre("SELECT COUNT(*) FROM categories WHERE id=19 AND type='approvisionnement'") == 1,"Type historique inféré");
        check(nombre("SELECT COUNT(*) FROM budgets WHERE id=23 AND plafond=25000 AND periode='mensuelle'") == 1,"Budget historique migré");
        check(nombre("SELECT COUNT(*) FROM budget_categories WHERE budget_id=23 AND category_id=19") == 1,"Lien du budget préservé");
        base.database().close();
        check(base.initDatabase(path),"Réouverture après migration");
        check(nombre("SELECT COUNT(*) FROM transactions WHERE id=29") == 1,"Migration idempotente");
    }
    check(base.resetAllData(false),"Réinitialisation initiale complète");
    check(nombre("SELECT COUNT(*) FROM categories") == 11,"11 catégories par défaut");
    sql("INSERT INTO accounts(nom,type_de_compte,solde_initial,ordre) VALUES('Compte recette','Espèces',50000,0)");
    sql("INSERT INTO transactions(date,nom,description,montant,category_id,account_id,type) SELECT '2026-12-08','Courses; \"marché\"','Achat café',15000,c.id,a.id,'depense' FROM categories c,accounts a WHERE c.nom='Alimentation' AND a.nom='Compte recette'");
    sql("INSERT INTO transactions(date,nom,description,montant,category_id,account_id,type) SELECT date,nom,description,montant,category_id,account_id,type FROM transactions");
    sql("INSERT INTO transactions(date,nom,description,montant,category_id,account_id,type) SELECT '2026-12-08','Salaire','Décembre',100000,c.id,a.id,'approvisionnement' FROM categories c,accounts a WHERE c.nom='Salaire' AND a.nom='Compte recette'");
    ImportExportService service;
    const auto choix = ImportExportService::CategorieInconnue::Creer;
    QString erreur;
    const QDate jour(2026,12,8);
    for (auto format : {ImportExportService::Format::Csv,ImportExportService::Format::Json,ImportExportService::Format::Xml}) {
        const QString ext = ImportExportService::extension(format);
        const QString fichier = dir.filePath("operations."+ext);
        const int exportees = service.exporterTransactions(fichier,format,jour,jour,&erreur);
        check(exportees==3 && erreur.isEmpty(),"Export "+ext+" : "+erreur);
        auto lignes=service.lireFichier(fichier,&erreur);
        check(lignes.size()==3 && erreur.isEmpty(),"Lecture "+ext+" : "+erreur);
        for (const auto &l : lignes) check(l.estValide() && !l.categorieInconnue,"Ligne valide "+ext);
        sql("DELETE FROM transactions");
        int doublons=-1;
        const int importe=service.importer(lignes,choix,&erreur,&doublons);
        check(importe==3 && doublons==0,"Premier import "+ext+" : "+erreur);
        check(nombre("SELECT COUNT(*) FROM transactions WHERE nom='Courses; \"marché\"' AND description='Achat café'")==2,"Deux opérations identiques légitimes conservées");
        check(service.importer(lignes,choix,&erreur,&doublons)==0 && doublons==3,"Réimport sans doublons "+ext);
        check(nombre("SELECT SUM(CASE WHEN type='depense' THEN -montant ELSE montant END) FROM transactions")==70000,"Flux financier net inchangé");
        // Le même contenu dans l'autre format doit aussi être ignoré.
        const QString autre=dir.filePath("cross.json");
        check(service.exporterTransactions(autre,ImportExportService::Format::Json,jour,jour,&erreur)==3,"Export croisé JSON");
        const auto croise=service.lireFichier(autre,&erreur);
        check(erreur.isEmpty() && service.importer(croise,choix,&erreur,&doublons)==0 && doublons==3,"Déduplication entre formats");
    }
    QFile mauvais(dir.filePath("invalide.json"));
    check(mauvais.open(QIODevice::WriteOnly),"Création fixture JSON");
    mauvais.write(R"({"transactions":[{"date":"2026-12-08","nom":"Fraction","description":"","montant":12.5,"type":"depense","compte":"Compte recette","categorie":"Alimentation"}]})");
    mauvais.close();
    const auto invalides=service.lireFichier(mauvais.fileName(),&erreur);
    check(erreur.isEmpty() && invalides.size()==1 && !invalides.first().estValide(),"Rejet montant fractionnaire");
    sql("INSERT INTO categories(nom,type) VALUES('Catégorie recette','depense')");
    sql("INSERT INTO etiquettes(nom) VALUES('Test')");
    // Injecter une panne lors du repeuplement pour tester l'atomicité du reset.
    sql("CREATE TRIGGER echec_reset BEFORE INSERT ON categories BEGIN SELECT RAISE(ABORT,'panne simulee'); END");
    check(!base.resetAllData(false),"Reset en panne refusé");
    check(!base.lastError().isEmpty(),"Message de panne conservé");
    check(nombre("SELECT COUNT(*) FROM transactions")==3 && nombre("SELECT COUNT(*) FROM accounts")==1,"Rollback : données préservées");
    sql("DROP TRIGGER echec_reset");
    check(base.resetAllData(true),"Reset avec conservation des catégories");
    check(nombre("SELECT COUNT(*) FROM accounts")==0 && nombre("SELECT COUNT(*) FROM transactions")==0,"Comptes et transactions vidés");
    check(nombre("SELECT COUNT(*) FROM categories WHERE nom='Catégorie recette'")==1 && nombre("SELECT COUNT(*) FROM etiquettes")==1,"Catégories et étiquettes conservées");
    check(base.resetAllData(false),"Reset complet");
    check(nombre("SELECT COUNT(*) FROM categories")==11 && nombre("SELECT COUNT(*) FROM etiquettes")==0,"Catégories par défaut restaurées, étiquettes supprimées");
    check(nombre("SELECT COUNT(*) FROM pragma_foreign_key_check")==0,"Intégrité après reset");
    base.database().close();
    qInfo() << "RECETTE EDNA REUSSIE";
    return 0;
}

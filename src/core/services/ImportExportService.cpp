#include "ImportExportService.h"

#include "../../database/DatabaseManager.h"
#include "../../database/repositories/AccountRepository.h"
#include "../../database/repositories/CategoryRepository.h"
#include "../../database/repositories/EtiquetteRepository.h"
#include "../../database/repositories/TransactionRepository.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <cmath>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace {

void definirErreur(QString *erreur, const QString &message)
{
    if (erreur) {
        *erreur = message;
    }
}

// --- CSV : separateur point-virgule (celui qu'Excel attend en francais) ---

QString champCsv(QString texte)
{
    texte.replace(QLatin1Char('\n'), QLatin1Char(' ')).replace(QLatin1Char('\r'), QLatin1Char(' '));
    if (texte.contains(QLatin1Char(';')) || texte.contains(QLatin1Char('"'))) {
        texte.replace(QStringLiteral("\""), QStringLiteral("\"\""));   // " devient ""
        return QLatin1Char('"') + texte + QLatin1Char('"');
    }
    return texte;
}

QStringList decouperLigneCsv(const QString &ligne)
{
    QStringList champs;
    QString courant;
    bool entreGuillemets = false;
    for (int i = 0; i < ligne.size(); ++i) {
        const QChar c = ligne.at(i);
        if (entreGuillemets) {
            if (c == QLatin1Char('"')) {
                if (i + 1 < ligne.size() && ligne.at(i + 1) == QLatin1Char('"')) {
                    courant += QLatin1Char('"');   // "" = un guillemet dans le texte
                    ++i;
                } else {
                    entreGuillemets = false;
                }
            } else {
                courant += c;
            }
        } else if (c == QLatin1Char('"')) {
            entreGuillemets = true;
        } else if (c == QLatin1Char(';')) {
            champs << courant;
            courant.clear();
        } else {
            courant += c;
        }
    }
    champs << courant;
    return champs;
}

// Identité logique commune aux trois formats. Le CSV aplatit les retours ligne.
QString texteDescription(QString texte)
{
    return texte.replace(QLatin1Char('\n'), QLatin1Char(' ')).replace(QLatin1Char('\r'), QLatin1Char(' '));
}

QJsonArray etiquettesJson(const Transaction &transaction, const QHash<int, QString> &noms)
{
    QJsonArray etiquettes;
    for (int id : transaction.etiquetteIds()) {
        const auto nom = noms.constFind(id);
        if (nom != noms.cend()) {
            etiquettes.append(nom.value());
        }
    }
    return etiquettes;
}

bool lireEtiquettesJson(const QJsonValue &valeur, QStringList *etiquettes)
{
    etiquettes->clear();
    if (valeur.isUndefined() || valeur.isNull()) {
        return true;
    }
    if (!valeur.isArray()) {
        return false;
    }
    for (const QJsonValue &element : valeur.toArray()) {
        if (!element.isString()) {
            return false;
        }
        const QString nom = element.toString().trimmed();
        if (!nom.isEmpty()) {
            etiquettes->append(nom);
        }
    }
    return true;
}

bool lireEtiquettesCsv(const QString &texte, QStringList *etiquettes)
{
    etiquettes->clear();
    if (texte.trimmed().isEmpty()) {
        return true;
    }
    QJsonParseError erreurJson;
    const QJsonDocument document = QJsonDocument::fromJson(texte.toUtf8(), &erreurJson);
    if (erreurJson.error != QJsonParseError::NoError || !document.isArray()) {
        return false;
    }
    return lireEtiquettesJson(QJsonValue(document.array()), etiquettes);
}

QString cleCategorie(const QString &nom, const QString &type)
{
    return type + QLatin1Char(':') + nom.trimmed().toLower();
}

QByteArray empreinte(const Transaction &t)
{
    QJsonArray valeurs;
    valeurs.append(t.date().toString(Qt::ISODate));
    valeurs.append(t.nom().trimmed());
    valeurs.append(texteDescription(t.description()));
    valeurs.append(QString::number(t.montant()));
    valeurs.append(Transaction::typeToString(t.type()));
    valeurs.append(t.accountId());
    valeurs.append(t.categoryId());
    return QJsonDocument(valeurs).toJson(QJsonDocument::Compact);
}

// --- Verification d'une ligne lue (formats CSV, JSON et XML) ---

void verifierLigne(LigneImport &ligne, const QString &dateTexte, const QString &montantTexte,
                   const QHash<QString, int> &comptes, const QHash<QString, int> &categories)
{
    ligne.date = QDate::fromString(dateTexte.trimmed(), Qt::ISODate);
    bool montantOk = false;
    ligne.montant = montantTexte.trimmed().toLongLong(&montantOk);
    ligne.type = ligne.type.trimmed().toLower();
    bool typeOk = false;
    const Transaction::Type type = Transaction::typeFromString(ligne.type, &typeOk);
    if (typeOk) {
        ligne.type = Transaction::typeToString(type);
    }

    if (!ligne.date.isValid()) {
        ligne.erreur = QObject::tr("Date invalide : « %1 » (format attendu AAAA-MM-JJ)").arg(dateTexte);
    } else if (ligne.nom.trimmed().isEmpty()) {
        ligne.erreur = QObject::tr("Nom vide");
    } else if (!montantOk || ligne.montant <= 0) {
        ligne.erreur = QObject::tr("Montant invalide : « %1 »").arg(montantTexte);
    } else if (!typeOk) {
        ligne.erreur = QObject::tr("Type invalide : « %1 »").arg(ligne.type);
    } else if (ligne.compte.trimmed().isEmpty()) {
        ligne.erreur = QObject::tr("Compte vide");
    }
    const QString cleCompte = ligne.compte.trimmed().toLower();
    ligne.compteInconnu = !cleCompte.isEmpty() && !comptes.contains(cleCompte);
    if (ligne.erreur.isEmpty() && comptes.contains(cleCompte) && comptes.value(cleCompte) <= 0) {
        ligne.erreur = QObject::tr("Compte ambigu : « %1 »").arg(ligne.compte);
    }
    if (ligne.erreur.isEmpty() && ligne.categorie.trimmed().isEmpty()) {
        ligne.erreur = QObject::tr("Catégorie vide");
    }
    const QString cle = cleCategorie(ligne.categorie, ligne.type);
    ligne.categorieInconnue = !categories.contains(cle);
    if (ligne.erreur.isEmpty() && categories.contains(cle) && categories.value(cle) <= 0) {
        ligne.erreur = QObject::tr("Catégorie ambiguë : « %1 »").arg(ligne.categorie);
    }
}

} // namespace

ImportExportService::Format ImportExportService::formatDepuisChemin(const QString &chemin)
{
    const QString suffixe = QFileInfo(chemin).suffix().toLower();
    if (suffixe == QLatin1String("json")) {
        return Format::Json;
    }
    if (suffixe == QLatin1String("xml")) {
        return Format::Xml;
    }
    return Format::Csv;
}

QString ImportExportService::extension(Format format)
{
    switch (format) {
    case Format::Json: return QStringLiteral("json");
    case Format::Xml:  return QStringLiteral("xml");
    case Format::Csv:
    default:           return QStringLiteral("csv");
    }
}

int ImportExportService::exporterTransactions(const QString &chemin, Format format,
                                              const QDate &debut, const QDate &fin,
                                              QString *erreur) const
{
    // 1. Lire les transactions et les noms des comptes, categories et etiquettes
    QString erreurBase;
    TransactionRepository transactions;
    const QList<Transaction> liste = transactions.findByDateRange(debut, fin, &erreurBase);
    if (!erreurBase.isEmpty()) {
        definirErreur(erreur, erreurBase);
        return -1;
    }

    QHash<int, QString> nomsComptes;
    const auto comptesExport = AccountRepository().findAll(&erreurBase);
    if (!erreurBase.isEmpty()) { definirErreur(erreur, erreurBase); return -1; }
    for (const Compte &c : comptesExport) {
        nomsComptes.insert(c.id(), c.nom());
    }
    QHash<int, QString> nomsCategories;
    const auto categoriesExport = CategoryRepository().findAll(&erreurBase);
    if (!erreurBase.isEmpty()) { definirErreur(erreur, erreurBase); return -1; }
    for (const Category &c : categoriesExport) {
        nomsCategories.insert(c.id(), c.nom());
    }
    QHash<int, QString> nomsEtiquettes;
    const auto etiquettesExport = EtiquetteRepository().findAll(&erreurBase);
    if (!erreurBase.isEmpty()) { definirErreur(erreur, erreurBase); return -1; }
    for (const Etiquette &etiquette : etiquettesExport) {
        nomsEtiquettes.insert(etiquette.id(), etiquette.nom());
    }

    // 2. Ouvrir le fichier
    QSaveFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly)) {
        definirErreur(erreur, QObject::tr("Impossible d'écrire le fichier : %1").arg(fichier.errorString()));
        return -1;
    }

    // 3. Ecrire dans le format choisi
    if (format == Format::Csv) {
        QTextStream flux(&fichier);
        flux.setCodec("UTF-8");                  // sinon les accents sont abimes (Qt 5)
        flux.setGenerateByteOrderMark(true);     // pour qu'Excel reconnaisse l'UTF-8
        flux << "date;nom;description;montant;type;compte;categorie;etiquettes\n";
        for (const Transaction &t : liste) {
            flux << t.date().toString(Qt::ISODate) << ';'
                 << champCsv(t.nom()) << ';'
                 << champCsv(t.description()) << ';'
                 << t.montant() << ';'
                 << Transaction::typeToString(t.type()) << ';'
                 << champCsv(nomsComptes.value(t.accountId())) << ';'
                 << champCsv(nomsCategories.value(t.categoryId())) << ';'
                 << champCsv(QString::fromUtf8(
                        QJsonDocument(etiquettesJson(t, nomsEtiquettes))
                            .toJson(QJsonDocument::Compact))) << '\n';
        }
        flux.flush();
        if (flux.status() != QTextStream::Ok) {
            definirErreur(erreur, QObject::tr("Échec de l’écriture CSV."));
            return -1;
        }
    } else if (format == Format::Json) {
        QJsonArray tableau;
        for (const Transaction &t : liste) {
            QJsonObject objet;
            objet.insert(QStringLiteral("date"), t.date().toString(Qt::ISODate));
            objet.insert(QStringLiteral("nom"), t.nom());
            objet.insert(QStringLiteral("description"), t.description());
            // Qt 5 stocke les nombres JSON en double : préserver les grands entiers.
            if (t.montant() <= 9007199254740991LL && t.montant() >= -9007199254740991LL)
                objet.insert(QStringLiteral("montant"), static_cast<double>(t.montant()));
            else
                objet.insert(QStringLiteral("montant"), QString::number(t.montant()));
            objet.insert(QStringLiteral("type"), Transaction::typeToString(t.type()));
            objet.insert(QStringLiteral("compte"), nomsComptes.value(t.accountId()));
            objet.insert(QStringLiteral("categorie"), nomsCategories.value(t.categoryId()));
            objet.insert(QStringLiteral("etiquettes"), etiquettesJson(t, nomsEtiquettes));
            tableau.append(objet);
        }
        QJsonObject racine;
        racine.insert(QStringLiteral("version"), 1);
        racine.insert(QStringLiteral("transactions"), tableau);
        const QByteArray contenu = QJsonDocument(racine).toJson(QJsonDocument::Indented);
        if (fichier.write(contenu) != contenu.size()) {
            definirErreur(erreur, fichier.errorString());
            return -1;
        }
    } else {
        QXmlStreamWriter xml(&fichier);
        xml.setAutoFormatting(true);
        xml.writeStartDocument();
        xml.writeStartElement(QStringLiteral("cashflood"));
        xml.writeAttribute(QStringLiteral("version"), QStringLiteral("1"));
        for (const Transaction &t : liste) {
            xml.writeStartElement(QStringLiteral("transaction"));
            xml.writeAttribute(QStringLiteral("date"), t.date().toString(Qt::ISODate));
            xml.writeAttribute(QStringLiteral("type"), Transaction::typeToString(t.type()));
            xml.writeAttribute(QStringLiteral("montant"), QString::number(t.montant()));
            xml.writeTextElement(QStringLiteral("nom"), t.nom());
            xml.writeTextElement(QStringLiteral("description"), t.description());
            xml.writeTextElement(QStringLiteral("compte"), nomsComptes.value(t.accountId()));
            xml.writeTextElement(QStringLiteral("categorie"), nomsCategories.value(t.categoryId()));
            xml.writeStartElement(QStringLiteral("etiquettes"));
            for (const QJsonValue &nom : etiquettesJson(t, nomsEtiquettes)) {
                xml.writeTextElement(QStringLiteral("etiquette"), nom.toString());
            }
            xml.writeEndElement();
            xml.writeEndElement();
        }
        xml.writeEndElement();
        xml.writeEndDocument();
        if (xml.hasError()) {
            definirErreur(erreur, QObject::tr("Échec de l’écriture XML."));
            return -1;
        }
    }
    if (!fichier.commit()) {
        definirErreur(erreur, fichier.errorString());
        return -1;
    }

    definirErreur(erreur, QString());
    return liste.size();
}

QList<LigneImport> ImportExportService::lireFichier(const QString &chemin, QString *erreur) const
{
    QList<LigneImport> lignes;

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::ReadOnly)) {
        definirErreur(erreur, QObject::tr("Impossible d'ouvrir le fichier : %1").arg(fichier.errorString()));
        return lignes;
    }

    // Noms connus, en minuscules, pour verifier chaque ligne
    QHash<QString, int> comptes;
    QString erreurBase;
    const auto comptesLus = AccountRepository().findAll(&erreurBase);
    if (!erreurBase.isEmpty()) { definirErreur(erreur, erreurBase); return lignes; }
    for (const Compte &c : comptesLus) {
        const QString cle = c.nom().trimmed().toLower();
        comptes.insert(cle, comptes.contains(cle) ? -1 : c.id());
    }
    QHash<QString, int> categories;
    const auto categoriesLues = CategoryRepository().findAll(&erreurBase);
    if (!erreurBase.isEmpty()) { definirErreur(erreur, erreurBase); return lignes; }
    for (const Category &c : categoriesLues) {
        const QString cle = cleCategorie(c.nom(), c.type());
        categories.insert(cle, categories.contains(cle) ? -1 : c.id());
    }

    const Format format = formatDepuisChemin(chemin);

    if (format == Format::Csv) {
        QTextStream flux(&fichier);
        flux.setCodec("UTF-8");
        int numero = 0;
        bool premiereLigne = true;
        bool csvAvecEtiquettes = false;
        while (!flux.atEnd()) {
            const QString texte = flux.readLine();
            ++numero;
            if (premiereLigne) {           // la ligne d'en-tete
                premiereLigne = false;
                const QString enteteSansEtiquettes =
                    QStringLiteral("date;nom;description;montant;type;compte;categorie");
                const QString enteteAvecEtiquettes = enteteSansEtiquettes + QStringLiteral(";etiquettes");
                if (texte.trimmed() != enteteSansEtiquettes
                    && texte.trimmed() != enteteAvecEtiquettes) {
                    definirErreur(erreur, QObject::tr("En-tête CSV invalide (séparateur : point-virgule)."));
                    return QList<LigneImport>();
                }
                csvAvecEtiquettes = texte.trimmed() == enteteAvecEtiquettes;
                continue;
            }
            if (texte.trimmed().isEmpty()) {
                continue;
            }
            const QStringList champs = decouperLigneCsv(texte);
            LigneImport ligne;
            ligne.numero = numero;
            const int nombreColonnes = csvAvecEtiquettes ? 8 : 7;
            if (champs.size() != nombreColonnes) {
                ligne.erreur = QObject::tr("Ligne incomplète : %1 colonnes au lieu de %2")
                                   .arg(champs.size()).arg(nombreColonnes);
                lignes << ligne;
                continue;
            }
            ligne.nom = champs.at(1);
            ligne.description = champs.at(2);
            ligne.type = champs.at(4);
            ligne.compte = champs.at(5);
            ligne.categorie = champs.at(6);
            bool etiquettesValides = true;
            if (csvAvecEtiquettes) {
                etiquettesValides = lireEtiquettesCsv(champs.at(7), &ligne.etiquettes);
            }
            verifierLigne(ligne, champs.at(0), champs.at(3), comptes, categories);
            if (!etiquettesValides && ligne.erreur.isEmpty()) {
                ligne.erreur = QObject::tr("Étiquettes invalides");
            }
            lignes << ligne;
        }
    } else if (format == Format::Json) {
        QJsonParseError erreurJson;
        const QJsonDocument document = QJsonDocument::fromJson(fichier.readAll(), &erreurJson);
        if (erreurJson.error != QJsonParseError::NoError || !document.isObject()) {
            definirErreur(erreur, QObject::tr("Fichier JSON invalide : %1").arg(erreurJson.errorString()));
            return lignes;
        }
        const QJsonValue transactions = document.object().value(QStringLiteral("transactions"));
        if (!transactions.isArray()) {
            definirErreur(erreur, QObject::tr("JSON : tableau transactions absent ou invalide."));
            return lignes;
        }
        const QJsonArray tableau = transactions.toArray();
        for (int i = 0; i < tableau.size(); ++i) {
            const QJsonObject objet = tableau.at(i).toObject();
            LigneImport ligne;
            ligne.numero = i + 1;
            ligne.nom = objet.value(QStringLiteral("nom")).toString();
            ligne.description = objet.value(QStringLiteral("description")).toString();
            ligne.type = objet.value(QStringLiteral("type")).toString();
            ligne.compte = objet.value(QStringLiteral("compte")).toString();
            ligne.categorie = objet.value(QStringLiteral("categorie")).toString();
            const bool etiquettesValides =
                lireEtiquettesJson(objet.value(QStringLiteral("etiquettes")), &ligne.etiquettes);
            const QJsonValue montant = objet.value(QStringLiteral("montant"));
            QString montantTexte = montant.toString();
            if (montant.isDouble()) {
                const double valeur = montant.toDouble();
                if (std::isfinite(valeur) && valeur > 0 && valeur <= 9007199254740991.0 && std::floor(valeur) == valeur)
                    montantTexte = QString::number(static_cast<qint64>(valeur));
            }
            verifierLigne(ligne, objet.value(QStringLiteral("date")).toString(), montantTexte,
                          comptes, categories);
            if (!etiquettesValides && ligne.erreur.isEmpty()) {
                ligne.erreur = QObject::tr("Étiquettes invalides");
            }
            lignes << ligne;
        }
    } else {
        QXmlStreamReader xml(&fichier);
        int numero = 0;
        if (!xml.readNextStartElement() || xml.name() != QLatin1String("cashflood")) {
            definirErreur(erreur, QObject::tr("XML : racine cashflood attendue."));
            return lignes;
        }
        while (!xml.atEnd()) {
            xml.readNext();
            if (!xml.isStartElement() || xml.name() != QLatin1String("transaction")) {
                continue;
            }
            LigneImport ligne;
            ligne.numero = ++numero;
            const QString dateTexte = xml.attributes().value(QStringLiteral("date")).toString();
            const QString montantTexte = xml.attributes().value(QStringLiteral("montant")).toString();
            ligne.type = xml.attributes().value(QStringLiteral("type")).toString();
            // Lire les sous-elements jusqu'a </transaction>
            while (xml.readNextStartElement()) {
                const QString balise = xml.name().toString();
                if (balise == QLatin1String("etiquettes")) {
                    while (xml.readNextStartElement()) {
                        if (xml.name() == QLatin1String("etiquette")) {
                            const QString nom = xml.readElementText().trimmed();
                            if (!nom.isEmpty()) {
                                ligne.etiquettes.append(nom);
                            }
                        } else {
                            xml.skipCurrentElement();
                        }
                    }
                } else {
                    const QString valeur = xml.readElementText();
                    if (balise == QLatin1String("nom")) ligne.nom = valeur;
                    else if (balise == QLatin1String("description")) ligne.description = valeur;
                    else if (balise == QLatin1String("compte")) ligne.compte = valeur;
                    else if (balise == QLatin1String("categorie")) ligne.categorie = valeur;
                }
            }
            verifierLigne(ligne, dateTexte, montantTexte, comptes, categories);
            lignes << ligne;
        }
        if (xml.hasError()) {
            definirErreur(erreur, QObject::tr("Fichier XML invalide (ligne %1) : %2")
                              .arg(xml.lineNumber()).arg(xml.errorString()));
            return QList<LigneImport>();
        }
    }

    definirErreur(erreur, QString());
    return lignes;
}

int ImportExportService::importer(const QList<LigneImport> &lignes,
                                  CategorieInconnue choixCategorie,
                                  CompteInconnu choixCompte, QString *erreur,
                                  int *doublons) const
{
    if (doublons) *doublons = 0;
    AccountRepository comptesRepo;
    CategoryRepository categoriesRepo;
    EtiquetteRepository etiquettesRepo;
    TransactionRepository transactionsRepo;

    DatabaseManager &base = DatabaseManager::instance();
    if (!base.beginTransaction()) {
        definirErreur(erreur, base.lastError());
        return -1;
    }
    const auto annuler = [&](const QString &message) -> int {
        base.rollbackTransaction();
        definirErreur(erreur, message);
        return -1;
    };
    QString erreurBase;
    QHash<QString, int> comptes;
    const auto comptesLus = comptesRepo.findAll(&erreurBase);
    if (!erreurBase.isEmpty()) return annuler(erreurBase);
    for (const Compte &c : comptesLus) {
        const QString cle = c.nom().trimmed().toLower();
        comptes.insert(cle, comptes.contains(cle) ? -1 : c.id());
    }
    QHash<QString, int> categories;
    const auto categoriesLues = categoriesRepo.findAll(&erreurBase);
    if (!erreurBase.isEmpty()) return annuler(erreurBase);
    for (const Category &c : categoriesLues) {
        const QString cle = cleCategorie(c.nom(), c.type());
        categories.insert(cle, categories.contains(cle) ? -1 : c.id());
    }
    QHash<QString, int> etiquettes;
    const auto etiquettesLues = etiquettesRepo.findAll(&erreurBase);
    if (!erreurBase.isEmpty()) return annuler(erreurBase);
    for (const Etiquette &etiquette : etiquettesLues) {
        const QString cle = etiquette.nom().trimmed().toLower();
        etiquettes.insert(cle, etiquettes.contains(cle) ? -1 : etiquette.id());
    }
    // Multiensemble : ne pas dédupliquer entre elles deux opérations du même fichier.
    QHash<QByteArray, int> dejaPresentes;
    const auto existantes = transactionsRepo.findAll(&erreurBase);
    if (!erreurBase.isEmpty()) return annuler(erreurBase);
    for (const Transaction &t : existantes) ++dejaPresentes[empreinte(t)];
    int nbDoublons = 0;

    int importees = 0;
    for (const LigneImport &ligne : lignes) {
        if (!ligne.estValide()) {
            continue;
        }

        const QString nomCompte = ligne.compte.trimmed();
        const QString cleCompte = nomCompte.toLower();
        bool typeOk = false;
        const auto type = Transaction::typeFromString(ligne.type, &typeOk);
        if (nomCompte.isEmpty() || !typeOk || !ligne.date.isValid() || ligne.montant <= 0 ||
            ligne.nom.trimmed().isEmpty() || ligne.categorie.trimmed().isEmpty()) {
            return annuler(QObject::tr("Ligne %1 : données ou compte devenus invalides.").arg(ligne.numero));
        }
        if (comptes.contains(cleCompte) && comptes.value(cleCompte) <= 0) {
            return annuler(QObject::tr("Ligne %1 : compte ambigu « %2 ».")
                               .arg(ligne.numero).arg(nomCompte));
        }
        if (!comptes.contains(cleCompte) && choixCompte == CompteInconnu::Ignorer) {
            continue;
        }
        // Catégorie identifiée par son nom ET son type.
        QString cle = cleCategorie(ligne.categorie, ligne.type);
        if (!categories.contains(cle)) {
            if (choixCategorie == CategorieInconnue::Ignorer) {
                continue;
            }
            Category nouvelle;
            if (choixCategorie == CategorieInconnue::UtiliserAutre) {
                const QString nomAutre = ligne.type == QStringLiteral("depense")
                    ? QStringLiteral("Autre") : QStringLiteral("Autres revenus");
                cle = cleCategorie(nomAutre, ligne.type);
                nouvelle = Category(0, nomAutre, QStringLiteral("#5B6B6A"), ligne.type);
            } else {
                nouvelle = Category(0, ligne.categorie.trimmed(), QStringLiteral("#5B6B6A"), ligne.type);
            }
            if (!categories.contains(cle)) {
                QString erreurCategorie;
                if (!categoriesRepo.create(nouvelle, &erreurCategorie)) {
                    base.rollbackTransaction();
                    definirErreur(erreur, QObject::tr("Ligne %1 : %2").arg(ligne.numero).arg(erreurCategorie));
                    return -1;
                }
                categories.insert(cle, nouvelle.id());
            }
        }

        const int categorieId = categories.value(cle);
        if (categorieId <= 0)
            return annuler(QObject::tr("Ligne %1 : catégorie ambiguë.").arg(ligne.numero));

        int compteId = comptes.value(cleCompte, 0);
        if (compteId <= 0) {
            Compte nouveauCompte(0, nomCompte, QObject::tr("Autre"), 0,
                                 QStringLiteral("#D97706"));
            QString erreurCompte;
            if (!comptesRepo.create(nouveauCompte, &erreurCompte)) {
                return annuler(QObject::tr("Ligne %1 : %2").arg(ligne.numero).arg(erreurCompte));
            }
            compteId = nouveauCompte.id();
            comptes.insert(cleCompte, compteId);
        }

        Transaction transaction(0, ligne.date, QTime(), ligne.nom.trimmed(), ligne.description,
                                ligne.montant, categorieId, compteId, type);
        const QByteArray identite = empreinte(transaction);
        if (dejaPresentes.value(identite) > 0) {
            --dejaPresentes[identite];
            ++nbDoublons;
            continue;
        }

        QList<int> idsEtiquettes;
        for (const QString &nomEtiquette : ligne.etiquettes) {
            const QString nom = nomEtiquette.trimmed();
            const QString cleEtiquette = nom.toLower();
            if (nom.isEmpty()) {
                continue;
            }
            if (etiquettes.contains(cleEtiquette) && etiquettes.value(cleEtiquette) <= 0) {
                return annuler(QObject::tr("Ligne %1 : étiquette ambiguë « %2 ».")
                                   .arg(ligne.numero).arg(nom));
            }
            int etiquetteId = etiquettes.value(cleEtiquette, 0);
            if (etiquetteId <= 0) {
                Etiquette nouvelleEtiquette(0, nom, QStringLiteral("#0F766E"));
                QString erreurEtiquette;
                if (!etiquettesRepo.create(nouvelleEtiquette, &erreurEtiquette)) {
                    return annuler(QObject::tr("Ligne %1 : %2")
                                       .arg(ligne.numero).arg(erreurEtiquette));
                }
                etiquetteId = nouvelleEtiquette.id();
                etiquettes.insert(cleEtiquette, etiquetteId);
            }
            if (!idsEtiquettes.contains(etiquetteId)) {
                idsEtiquettes.append(etiquetteId);
            }
        }
        transaction.setEtiquetteIds(idsEtiquettes);

        QString erreurTransaction;
        if (!transactionsRepo.create(transaction, &erreurTransaction)) {
            base.rollbackTransaction();
            definirErreur(erreur, QObject::tr("Ligne %1 : %2").arg(ligne.numero).arg(erreurTransaction));
            return -1;
        }
        ++importees;
    }

    if (!base.commitTransaction()) {
        return annuler(base.lastError());
    }

    if (doublons) *doublons = nbDoublons;
    definirErreur(erreur, QString());
    return importees;
}

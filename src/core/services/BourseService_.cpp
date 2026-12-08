#include "BourseService.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSslSocket>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

#include <algorithm>

BourseService::BourseService(QObject *parent)
    : QObject(parent)
{
}

void BourseService::demander(const QString &symbole, const QString &cle)
{
    if (cle.trimmed().isEmpty()) {
        emit echec(symbole, tr("Clé API absente : saisissez votre clé Alpha Vantage."));
        return;
    }
    if (!QSslSocket::supportsSsl()) {
        emit echec(symbole, tr("OpenSSL est introuvable : impossible d'ouvrir une adresse https. "
                               "Copiez libssl-1_1-x64.dll et libcrypto-1_1-x64.dll à côté de l'exécutable."));
        return;
    }

    QUrl url(QStringLiteral("https://www.alphavantage.co/query"));
    QUrlQuery requete;
    requete.addQueryItem(QStringLiteral("function"), QStringLiteral("TIME_SERIES_DAILY"));
    requete.addQueryItem(QStringLiteral("symbol"), symbole);
    requete.addQueryItem(QStringLiteral("outputsize"), QStringLiteral("compact"));
    requete.addQueryItem(QStringLiteral("apikey"), cle.trimmed());
    url.setQuery(requete);

    QNetworkReply *reponse = m_reseau.get(QNetworkRequest(url));

    // Qt 5.12 n'a pas de delai integre : on abandonne apres 15 secondes
    QTimer::singleShot(15000, reponse, [reponse] {
        if (reponse->isRunning())
            reponse->abort();
    });

    connect(reponse, &QNetworkReply::finished, this, [this, reponse, symbole] {
        traiter(reponse, symbole);
    });
}

void BourseService::traiter(QNetworkReply *reponse, const QString &symbole)
{
    reponse->deleteLater();

    if (reponse->error() != QNetworkReply::NoError) {
        if (reponse->error() == QNetworkReply::OperationCanceledError)
            emit echec(symbole, tr("Délai dépassé : le service ne répond pas."));
        else
            emit echec(symbole, tr("Connexion impossible (vérifiez internet) : %1").arg(reponse->errorString()));
        return;
    }

    QJsonParseError erreurJson;
    const QJsonDocument doc = QJsonDocument::fromJson(reponse->readAll(), &erreurJson);
    if (erreurJson.error != QJsonParseError::NoError || !doc.isObject()) {
        emit echec(symbole, tr("Réponse illisible du service."));
        return;
    }

    const QJsonObject objet = doc.object();

    // Le service repond par un simple message quand la cle est refusee,
    // que le symbole est inconnu ou que la limite de requetes est atteinte.
    const char *cles[] = {"Error Message", "Note", "Information"};
    for (const char *nom : cles) {
        const QString cle = QString::fromLatin1(nom);
        if (objet.contains(cle)) {
            emit echec(symbole, tr("Réponse du service pour %1 (symbole inconnu, clé invalide ou "
                                   "limite de requêtes atteinte) : %2")
                                    .arg(symbole, objet.value(cle).toString()));
            return;
        }
    }

    const QJsonObject serie = objet.value(QStringLiteral("Time Series (Daily)")).toObject();
    if (serie.isEmpty()) {
        emit echec(symbole, tr("Aucun cours reçu pour %1.").arg(symbole));
        return;
    }

    QList<CoursBourse> cours;
    for (auto it = serie.constBegin(); it != serie.constEnd(); ++it) {
        const QDate date = QDate::fromString(it.key(), Qt::ISODate);
        if (!date.isValid())
            continue;
        const QJsonObject jour = it.value().toObject();

        CoursBourse c;
        c.symbole = symbole;
        c.date = date;
        c.ouverture = jour.value(QStringLiteral("1. open")).toString().toDouble();
        c.plusHaut = jour.value(QStringLiteral("2. high")).toString().toDouble();
        c.plusBas = jour.value(QStringLiteral("3. low")).toString().toDouble();
        c.cloture = jour.value(QStringLiteral("4. close")).toString().toDouble();
        c.volume = jour.value(QStringLiteral("5. volume")).toString().toLongLong();
        cours.append(c);
    }

    if (cours.isEmpty()) {
        emit echec(symbole, tr("Aucun cours exploitable pour %1.").arg(symbole));
        return;
    }

    std::sort(cours.begin(), cours.end(), [](const CoursBourse &a, const CoursBourse &b) {
        return a.date < b.date;
    });
    emit coursRecus(symbole, cours);
}

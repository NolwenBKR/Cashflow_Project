#include "BourseService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSslSocket>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

BourseService::BourseService(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
    connect(m_nam, &QNetworkAccessManager::finished,
            this, &BourseService::onReplyFinished);
}

void BourseService::fetchAction(const QString &symbole,
                                const QString &range,
                                const QString &interval)
{
    const QString cleanSym = symbole.trimmed().toUpper();
    if (cleanSym.isEmpty()) {
        emit erreurReseau(symbole, tr("Symbole boursier vide."));
        return;
    }

    if (!QSslSocket::supportsSsl()) {
        emit erreurReseau(cleanSym,
                          tr("OpenSSL n'est pas chargé (Qt requiert %1). Vérifiez que les bibliothèques "
                             "OpenSSL correspondent à l'architecture de l'application.")
                              .arg(QSslSocket::sslLibraryBuildVersionString()));
        return;
    }

    QUrl url(QStringLiteral("https://query1.finance.yahoo.com/v8/finance/chart/%1")
                 .arg(QString::fromLatin1(QUrl::toPercentEncoding(cleanSym))));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("range"), range);
    query.addQueryItem(QStringLiteral("interval"), interval);
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) CashflowProject/1.0");
    req.setRawHeader("Accept", "application/json");

    QNetworkReply *reply = m_nam->get(req);
    reply->setProperty("symbole", cleanSym);
    reply->setProperty("delaiDepasse", false);
    QTimer::singleShot(30000, reply, [reply] {
        if (reply->isRunning()) {
            reply->setProperty("delaiDepasse", true);
            reply->abort();
        }
    });
}

void BourseService::onReplyFinished(QNetworkReply *reply)
{
    const QString symbole = reply->property("symbole").toString();
    const QByteArray payload = reply->readAll();
    const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    if (reply->error() != QNetworkReply::NoError || statusCode >= 400) {
        QString msg;
        if (reply->property("delaiDepasse").toBool()) {
            msg = tr("Délai dépassé : le service ne répond pas.");
        } else {
            QJsonParseError parseError;
            const QJsonDocument errorDoc = QJsonDocument::fromJson(payload, &parseError);
            const QString description = parseError.error == QJsonParseError::NoError && errorDoc.isObject()
                ? errorDoc.object().value(QStringLiteral("chart")).toObject()
                      .value(QStringLiteral("error")).toObject()
                      .value(QStringLiteral("description")).toString()
                : QString();
            if (!description.isEmpty()) {
                msg = description;
            } else if (statusCode > 0) {
                msg = tr("Erreur HTTP %1 : %2").arg(statusCode).arg(reply->errorString());
            } else {
                msg = reply->errorString();
            }
        }
        reply->deleteLater();
        emit erreurReseau(symbole, msg);
        return;
    }

    reply->deleteLater();

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        emit erreurReseau(symbole, tr("Réponse JSON invalide."));
        return;
    }

    const QJsonObject chart = doc.object().value(QStringLiteral("chart")).toObject();
    const QString chartError = chart.value(QStringLiteral("error")).toObject()
                                   .value(QStringLiteral("description")).toString();
    if (!chartError.isEmpty()) {
        emit erreurReseau(symbole, chartError);
        return;
    }

    const QJsonArray results = chart.value(QStringLiteral("result")).toArray();
    if (results.isEmpty()) {
        emit erreurReseau(symbole, tr("Aucune donnée trouvée pour %1.").arg(symbole));
        return;
    }

    const QJsonObject res0 = results.at(0).toObject();
    const QJsonObject meta = res0.value(QStringLiteral("meta")).toObject();
    const QJsonArray timestamps = res0.value(QStringLiteral("timestamp")).toArray();
    const QJsonArray quotes = res0.value(QStringLiteral("indicators")).toObject()
                                  .value(QStringLiteral("quote")).toArray();
    if (quotes.isEmpty()) {
        emit erreurReseau(symbole, tr("Aucune donnée de cours reçue pour %1.").arg(symbole));
        return;
    }
    const QJsonObject quote = quotes.at(0).toObject();

    const QJsonArray closes = quote.value(QStringLiteral("close")).toArray();
    const QJsonArray opens = quote.value(QStringLiteral("open")).toArray();
    const QJsonArray highs = quote.value(QStringLiteral("high")).toArray();
    const QJsonArray lows = quote.value(QStringLiteral("low")).toArray();
    const QJsonArray volumes = quote.value(QStringLiteral("volume")).toArray();

    ActionCotee action;
    action.symbole = meta.value(QStringLiteral("symbol")).toString(symbole).toUpper();
    action.nom = meta.value(QStringLiteral("longName")).toString();
    if (action.nom.isEmpty()) {
        action.nom = meta.value(QStringLiteral("shortName")).toString(action.symbole);
    }
    action.place = meta.value(QStringLiteral("exchangeName")).toString();
    action.devise = meta.value(QStringLiteral("currency")).toString(QStringLiteral("USD"));
    action.coursActuel = meta.value(QStringLiteral("regularMarketPrice")).toDouble();

    const double prevClose = meta.value(QStringLiteral("chartPreviousClose"))
                               .toDouble(meta.value(QStringLiteral("previousClose")).toDouble());

    for (int i = 0; i < timestamps.size() && i < closes.size(); ++i) {
        if (!timestamps.at(i).isDouble() || !closes.at(i).isDouble()) continue;

        CoursPoint pt;
        const qint64 ts = static_cast<qint64>(timestamps.at(i).toDouble());
        pt.date = QDateTime::fromSecsSinceEpoch(ts, Qt::UTC).date();
        if (!pt.date.isValid()) continue;
        pt.cloture = closes.at(i).toDouble();
        pt.ouverture = i < opens.size() && opens.at(i).isDouble()
            ? opens.at(i).toDouble() : pt.cloture;
        pt.plusHaut = i < highs.size() && highs.at(i).isDouble()
            ? highs.at(i).toDouble() : pt.cloture;
        pt.plusBas = i < lows.size() && lows.at(i).isDouble()
            ? lows.at(i).toDouble() : pt.cloture;
        pt.volume = i < volumes.size() && volumes.at(i).isDouble()
            ? static_cast<qint64>(volumes.at(i).toDouble()) : 0;
        action.historique.append(pt);
    }

    if (action.coursActuel <= 0.0 && !action.historique.isEmpty()) {
        action.coursActuel = action.historique.last().cloture;
    }

    if (action.coursActuel <= 0.0 && action.historique.isEmpty()) {
        emit erreurReseau(symbole, tr("Aucun cours exploitable reçu pour %1.").arg(symbole));
        return;
    }

    if (!action.historique.isEmpty()) {
        const CoursPoint &last = action.historique.last();
        action.ouverture = last.ouverture;
        action.plusHaut = last.plusHaut;
        action.plusBas = last.plusBas;
        action.volume = last.volume;
    }

    if (prevClose > 0.0) {
        action.variationAbs = action.coursActuel - prevClose;
        action.variationPct = (action.variationAbs / prevClose) * 100.0;
    }

    emit actionChargee(action);
}

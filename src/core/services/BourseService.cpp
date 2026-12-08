// BourseService.cpp
#include "BourseService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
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

    QUrl url(QStringLiteral("https://query1.finance.yahoo.com/v8/finance/chart/%1")
                 .arg(QString::fromLatin1(QUrl::toPercentEncoding(cleanSym))));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("range"), range);
    query.addQueryItem(QStringLiteral("interval"), interval);
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "Mozilla/5.0 (X11; Linux x86_64) Ca$hfl00d/1.0");
    req.setAttribute(QNetworkRequest::HttpPipeliningAllowedAttribute, false);

    QNetworkReply *reply = m_nam->get(req);
    reply->setProperty("symbole", cleanSym);
}

void BourseService::onReplyFinished(QNetworkReply *reply)
{
    const QString symbole = reply->property("symbole").toString();

    if (reply->error() != QNetworkReply::NoError) {
        const QString msg = reply->errorString();
        reply->deleteLater();
        emit erreurReseau(symbole, msg);
        return;
    }

    const QByteArray payload = reply->readAll();
    reply->deleteLater();

    const QJsonDocument doc = QJsonDocument::fromJson(payload);
    if (!doc.isObject()) {
        emit erreurReseau(symbole, tr("Réponse JSON invalide."));
        return;
    }

    const QJsonObject chart = doc.object().value(QStringLiteral("chart")).toObject();
    const QJsonArray results = chart.value(QStringLiteral("result")).toArray();
    if (results.isEmpty()) {
        const QString errDesc = chart.value(QStringLiteral("error")).toObject()
                                      .value(QStringLiteral("description")).toString();
        emit erreurReseau(symbole, errDesc.isEmpty()
                                         ? tr("Aucune donnée trouvée pour %1.").arg(symbole)
                                         : errDesc);
        return;
    }

    const QJsonObject res0 = results.at(0).toObject();
    const QJsonObject meta = res0.value(QStringLiteral("meta")).toObject();
    const QJsonArray timestamps = res0.value(QStringLiteral("timestamp")).toArray();
    const QJsonObject quote = res0.value(QStringLiteral("indicators")).toObject()
                                  .value(QStringLiteral("quote")).toArray()
                                  .at(0).toObject();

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

    for (int i = 0; i < timestamps.size(); ++i) {
        if (closes.at(i).isNull()) continue;

        CoursPoint pt;
        const qint64 ts = static_cast<qint64>(timestamps.at(i).toDouble());
        pt.date = QDateTime::fromSecsSinceEpoch(ts, Qt::UTC).date();
        pt.cloture = closes.at(i).toDouble();
        pt.ouverture = opens.at(i).isNull() ? pt.cloture : opens.at(i).toDouble();
        pt.plusHaut = highs.at(i).isNull() ? pt.cloture : highs.at(i).toDouble();
        pt.plusBas = lows.at(i).isNull() ? pt.cloture : lows.at(i).toDouble();
        pt.volume = volumes.at(i).isNull() ? 0 : static_cast<qint64>(volumes.at(i).toDouble());
        action.historique.append(pt);
    }

    if (action.coursActuel <= 0.0 && !action.historique.isEmpty()) {
        action.coursActuel = action.historique.last().cloture;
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

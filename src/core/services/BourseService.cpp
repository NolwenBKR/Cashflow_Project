#include "BourseService.h"

#include <algorithm>
#include <cmath>
#include <QDateTime>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QVariant>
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

    const QByteArray apiKey = qgetenv("CASHFLOW_TWELVE_DATA_KEY").trimmed();
    const bool twelve = !apiKey.isEmpty();
    if (twelve && !QRegularExpression(QStringLiteral("^[A-Za-z0-9_-]+$")).match(
                    QString::fromLatin1(apiKey)).hasMatch()) {
        emit erreurReseau(cleanSym, tr("Format de clé Twelve Data invalide."));
        return;
    }
    if (QDateTime::currentMSecsSinceEpoch() < m_repriseApres) {
        emit erreurReseau(cleanSym, tr("Limite de requêtes atteinte. Réessayez dans une minute."));
        return;
    }
    const QString requeteId = cleanSym + QLatin1Char('|') + range + QLatin1Char('|') + interval;
    if (m_requetesEnCours.contains(requeteId)) return;

    QUrl url;
    QUrlQuery query;
    if (twelve) {
        url = QUrl(QStringLiteral("https://api.twelvedata.com/time_series"));
        query.addQueryItem(QStringLiteral("symbol"), cleanSym);
        query.addQueryItem(QStringLiteral("interval"), QStringLiteral("1day"));
        const int size = range == QLatin1String("5d") ? 6 :
                         range == QLatin1String("3mo") ? 75 :
                         range == QLatin1String("1y") ? 280 : 30;
        query.addQueryItem(QStringLiteral("outputsize"), QString::number(size));
        query.addQueryItem(QStringLiteral("order"), QStringLiteral("asc"));
    } else {
        url = QUrl(QStringLiteral("https://query1.finance.yahoo.com/v8/finance/chart/%1")
                      .arg(QString::fromLatin1(QUrl::toPercentEncoding(cleanSym))));
        query.addQueryItem(QStringLiteral("range"), range);
        query.addQueryItem(QStringLiteral("interval"), interval);
    }
    url.setQuery(query);

#ifdef Q_OS_LINUX
    // Qt 5.12 ne sait pas utiliser OpenSSL 3. Sur Linux, curl utilise la pile TLS du système.
    // Aucun shell, aucun -k, aucun suivi des redirections avec un en-tête secret.
    const QString curl = QStandardPaths::findExecutable(QStringLiteral("curl"));
    if (curl.isEmpty()) {
        emit erreurReseau(cleanSym, tr("curl est requis pour la Bourse sous Linux."));
        return;
    }
    auto *process = new QProcess(this);
    // La clé est transmise par stdin, pas dans les arguments ou l’environnement de curl.
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.remove(QStringLiteral("CASHFLOW_TWELVE_DATA_KEY"));
    process->setProcessEnvironment(env);
    m_requetesEnCours.insert(requeteId);
    connect(process, &QProcess::started, this, [process, apiKey] {
        if (!apiKey.isEmpty()) {
            process->write(QByteArray("header = \"Authorization: apikey ") + apiKey + "\"\n");
        }
        process->closeWriteChannel();
    });
    connect(process, &QProcess::errorOccurred, this,
            [this, process, cleanSym, requeteId](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return;
        m_requetesEnCours.remove(requeteId);
        emit erreurReseau(cleanSym, tr("Impossible de démarrer curl."));
        process->deleteLater();
    });
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process, cleanSym, range, twelve, requeteId](int code, QProcess::ExitStatus exitStatus) {
        m_requetesEnCours.remove(requeteId);
        const QByteArray output = process->readAllStandardOutput();
        const QByteArray err = process->readAllStandardError();
        process->deleteLater();
        if (exitStatus != QProcess::NormalExit || code != 0) {
            emit erreurReseau(cleanSym, tr("Échec HTTPS (curl %1) : %2").arg(code)
                              .arg(QString::fromUtf8(err).trimmed().left(300)));
            return;
        }
        const int separator = output.lastIndexOf('\n');
        bool ok = false;
        const int status = separator >= 0 ? output.mid(separator + 1).trimmed().toInt(&ok) : 0;
        if (!ok) {
            emit erreurReseau(cleanSym, tr("Statut HTTP absent."));
            return;
        }
        traiterReponse(cleanSym, range, twelve, status, output.left(separator));
    });
    process->start(curl, QStringList() << QStringLiteral("-q") << QStringLiteral("--silent")
        << QStringLiteral("--show-error") << QStringLiteral("--connect-timeout") << QStringLiteral("10")
        << QStringLiteral("--max-time") << QStringLiteral("25")
        << QStringLiteral("--proto") << QStringLiteral("=https")
        << QStringLiteral("--header") << QStringLiteral("Accept: application/json")
        << QStringLiteral("--write-out") << QStringLiteral("\n%{http_code}")
        << QStringLiteral("--config") << QStringLiteral("-")
        << QStringLiteral("--url") << QString::fromLatin1(url.toEncoded()));
#else
    // Windows : conserver Qt Network et le mécanisme OpenSSL existant.
    if (!QSslSocket::supportsSsl()) {
        emit erreurReseau(cleanSym, tr("OpenSSL indisponible. Qt attend %1.")
                          .arg(QSslSocket::sslLibraryBuildVersionString()));
        return;
    }
    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "CashflowProject/1.0");
    req.setRawHeader("Accept", "application/json");
    if (twelve) req.setRawHeader("Authorization", QByteArray("apikey ") + apiKey);
    QNetworkReply *reply = m_nam->get(req);
    m_requetesEnCours.insert(requeteId);
    reply->setProperty("symbole", cleanSym);
    reply->setProperty("range", range);
    reply->setProperty("twelve", twelve);
    reply->setProperty("requeteId", requeteId);
    reply->setProperty("delaiDepasse", false);
    QTimer::singleShot(30000, reply, [reply] {
        if (reply->isRunning()) {
            reply->setProperty("delaiDepasse", true);
            reply->abort();
        }
    });
#endif
}

void BourseService::onReplyFinished(QNetworkReply *reply)
{
    const QString symbole = reply->property("symbole").toString();
    const QString range = reply->property("range").toString();
    const bool twelve = reply->property("twelve").toBool();
    m_requetesEnCours.remove(reply->property("requeteId").toString());
    const QByteArray payload = reply->readAll();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const bool networkError = reply->error() != QNetworkReply::NoError && status == 0;
    const QString message = reply->property("delaiDepasse").toBool()
        ? tr("Délai dépassé.") : reply->errorString();
    reply->deleteLater();
    if (networkError) {
        emit erreurReseau(symbole, message);
        return;
    }
    traiterReponse(symbole, range, twelve, status, payload);
}

void BourseService::traiterReponse(const QString &symbole, const QString &range, bool twelve,
                                  int status, const QByteArray &payload)
{
    if (status == 429) {
        m_repriseApres = QDateTime::currentMSecsSinceEpoch() + 60000;
        emit erreurReseau(symbole, tr("Limite HTTP 429. Réessayez après une minute ; le fournisseur peut exiger un délai supérieur."));
        return;
    }
    if (status < 200 || status >= 300) {
        emit erreurReseau(symbole, tr("Le fournisseur a répondu HTTP %1.").arg(status));
        return;
    }
    if (twelve) {
        traiterTwelveData(symbole, range, payload);
        return;
    }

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
    action.source = QStringLiteral("Yahoo Finance");
    action.symbole = symbole;
    action.nom = meta.value(QStringLiteral("longName")).toString();
    if (action.nom.isEmpty()) {
        action.nom = meta.value(QStringLiteral("shortName")).toString(action.symbole);
    }
    action.place = meta.value(QStringLiteral("exchangeName")).toString();
    action.devise = meta.value(QStringLiteral("currency")).toString(QStringLiteral("USD"));
    action.coursActuel = meta.value(QStringLiteral("regularMarketPrice")).toDouble();

    double prevClose = meta.value(QStringLiteral("previousClose")).toDouble();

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

    if (action.historique.size() >= 2) {
        prevClose = action.historique.at(action.historique.size() - 2).cloture;
    }
    if (prevClose > 0.0) {
        action.variationAbs = action.coursActuel - prevClose;
        action.variationPct = (action.variationAbs / prevClose) * 100.0;
    }

    emit actionChargee(action);
}

void BourseService::traiterTwelveData(const QString &symbole, const QString &range,
                                     const QByteArray &payload)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        emit erreurReseau(symbole, tr("Réponse Twelve Data invalide."));
        return;
    }
    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("status")).toString() == QLatin1String("error")) {
        if (root.value(QStringLiteral("code")).toInt() == 429)
            m_repriseApres = QDateTime::currentMSecsSinceEpoch() + 60000;
        // Ne jamais afficher le corps brut, qui pourrait contenir des informations sensibles.
        emit erreurReseau(symbole, tr("Erreur Twelve Data (code %1). Vérifiez le symbole, la clé ou le quota.")
                          .arg(root.value(QStringLiteral("code")).toInt()));
        return;
    }
    const QJsonObject meta = root.value(QStringLiteral("meta")).toObject();
    ActionCotee action;
    action.symbole = symbole;
    action.nom = meta.value(QStringLiteral("name")).toString();
    if (action.nom.isEmpty()) {
        if (symbole == QLatin1String("AAPL")) action.nom=QStringLiteral("Apple");
        else if (symbole == QLatin1String("MSFT")) action.nom=QStringLiteral("Microsoft");
        else if (symbole == QLatin1String("TSLA")) action.nom=QStringLiteral("Tesla");
        else if (symbole == QLatin1String("NVDA")) action.nom=QStringLiteral("NVIDIA");
        else action.nom=symbole;
    }
    action.place = meta.value(QStringLiteral("exchange")).toString();
    action.devise = meta.value(QStringLiteral("currency")).toString();
    action.source = QStringLiteral("Twelve Data (clôtures journalières)");
    auto number = [](const QJsonValue &v, bool *ok) {
        bool valid = false;
        const double n = v.isDouble() ? v.toDouble() : v.toString().toDouble(&valid);
        if (v.isDouble()) valid = true;
        valid = valid && std::isfinite(n);
        if (ok) *ok = valid;
        return valid ? n : 0.0;
    };
    const QJsonArray values = root.value(QStringLiteral("values")).toArray();
    for (const QJsonValue &value : values) {
        const QJsonObject row = value.toObject();
        CoursPoint point;
        point.date = QDate::fromString(row.value(QStringLiteral("datetime")).toString().left(10), Qt::ISODate);
        bool closeOk = false;
        point.cloture = number(row.value(QStringLiteral("close")), &closeOk);
        if (!point.date.isValid() || !closeOk || point.cloture <= 0.0) continue;
        point.ouverture = number(row.value(QStringLiteral("open")), nullptr);
        point.plusHaut = number(row.value(QStringLiteral("high")), nullptr);
        point.plusBas = number(row.value(QStringLiteral("low")), nullptr);
        bool volumeOk = false;
        point.volume = row.value(QStringLiteral("volume")).toVariant().toLongLong(&volumeOk);
        if (!volumeOk || point.volume < 0) point.volume = 0;
        action.historique.append(point);
    }
    std::sort(action.historique.begin(), action.historique.end(), [](const CoursPoint &a, const CoursPoint &b) {
        return a.date < b.date;
    });
    if (action.historique.isEmpty()) {
        emit erreurReseau(symbole, tr("Aucun cours journalier reçu de Twelve Data."));
        return;
    }
    const CoursPoint last = action.historique.last();
    action.coursActuel = last.cloture;
    action.ouverture = last.ouverture;
    action.plusHaut = last.plusHaut;
    action.plusBas = last.plusBas;
    action.volume = last.volume;
    if (action.historique.size() >= 2) {
        const double previous = action.historique.at(action.historique.size() - 2).cloture;
        action.variationAbs = last.cloture - previous;
        action.variationPct = 100.0 * action.variationAbs / previous;
    }
    if (range == QLatin1String("5d")) {
        while (action.historique.size() > 5) action.historique.removeFirst();
    } else {
        const QDate debut = range == QLatin1String("1y") ? last.date.addYears(-1)
                            : last.date.addMonths(range == QLatin1String("3mo") ? -3 : -1);
        while (!action.historique.isEmpty() && action.historique.first().date < debut)
            action.historique.removeFirst();
    }
    emit actionChargee(action);
}


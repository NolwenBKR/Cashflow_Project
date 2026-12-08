#ifndef BOURSESERVICE_H
#define BOURSESERVICE_H

#include <QByteArray>
#include <QSet>
#include <QDate>
#include <QDateTime>
#include <QObject>
#include <QString>
#include <QVector>

class QNetworkAccessManager;
class QNetworkReply;

struct CoursPoint {
    QDate date;
    double ouverture = 0.0;
    double plusHaut = 0.0;
    double plusBas = 0.0;
    double cloture = 0.0;
    qint64 volume = 0;
};

struct ActionCotee {
    QString symbole;
    QString nom;
    QString place;     // ex. NASDAQ
    QString source;
    QDateTime reception;
    QString devise;    // ex. USD
    double coursActuel = 0.0;
    double variationAbs = 0.0;
    double variationPct = 0.0;
    double ouverture = 0.0;
    double plusHaut = 0.0;
    double plusBas = 0.0;
    qint64 volume = 0;
    QVector<CoursPoint> historique;
};

class BourseService : public QObject
{
    Q_OBJECT

public:
    explicit BourseService(QObject *parent = nullptr);

    // range : "5d", "1mo", "3mo", "1y" ; interval : "1d"
    void fetchAction(const QString &symbole,
                     const QString &range = QStringLiteral("1mo"),
                     const QString &interval = QStringLiteral("1d"));

signals:
    void actionChargee(const ActionCotee &action);
    void erreurReseau(const QString &symbole, const QString &message);

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    void traiterReponse(const QString &symbole, const QString &range, bool twelve,
                        int status, const QByteArray &payload);
    void traiterTwelveData(const QString &symbole, const QString &range, const QByteArray &payload);
    QSet<QString> m_requetesEnCours;
    qint64 m_repriseApres = 0;
    QNetworkAccessManager *m_nam = nullptr;
};

#endif // BOURSESERVICE_H

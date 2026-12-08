#ifndef BOURSESERVICE_H
#define BOURSESERVICE_H

#include <QDate>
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
    QNetworkAccessManager *m_nam = nullptr;
};

#endif // BOURSESERVICE_H

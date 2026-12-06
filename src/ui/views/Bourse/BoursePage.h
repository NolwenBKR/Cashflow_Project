#ifndef BOURSEPAGE_H
#define BOURSEPAGE_H

#include "../../../core/services/BourseService.h"

#include <QStringList>
#include <QWidget>
#include <QtCharts/QChartView>

QT_CHARTS_USE_NAMESPACE

class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class BoursePage : public QWidget
{
    Q_OBJECT

public:
    explicit BoursePage(QWidget *parent = nullptr);

public slots:
    void recharger();

private:
    void suivre();
    void retirer();
    void actualiserTout();
    void commencer();
    void lancerSuivant();
    void terminer(bool succes);
    void surCours(const QString &symbole, const QList<CoursBourse> &cours);
    void surEchec(const QString &symbole, const QString &message);
    void afficherGraphique();
    void message(const QString &texte, bool erreur);

    BourseService m_service;
    QLineEdit *m_symbole = nullptr;
    QLineEdit *m_cle = nullptr;
    QPushButton *m_boutonSuivre = nullptr;
    QPushButton *m_boutonActualiser = nullptr;
    QPushButton *m_boutonRetirer = nullptr;
    QLabel *m_message = nullptr;
    QTableWidget *m_tableau = nullptr;
    QChartView *m_graphique = nullptr;

    QStringList m_file;          // symboles restant a actualiser
    QString m_aAjouter;          // symbole en cours d'ajout (ajoute seulement si le service repond)
    QString m_symboleChoisi;
    bool m_enCours = false;
};

#endif // BOURSEPAGE_H

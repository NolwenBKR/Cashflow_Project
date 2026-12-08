#ifndef BOURSEPAGE_H
#define BOURSEPAGE_H

#include "../../../core/services/BourseService.h"

#include <QHash>
#include <QStringList>
#include <QVector>
#include <QWidget>

class QButtonGroup;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class BoursePage : public QWidget
{
    Q_OBJECT

public:
    explicit BoursePage(QWidget *parent = nullptr);

private slots:
    void onAjouterSymbole();
    void onActualiserTout();
    void onLigneSelectionnee(int row, int col);
    void onPeriodeChangee(int id);
    void onSupprimerSymbole(const QString &symbole);
    void onActionChargee(const ActionCotee &action);
    void onErreurReseau(const QString &symbole, const QString &message);

private:
    void buildUi();
    void chargerSuivi();
    bool enregistrerAction(const ActionCotee &action, QString *erreur);
    QStringList m_erreursReseau;
    void rafraichirTableau();
    void rafraichirDetail();
    QString periodeVersRange(int index) const;
    QString formaterVolume(qint64 volume) const;
    QString formaterPrix(double valeur, const QString &devise) const;
    void afficherAlerte(const QString &message);
    void masquerAlerte();

    BourseService *m_service = nullptr;
    QStringList m_symbolesSuivis;
    QHash<QString, ActionCotee> m_cacheActions;
    QString m_symboleActif;
    int m_periodeIndex = 1; // 0: 1S, 1: 1M, 2: 3M, 3: 1A

    QLineEdit *m_rechercheEdit = nullptr;
    QLabel *m_majLabel = nullptr;
    QFrame *m_alerteFrame = nullptr;
    QLabel *m_alerteLabel = nullptr;
    QTableWidget *m_table = nullptr;

    QLabel *m_detailTitre = nullptr;
    QLabel *m_detailSous = nullptr;
    QLabel *m_grosCoursLabel = nullptr;
    QLabel *m_variationLabel = nullptr;
    QButtonGroup *m_periodeGroupe = nullptr;
    QWidget *m_graphContainer = nullptr;

    QLabel *m_statOuverture = nullptr;
    QLabel *m_statPlusHaut = nullptr;
    QLabel *m_statPlusBas = nullptr;
    QLabel *m_statVolume = nullptr;
};

#endif // BOURSEPAGE_H

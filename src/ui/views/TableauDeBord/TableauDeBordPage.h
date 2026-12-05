#ifndef TABLEAUDEBORDPAGE_H
#define TABLEAUDEBORDPAGE_H

#include <QWidget>

class QLabel;
class QListWidget;

class TableauDeBordPage : public QWidget
{
    Q_OBJECT

public:
    explicit TableauDeBordPage(QWidget *parent = nullptr);

public slots:
    void recharger();

private:
    QLabel *m_erreur = nullptr;
    QLabel *m_total = nullptr;
    QLabel *m_revenus = nullptr;
    QLabel *m_depenses = nullptr;
    QLabel *m_bilan = nullptr;
    QListWidget *m_comptes = nullptr;
    QListWidget *m_dernieres = nullptr;
};

#endif // TABLEAUDEBORDPAGE_H

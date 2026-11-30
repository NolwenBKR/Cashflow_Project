#include "RecurrencesPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QCalendarWidget>
#include <QTableWidget>
#include <QHeaderView>

RecurrencesPage::RecurrencesPage(QWidget *parent) : QWidget(parent)
{
    auto *principal = new QVBoxLayout(this);

    auto *entete = new QHBoxLayout;
    auto *titre = new QLabel("Récurrences & échéances");
    titre->setObjectName("titre");
    auto *btn = new QPushButton("+ Nouvelle récurrence");
    btn->setObjectName("btnPrimaire");
    entete->addWidget(titre);
    entete->addStretch();
    entete->addWidget(btn);
    principal->addLayout(entete);

    auto *milieu = new QHBoxLayout;
    auto *echeances = new QLabel(
        "Échéances des 7 prochains jours\n\n"
        "25 nov.  Abonnement Canal+   - 12 000 FCFA\n"
        "28 nov.  Cotisation tontine  - 20 000 FCFA");
    echeances->setObjectName("carte");
    echeances->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    milieu->addWidget(echeances, 2);
    milieu->addWidget(new QCalendarWidget, 1);
    principal->addLayout(milieu);

    auto *table = new QTableWidget(0, 6);
    table->setHorizontalHeaderLabels(
        {"Nom", "Montant", "Fréquence", "Compte", "Prochaine échéance", "Statut"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QList<QStringList> lignes = {
        {"Loyer", "- 85 000 FCFA", "Mensuelle, le 1er", "MTN MoMo", "01/12/2026", "Active"},
        {"Salaire", "+ 335 000 FCFA", "Mensuelle, le 5", "MTN MoMo", "05/12/2026", "Active"},
        {"Assurance santé", "- 30 000 FCFA", "Trimestrielle", "Épargne", "10/01/2027", "En pause"}
    };
    for (const QStringList &l : lignes) {
        int r = table->rowCount();
        table->insertRow(r);
        for (int c = 0; c < l.size(); ++c) {
            auto *item = new QTableWidgetItem(l[c]);
            if (c == 1)
                item->setForeground(QColor(l[c].startsWith("-") ? "#B91C1C" : "#0F766E"));
            table->setItem(r, c, item);
        }
    }
    principal->addWidget(table);

    setStyleSheet(R"CSS(
QWidget { background:#F4F6F5; color:#14201D; font-size:14px; }
QLabel#titre { font-size:22px; font-weight:bold; }
QLabel#carte { background:white; border:1px solid #E1E7E4;
               border-radius:10px; padding:12px; }
QPushButton#btnPrimaire { background:#0F766E; color:white; border:none;
               border-radius:8px; padding:8px 16px; font-weight:bold; }
QPushButton#btnPrimaire:hover { background:#115E59; }
QTableWidget { background:white; border:1px solid #E1E7E4;
               gridline-color:#EEF2F0; selection-background-color:#E1F0EC;
               selection-color:#14201D; }
QHeaderView::section { background:white; color:#6B7A75; border:none;
               border-bottom:1px solid #E1E7E4; padding:8px; font-weight:bold; }
QCalendarWidget QWidget { background:white; }
QCalendarWidget QAbstractItemView:enabled { selection-background-color:#0F766E;
               selection-color:white; }
)CSS");
}

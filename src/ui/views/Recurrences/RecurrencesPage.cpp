#include "RecurrencesPage.h"
#include <algorithm>

#include "../../../core/services/DataNotifier.h"
#include "../../../database/DatabaseManager.h"
#include "../../dialogs/RecurrenceDialog.h"
#include "../../utils/Formatage.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTime>
#include <QVBoxLayout>
#include <QScrollArea>

RecurrencesPage::RecurrencesPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &RecurrencesPage::rafraichir);
    rafraichir();
}

void RecurrencesPage::buildUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 20, 24, 20);
    mainLayout->setSpacing(16);

    // En-tête
    auto *titre = new QLabel(tr("Récurrences & échéances"), this);
    titre->setProperty("role", QStringLiteral("page-title"));
    auto *sousTitre = new QLabel(
        tr("Loyer, salaire, abonnements : enregistrés une fois, créés automatiquement."), this);
    sousTitre->setProperty("role", QStringLiteral("muted"));

    auto *titreBox = new QVBoxLayout();
    titreBox->setSpacing(4);
    titreBox->addWidget(titre);
    titreBox->addWidget(sousTitre);

    auto *btnNouvelle = new QPushButton(tr("+ Nouvelle récurrence"), this);
    btnNouvelle->setCursor(Qt::PointingHandCursor);
    btnNouvelle->setProperty("variant", QStringLiteral("primary"));
    connect(btnNouvelle, &QPushButton::clicked, this, &RecurrencesPage::onNouvelleRecurrence);

    auto *topBar = new QHBoxLayout();
    topBar->addLayout(titreBox);
    topBar->addStretch();
    topBar->addWidget(btnNouvelle);
    mainLayout->addLayout(topBar);

    // Zone haute : Échéances des 7 prochains jours (gauche) + Calendrier (droite)
    auto *topGrid = new QHBoxLayout();
    topGrid->setSpacing(16);

    auto *echeancesCard = new QFrame(this);
    echeancesCard->setProperty("role", QStringLiteral("card"));
    auto *echOuter = new QVBoxLayout(echeancesCard);
    echOuter->setContentsMargins(20, 16, 20, 16);
    echOuter->setSpacing(12);

    auto *echTitre = new QLabel(tr("Échéances des 7 prochains jours"), echeancesCard);
    echTitre->setProperty("role", QStringLiteral("section-title"));
    echOuter->addWidget(echTitre);

    auto *echScroll = new QScrollArea(echeancesCard);
    echScroll->setWidgetResizable(true);
    echScroll->setFrameShape(QFrame::NoFrame);
    echScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    echScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    echScroll->setMaximumHeight(245);

    auto *echContent = new QWidget(echScroll);
    echContent->setProperty("role", QStringLiteral("transparent-content"));
    m_echeancesLayout = new QVBoxLayout(echContent);
    m_echeancesLayout->setContentsMargins(0, 0, 4, 0);
    m_echeancesLayout->setSpacing(10);
    m_echeancesLayout->addStretch();

    echScroll->setWidget(echContent);
    echOuter->addWidget(echScroll, 1);

    auto *noteAuto = new QLabel(
        tr("Au démarrage ou à la validation, l'application crée la transaction correspondante."),
        echeancesCard);
    noteAuto->setProperty("role", QStringLiteral("muted-small"));
    echOuter->addWidget(noteAuto);

    auto *calCard = new QFrame(this);
    calCard->setProperty("role", QStringLiteral("card"));
    calCard->setFixedWidth(310);
    auto *calOuter = new QVBoxLayout(calCard);
    calOuter->setContentsMargins(18, 16, 18, 16);
    calOuter->setSpacing(10);

    m_calendrierTitre = new QLabel(calCard);
    m_calendrierTitre->setProperty("role", QStringLiteral("section-title"));
    calOuter->addWidget(m_calendrierTitre);

    m_calendrierGrille = new QGridLayout();
    m_calendrierGrille->setHorizontalSpacing(4);
    m_calendrierGrille->setVerticalSpacing(4);
    calOuter->addLayout(m_calendrierGrille);

    auto *legendeCal = new QLabel(
        tr("<span style='color:#0F766E;'>●</span> Un point = au moins une échéance ce jour-là."),
        calCard);
    legendeCal->setProperty("role", QStringLiteral("muted-small"));
    calOuter->addWidget(legendeCal);

    topGrid->addWidget(echeancesCard, 3);
    topGrid->addWidget(calCard, 0);
    mainLayout->addLayout(topGrid);

    // Zone basse : Toutes les récurrences
    auto *tableCard = new QFrame(this);
    tableCard->setProperty("role", QStringLiteral("card"));
    auto *tableOuter = new QVBoxLayout(tableCard);
    tableOuter->setContentsMargins(20, 16, 20, 16);
    tableOuter->setSpacing(12);

    auto *tableTitre = new QLabel(tr("Toutes les récurrences"), tableCard);
    tableTitre->setProperty("role", QStringLiteral("section-title"));
    tableOuter->addWidget(tableTitre);

    m_table = new QTableWidget(0, 7, tableCard);
    m_table->setProperty("role", QStringLiteral("table"));
    m_table->setHorizontalHeaderLabels({
        tr("NOM"), tr("MONTANT"), tr("FRÉQUENCE"), tr("COMPTE"),
        tr("PROCHAINE ÉCHÉANCE"), tr("STATUT"), QString()
    });
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setFocusPolicy(Qt::NoFocus);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Fixed);
    m_table->setColumnWidth(6, 82);

    tableOuter->addWidget(m_table, 1);
    mainLayout->addWidget(tableCard, 1);
}

QDate RecurrencesPage::prochaineOccurrence(const Recurrence &r) const
{
    return r.occurrenceApres(r.prochaineDate());
}

void RecurrencesPage::rafraichir()
{
    QString erreur;
    const QList<Recurrence> items = m_recurrences.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    QSet<int> joursAvecEcheance;
    const QDate aujourdhui = QDate::currentDate();
    for (const Recurrence &r : items) {
        if (!r.isActive()) continue;
        QDate d=r.prochaineDate();
        const QDate finMois(aujourdhui.year(),aujourdhui.month(),aujourdhui.daysInMonth());
        // Limite défensive pour des dates historiques très éloignées.
        for (int i=0;i<10000 && d.isValid() && d<=finMois;++i) {
            if (r.dateFin().isValid() && d>r.dateFin()) break;
            if (d.year()==aujourdhui.year() && d.month()==aujourdhui.month()) joursAvecEcheance.insert(d.day());
            const QDate suivante=r.occurrenceApres(d);
            if (!suivante.isValid() || suivante<=d) break;
            d=suivante;
        }
    }

    rafraichirEcheancesProches(items);
    rafraichirCalendrier(joursAvecEcheance);
    rafraichirTableau(items);
}

void RecurrencesPage::rafraichirEcheancesProches(const QList<Recurrence> &items)
{
    while (m_echeancesLayout->count() > 0) {
        QLayoutItem *it = m_echeancesLayout->takeAt(0);
        if (it->widget()) it->widget()->deleteLater();
        delete it;
    }

    const QDate aujourdhui = QDate::currentDate();
    const QDate limite = aujourdhui.addDays(7);

    QString erreur;
    QHash<int, QString> nomCompte;
    for (const Compte &c : m_comptes.findAll(&erreur)) {
        nomCompte.insert(c.id(), c.nom());
    }

    QList<Recurrence> projections;
    QHash<int,QDate> premieres;
    for (const Recurrence &modele : items) {
        if (!modele.isActive()) continue;
        QDate d=modele.prochaineDate();
        premieres.insert(modele.id(),d);
        for (int i=0;i<10000 && d.isValid() && d<=limite;++i) {
            if (modele.dateFin().isValid() && d>modele.dateFin()) break;
            // Afficher le premier retard, puis les échéances à venir.
            if (d>=aujourdhui || d==modele.prochaineDate()) {
                Recurrence copie=modele; copie.setProchaineDate(d); projections.append(copie);
            }
            const QDate suivante=modele.occurrenceApres(d);
            if (!suivante.isValid() || suivante<=d) break;
            d=suivante;
        }
    }
    std::sort(projections.begin(),projections.end(),[](const Recurrence &a,const Recurrence &b){
        return a.prochaineDate()==b.prochaineDate()?a.id()<b.id():a.prochaineDate()<b.prochaineDate();
    });
    int count = 0;
    for (const Recurrence &r : projections) {

        ++count;
        const int recId = r.id();
        const qint64 joursEcart = aujourdhui.daysTo(r.prochaineDate());
        QString ecartStr = joursEcart < 0 ? tr("en retard de %n jour(s)",nullptr,static_cast<int>(-joursEcart))
            : joursEcart == 0 ? tr("aujourd'hui")
            : tr("dans %n jour(s)", nullptr, static_cast<int>(joursEcart));

        auto *row = new QFrame(this);
        row->setProperty("role", QStringLiteral("recurrence-row"));
        auto *hl = new QHBoxLayout(row);
        hl->setContentsMargins(12, 10, 12, 10);
        hl->setSpacing(12);

        auto *dateBox = new QVBoxLayout();
        dateBox->setSpacing(0);
        auto *jourLbl = new QLabel(QString::number(r.prochaineDate().day()), row);
        jourLbl->setProperty("role", QStringLiteral("date-number"));
        auto *moisLbl = new QLabel(r.prochaineDate().toString(QStringLiteral("MMM")), row);
        moisLbl->setProperty("role", QStringLiteral("date-month"));
        dateBox->addWidget(jourLbl);
        dateBox->addWidget(moisLbl);

        auto *infoBox = new QVBoxLayout();
        infoBox->setSpacing(2);
        auto *nomLbl = new QLabel(r.nom(), row);
        nomLbl->setProperty("role", QStringLiteral("recurrence-name"));
        auto *metaLbl = new QLabel(
            tr("%1 · %2 · %3").arg(r.frequence(), nomCompte.value(r.accountId()), ecartStr), row);
        metaLbl->setProperty("role", QStringLiteral("recurrence-meta"));
        infoBox->addWidget(nomLbl);
        infoBox->addWidget(metaLbl);

        auto *montantLbl = new QLabel(Formatage::montantSigne(r.montantDelta()), row);
        montantLbl->setProperty("role", QStringLiteral("recurrence-amount"));
        montantLbl->setProperty("tone", r.type() == Recurrence::Type::Approvisionnement
                                            ? QStringLiteral("positive")
                                            : QStringLiteral("negative"));

        // Bouton renommé "Valider" (au lieu de "Payer maintenant")
        auto *btnValider = new QPushButton(tr("Valider"), row);
        btnValider->setEnabled(premieres.value(recId)==r.prochaineDate());
        if (!btnValider->isEnabled()) btnValider->setToolTip(tr("Validez d’abord l’échéance précédente."));
        btnValider->setCursor(Qt::PointingHandCursor);
        btnValider->setProperty("variant", QStringLiteral("secondary"));
        btnValider->setProperty("role", QStringLiteral("compact-button"));
        const QDate dateEcheance=r.prochaineDate();
        connect(btnValider, &QPushButton::clicked, this, [this, recId, dateEcheance]() {
            QString erreur;
            const Recurrence actuelle=m_recurrences.findById(recId,&erreur);
            if (!erreur.isEmpty() || actuelle.isNull() || actuelle.prochaineDate()!=dateEcheance) { rafraichir(); return; }
            onValiderEcheance(recId);
        });

        hl->addLayout(dateBox);
        hl->addLayout(infoBox, 1);
        hl->addWidget(montantLbl);
        hl->addWidget(btnValider);
        m_echeancesLayout->addWidget(row);
    }

    if (count == 0) {
        auto *vide = new QLabel(tr("Aucune échéance dans les 7 prochains jours."), this);
        vide->setProperty("role", QStringLiteral("muted"));
        m_echeancesLayout->addWidget(vide);
    }
}

void RecurrencesPage::rafraichirCalendrier(const QSet<int> &joursAvecEcheance)
{
    while (m_calendrierGrille->count() > 0) {
        QLayoutItem *it = m_calendrierGrille->takeAt(0);
        if (it->widget()) it->widget()->deleteLater();
        delete it;
    }

    const QDate aujourdhui = QDate::currentDate();
    QLocale fr(QLocale::French);
    QString titre = fr.toString(aujourdhui, QStringLiteral("MMMM yyyy"));
    if (!titre.isEmpty()) titre[0] = titre.at(0).toUpper();
    m_calendrierTitre->setText(titre);

    const QStringList joursEntete = {tr("L"), tr("M"), tr("M"), tr("J"), tr("V"), tr("S"), tr("D")};
    for (int c = 0; c < 7; ++c) {
        auto *h = new QLabel(joursEntete.at(c), this);
        h->setAlignment(Qt::AlignCenter);
        h->setProperty("role", QStringLiteral("calendar-heading"));
        m_calendrierGrille->addWidget(h, 0, c);
    }

    const QDate premierJour(aujourdhui.year(), aujourdhui.month(), 1);
    const int offsetCol = premierJour.dayOfWeek() - 1;
    const int nbJours = aujourdhui.daysInMonth();

    for (int jour = 1; jour <= nbJours; ++jour) {
        const int idx = offsetCol + (jour - 1);
        const int r = 1 + (idx / 7);
        const int c = idx % 7;

        const bool estAujourd = (jour == aujourdhui.day());
        const bool aEcheance = joursAvecEcheance.contains(jour);

        const QString texte = aEcheance ? tr("%1\n•").arg(jour) : QString::number(jour);
        auto *cell = new QLabel(texte, this);
        cell->setAlignment(Qt::AlignCenter);
        cell->setFixedHeight(32);
        cell->setProperty("role", QStringLiteral("calendar-day"));
        cell->setProperty("today", estAujourd);
        cell->setProperty("hasDue", aEcheance);
        m_calendrierGrille->addWidget(cell, r, c);
    }
}

void RecurrencesPage::rafraichirTableau(const QList<Recurrence> &items)
{
    QString erreur;
    QHash<int, QString> nomCompte;
    for (const Compte &c : m_comptes.findAll(&erreur)) {
        nomCompte.insert(c.id(), c.nom());
    }

    m_table->setRowCount(items.size());
    for (int i = 0; i < items.size(); ++i) {
        const Recurrence &r = items.at(i);
        const int recId = r.id();

        auto *nomItem = new QTableWidgetItem(r.nom());
        nomItem->setFlags((nomItem->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsEnabled);
        m_table->setItem(i, 0, nomItem);

        auto *montantItem = new QTableWidgetItem(Formatage::montantSigne(r.montantDelta()));
        montantItem->setFlags((montantItem->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsEnabled);
        m_table->setItem(i, 1, montantItem);

        auto *freqItem = new QTableWidgetItem(r.frequence());
        freqItem->setFlags((freqItem->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsEnabled);
        m_table->setItem(i, 2, freqItem);

        auto *compteItem = new QTableWidgetItem(nomCompte.value(r.accountId()));
        compteItem->setFlags((compteItem->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsEnabled);
        m_table->setItem(i, 3, compteItem);

        const QString dateStr = r.prochaineDate().isValid()
            ? r.prochaineDate().toString(QStringLiteral("dd/MM/yyyy"))
            : QStringLiteral("—");
        auto *dateItem = new QTableWidgetItem(dateStr);
        dateItem->setFlags((dateItem->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsEnabled);
        m_table->setItem(i, 4, dateItem);

        auto *btnStatut = new QPushButton(r.isActive() ? tr("Active") : tr("En pause"), m_table);
        btnStatut->setCheckable(true);
        btnStatut->setChecked(r.isActive());
        btnStatut->setCursor(Qt::PointingHandCursor);
        btnStatut->setProperty("role", QStringLiteral("recurrence-status-toggle"));
        connect(btnStatut, &QPushButton::clicked, this, [this, recId](bool checked) {
            onToggleActive(recId, checked);
        });
        m_table->setCellWidget(i, 5, btnStatut);

        auto *actWrap = new QWidget(m_table);
        auto *actLayout = new QHBoxLayout(actWrap);
        actLayout->setContentsMargins(0, 0, 0, 0);
        actLayout->setSpacing(4);
        actLayout->setAlignment(Qt::AlignCenter);

        auto *btnEdit = new QPushButton(QStringLiteral("✎"), actWrap);
        btnEdit->setFixedSize(26, 26);
        btnEdit->setProperty("role", QStringLiteral("icon-btn"));
        connect(btnEdit, &QPushButton::clicked, this, [this, recId]() {
            onModifierRecurrence(recId);
        });

        auto *btnDel = new QPushButton(QStringLiteral("🗑"), actWrap);
        btnDel->setFixedSize(26, 26);
        btnDel->setProperty("role", QStringLiteral("icon-btn"));
        connect(btnDel, &QPushButton::clicked, this, [this, recId]() {
            onSupprimerRecurrence(recId);
        });

        actLayout->addWidget(btnEdit);
        actLayout->addWidget(btnDel);
        m_table->setCellWidget(i, 6, actWrap);
        m_table->setRowHeight(i, 44);
    }
}

void RecurrencesPage::onValiderEcheance(int id)
{
    QString erreur;
    Recurrence r = m_recurrences.findById(id, &erreur);
    if (!erreur.isEmpty() || r.isNull()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    if (!r.isActive() || !r.prochaineDate().isValid()) {
        QMessageBox::warning(this, tr("Échéance invalide"), tr("Cette récurrence n’est pas active ou sa date est invalide."));
        return;
    }
    if (r.prochaineDate()>QDate::currentDate() &&
        QMessageBox::question(this,tr("Validation anticipée"),tr("Enregistrer cette transaction à sa date d’échéance future ?"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
    int nombre=0;
    if (!m_recurrences.genererEcheances(r.prochaineDate(),&nombre,&erreur,id)) {
        QMessageBox::warning(this,tr("Erreur"),erreur); return;
    }
    DataNotifier::instance().notifier();
}

void RecurrencesPage::onToggleActive(int id, bool active)
{
    QString erreur;
    if (!m_recurrences.setActive(id, active, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }
    DataNotifier::instance().notifier();
}

void RecurrencesPage::onNouvelleRecurrence()
{
    QString erreur;
    const QList<Compte> comptes = m_comptes.findAll(&erreur);
    const QList<Category> categories = m_categories.findAll(&erreur);

    RecurrenceDialog dlg(comptes, categories, Recurrence(), this);
    if (dlg.exec() != QDialog::Accepted) return;

    Recurrence r = dlg.recurrence();
    if (!m_recurrences.create(r, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }
    DataNotifier::instance().notifier();
}

void RecurrencesPage::onModifierRecurrence(int id)
{
    QString erreur;
    const Recurrence existante = m_recurrences.findById(id, &erreur);
    if (!erreur.isEmpty() || existante.isNull()) return;

    const QList<Compte> comptes = m_comptes.findAll(&erreur);
    const QList<Category> categories = m_categories.findAll(&erreur);

    RecurrenceDialog dlg(comptes, categories, existante, this);
    if (dlg.exec() != QDialog::Accepted) return;

    if (!m_recurrences.update(dlg.recurrence(), &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }
    DataNotifier::instance().notifier();
}

void RecurrencesPage::onSupprimerRecurrence(int id)
{
    QString erreur;
    const Recurrence existante = m_recurrences.findById(id, &erreur);
    if (!erreur.isEmpty() || existante.isNull()) return;

    if (QMessageBox::question(this, tr("Supprimer la récurrence"),
                              tr("Supprimer « %1 » ?").arg(existante.nom()),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    if (!m_recurrences.remove(id, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }
    DataNotifier::instance().notifier();
}

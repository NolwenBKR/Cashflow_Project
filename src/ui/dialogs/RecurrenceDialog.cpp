#include "RecurrenceDialog.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

RecurrenceDialog::RecurrenceDialog(const QList<Compte> &comptes,
                                   const QList<Category> &categories,
                                   const Recurrence &recurrence,
                                   QWidget *parent)
    : QDialog(parent)
    , m_initial(recurrence)
{
    setModal(true);
    setMinimumWidth(520);
    setWindowTitle(recurrence.isNull() ? tr("Nouvelle récurrence") : tr("Modifier la récurrence"));

    buildUi(comptes, categories);
    peupler(recurrence);
    mettreAJourChampsFrequence();
    mettreAJourApercuEcheances();
    mettreAJourValidation();
}

void RecurrenceDialog::buildUi(const QList<Compte> &comptes, const QList<Category> &categories)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // 1. Nom + Montant
    auto *rowNomMontant = new QHBoxLayout();
    rowNomMontant->setSpacing(14);

    auto *nomCol = new QVBoxLayout();
    nomCol->setSpacing(6);
    auto *nomLbl = new QLabel(tr("Nom"), this);
    nomLbl->setProperty("role", QStringLiteral("field-label"));
    m_nomEdit = new QLineEdit(this);
    m_nomEdit->setPlaceholderText(tr("Ex. Loyer, Salaire, Canal+..."));
    nomCol->addWidget(nomLbl);
    nomCol->addWidget(m_nomEdit);

    auto *montantCol = new QVBoxLayout();
    montantCol->setSpacing(6);
    auto *montantLbl = new QLabel(tr("Montant"), this);
    montantLbl->setProperty("role", QStringLiteral("field-label"));
    m_montantSpin = new QSpinBox(this);
    m_montantSpin->setRange(1, 1999999999);
    m_montantSpin->setSingleStep(1000);
    m_montantSpin->setGroupSeparatorShown(true);
    m_montantSpin->setSuffix(QStringLiteral(" FCFA"));
    montantCol->addWidget(montantLbl);
    montantCol->addWidget(m_montantSpin);

    rowNomMontant->addLayout(nomCol, 3);
    rowNomMontant->addLayout(montantCol, 2);
    root->addLayout(rowNomMontant);

    // 2. Compte + Catégorie
    auto *rowCompteCat = new QHBoxLayout();
    rowCompteCat->setSpacing(14);

    auto *compteCol = new QVBoxLayout();
    compteCol->setSpacing(6);
    auto *compteLbl = new QLabel(tr("Compte"), this);
    compteLbl->setProperty("role", QStringLiteral("field-label"));
    m_compteCombo = new QComboBox(this);
    for (const Compte &c : comptes) {
        m_compteCombo->addItem(c.nom(), c.id());
    }
    compteCol->addWidget(compteLbl);
    compteCol->addWidget(m_compteCombo);

    auto *catCol = new QVBoxLayout();
    catCol->setSpacing(6);
    auto *catLbl = new QLabel(tr("Catégorie"), this);
    catLbl->setProperty("role", QStringLiteral("field-label"));
    m_categorieCombo = new QComboBox(this);
    m_categorieCombo->setObjectName(QStringLiteral("categorieCombo"));
    for (const Category &cat : categories) {
        m_categorieCombo->addItem(cat.nom(), cat.id());
    }
    catCol->addWidget(catLbl);
    catCol->addWidget(m_categorieCombo);

    rowCompteCat->addLayout(compteCol, 1);
    rowCompteCat->addLayout(catCol, 1);
    root->addLayout(rowCompteCat);

    // 3. Fréquence (4 boutons exclusifs)
    auto *freqLbl = new QLabel(tr("Fréquence"), this);
    freqLbl->setProperty("role", QStringLiteral("field-label"));
    root->addWidget(freqLbl);

    m_freqGroup = new QButtonGroup(this);
    m_freqGroup->setExclusive(true);

    m_btnQuotidienne = new QPushButton(tr("Quotidienne"), this);
    m_btnHebdomadaire = new QPushButton(tr("Hebdomadaire"), this);
    m_btnMensuelle = new QPushButton(tr("Mensuelle"), this);
    m_btnAnnuelle = new QPushButton(tr("Annuelle"), this);

    const QList<QPair<QPushButton *, int>> freqBtns = {
        {m_btnQuotidienne, 0},
        {m_btnHebdomadaire, 1},
        {m_btnMensuelle, 2},
        {m_btnAnnuelle, 3}
    };

    auto *freqRow = new QHBoxLayout();
    freqRow->setSpacing(8);
    for (const auto &p : freqBtns) {
        p.first->setCheckable(true);
        p.first->setCursor(Qt::PointingHandCursor);
        p.first->setProperty("role", QStringLiteral("filter-pill"));
        m_freqGroup->addButton(p.first, p.second);
        freqRow->addWidget(p.first, 1);
    }
    root->addLayout(freqRow);
    connect(m_freqGroup, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, &RecurrenceDialog::onFrequenceChanged);

    // 4. Détail dynamique selon la fréquence
    m_freqDetailWidget = new QWidget(this);
    auto *freqDetailLayout = new QHBoxLayout(m_freqDetailWidget);
    freqDetailLayout->setContentsMargins(0, 0, 0, 0);
    freqDetailLayout->setSpacing(14);

    auto *moisCol = new QVBoxLayout();
    moisCol->setSpacing(6);
    m_moisLabel = new QLabel(tr("Mois"), m_freqDetailWidget);
    m_moisLabel->setProperty("role", QStringLiteral("field-label"));
    m_moisCombo = new QComboBox(m_freqDetailWidget);
    QLocale fr(QLocale::French);
    for (int m = 1; m <= 12; ++m) {
        QString nomMois = fr.monthName(m);
        if (!nomMois.isEmpty()) {
            nomMois[0] = nomMois.at(0).toUpper();
        }
        m_moisCombo->addItem(nomMois, m);
    }
    moisCol->addWidget(m_moisLabel);
    moisCol->addWidget(m_moisCombo);

    auto *jourCol = new QVBoxLayout();
    jourCol->setSpacing(6);
    m_jourLabel = new QLabel(tr("Jour"), m_freqDetailWidget);
    m_jourLabel->setProperty("role", QStringLiteral("field-label"));
    m_jourCombo = new QComboBox(m_freqDetailWidget);
    jourCol->addWidget(m_jourLabel);
    jourCol->addWidget(m_jourCombo);

    freqDetailLayout->addLayout(moisCol, 1);
    freqDetailLayout->addLayout(jourCol, 1);
    root->addWidget(m_freqDetailWidget);

    connect(m_moisCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &RecurrenceDialog::mettreAJourApercuEcheances);
    connect(m_jourCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &RecurrenceDialog::mettreAJourApercuEcheances);

    // 5. Première échéance + Fin sur la MÊME ligne
    auto *rowEcheanceFin = new QHBoxLayout();
    rowEcheanceFin->setSpacing(14);

    auto *debutCol = new QVBoxLayout();
    debutCol->setSpacing(6);
    auto *debutLbl = new QLabel(tr("Première échéance"), this);
    debutLbl->setProperty("role", QStringLiteral("field-label"));
    m_premiereEcheanceEdit = new QDateEdit(this);
    m_premiereEcheanceEdit->setCalendarPopup(true);
    m_premiereEcheanceEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    debutCol->addWidget(debutLbl);
    debutCol->addWidget(m_premiereEcheanceEdit);

    auto *finCol = new QVBoxLayout();
    finCol->setSpacing(6);
    auto *finLbl = new QLabel(tr("Fin"), this);
    finLbl->setProperty("role", QStringLiteral("field-label"));
    auto *finControls = new QHBoxLayout();
    finControls->setSpacing(8);

    m_finModeCombo = new QComboBox(this);
    m_finModeCombo->addItem(tr("Jamais"), 0);
    m_finModeCombo->addItem(tr("Date de fin"), 1);

    m_dateFinEdit = new QDateEdit(this);
    m_dateFinEdit->setCalendarPopup(true);
    m_dateFinEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_dateFinEdit->setEnabled(false);

    finControls->addWidget(m_finModeCombo, 1);
    finControls->addWidget(m_dateFinEdit, 1);

    finCol->addWidget(finLbl);
    finCol->addLayout(finControls);

    rowEcheanceFin->addLayout(debutCol, 1);
    rowEcheanceFin->addLayout(finCol, 1);
    root->addLayout(rowEcheanceFin);

    connect(m_premiereEcheanceEdit, &QDateEdit::dateChanged,
            this, &RecurrenceDialog::mettreAJourApercuEcheances);
    connect(m_finModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &RecurrenceDialog::onFinOptionChanged);
    connect(m_dateFinEdit, &QDateEdit::dateChanged,
            this, &RecurrenceDialog::mettreAJourValidation);

    // 6. Aperçu des prochaines échéances
    m_apercuLabel = new QLabel(this);
    m_apercuLabel->setWordWrap(true);
    m_apercuLabel->setObjectName(QStringLiteral("recurrencePreviewLabel"));
    root->addWidget(m_apercuLabel);

    // 7. Pied de dialogue
    auto *footer = new QHBoxLayout();
    footer->addStretch();

    auto *btnAnnuler = new QPushButton(tr("Annuler"), this);
    btnAnnuler->setProperty("variant", QStringLiteral("secondary"));
    connect(btnAnnuler, &QPushButton::clicked, this, &QDialog::reject);

    m_btnEnregistrer = new QPushButton(
        m_initial.isNull() ? tr("Enregistrer") : tr("Mettre à jour"), this);
    m_btnEnregistrer->setProperty("variant", QStringLiteral("primary"));
    m_btnEnregistrer->setDefault(true);
    connect(m_btnEnregistrer, &QPushButton::clicked, this, &QDialog::accept);

    footer->addWidget(btnAnnuler);
    footer->addWidget(m_btnEnregistrer);
    root->addLayout(footer);

    connect(m_nomEdit, &QLineEdit::textChanged, this, &RecurrenceDialog::mettreAJourValidation);
    connect(m_montantSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &RecurrenceDialog::mettreAJourValidation);
}

void RecurrenceDialog::peupler(const Recurrence &r)
{
    const QDate aujourdhui = QDate::currentDate();
    if (r.isNull()) {
        m_montantSpin->setValue(10000);
        m_premiereEcheanceEdit->setDate(aujourdhui);
        m_dateFinEdit->setDate(aujourdhui.addMonths(6));
        m_frequence = QStringLiteral("mensuelle");
        m_btnMensuelle->setChecked(true);
        return;
    }

    m_nomEdit->setText(r.nom());
    m_montantSpin->setValue(static_cast<int>(r.montant()));

    const int idxCompte = m_compteCombo->findData(r.accountId());
    if (idxCompte >= 0) m_compteCombo->setCurrentIndex(idxCompte);

    const int idxCat = m_categorieCombo->findData(r.categoryId());
    if (idxCat >= 0) m_categorieCombo->setCurrentIndex(idxCat);

    m_frequence = r.frequence().isEmpty() ? QStringLiteral("mensuelle") : r.frequence();
    if (m_frequence == QStringLiteral("quotidienne")) m_btnQuotidienne->setChecked(true);
    else if (m_frequence == QStringLiteral("hebdomadaire")) m_btnHebdomadaire->setChecked(true);
    else if (m_frequence == QStringLiteral("annuelle")) m_btnAnnuelle->setChecked(true);
    else m_btnMensuelle->setChecked(true);

    m_premiereEcheanceEdit->setDate(r.prochaineDate().isValid() ? r.prochaineDate() : aujourdhui);
    if (r.dateFin().isValid()) {
        m_finModeCombo->setCurrentIndex(1);
        m_dateFinEdit->setEnabled(true);
        m_dateFinEdit->setDate(r.dateFin());
    } else {
        m_finModeCombo->setCurrentIndex(0);
        m_dateFinEdit->setEnabled(false);
        m_dateFinEdit->setDate(aujourdhui.addMonths(6));
    }
}

void RecurrenceDialog::onFrequenceChanged(int id)
{
    switch (id) {
    case 0: m_frequence = QStringLiteral("quotidienne"); break;
    case 1: m_frequence = QStringLiteral("hebdomadaire"); break;
    case 3: m_frequence = QStringLiteral("annuelle"); break;
    case 2:
    default: m_frequence = QStringLiteral("mensuelle"); break;
    }
    mettreAJourChampsFrequence();
    mettreAJourApercuEcheances();
}

void RecurrenceDialog::onFinOptionChanged(int index)
{
    const bool avecDateFin = (index == 1);
    m_dateFinEdit->setEnabled(avecDateFin);
    if (avecDateFin && m_dateFinEdit->date() < m_premiereEcheanceEdit->date()) {
        m_dateFinEdit->setDate(m_premiereEcheanceEdit->date());
    }
    mettreAJourApercuEcheances();
    mettreAJourValidation();
}

void RecurrenceDialog::mettreAJourChampsFrequence()
{
    m_jourCombo->clear();
    m_freqDetailWidget->show();

    const bool estQuotidienne = (m_frequence == QStringLiteral("quotidienne"));
    const bool estHebdomadaire = (m_frequence == QStringLiteral("hebdomadaire"));
    const bool estMensuelle = (m_frequence == QStringLiteral("mensuelle"));
    const bool estAnnuelle = (m_frequence == QStringLiteral("annuelle"));

    // Mois : visible mais désactivé hors fréquence annuelle
    m_moisLabel->setEnabled(estAnnuelle);
    m_moisCombo->setEnabled(estAnnuelle);

    // Jour : désactivé en quotidienne, actif sinon
    m_jourLabel->setEnabled(!estQuotidienne);
    m_jourCombo->setEnabled(!estQuotidienne);

    if (estHebdomadaire) {
        m_jourLabel->setText(tr("Jour de la semaine (1–7)"));
        QLocale fr(QLocale::French);
        for (int j = 1; j <= 7; ++j) {
            QString nomJour = fr.dayName(j);
            if (!nomJour.isEmpty()) {
                nomJour[0] = nomJour.at(0).toUpper();
            }
            m_jourCombo->addItem(tr("%1 — %2").arg(j).arg(nomJour), j);
        }
        const int defJour = qBound(1, m_premiereEcheanceEdit->date().dayOfWeek(), 7);
        m_jourCombo->setCurrentIndex(defJour - 1);
    } else if (estMensuelle) {
        m_jourLabel->setText(tr("Jour du mois (1–31)"));
        for (int j = 1; j <= 31; ++j) {
            m_jourCombo->addItem(j == 1 ? tr("Le 1er") : tr("Le %1").arg(j), j);
        }
        const int defJour = qBound(1, m_premiereEcheanceEdit->date().day(), 31);
        m_jourCombo->setCurrentIndex(defJour - 1);
    } else if (estAnnuelle) {
        m_jourLabel->setText(tr("Jour (1–31)"));
        for (int j = 1; j <= 31; ++j) {
            m_jourCombo->addItem(QString::number(j), j);
        }
        const QDate d = m_premiereEcheanceEdit->date();
        m_moisCombo->setCurrentIndex(qBound(0, d.month() - 1, 11));
        m_jourCombo->setCurrentIndex(qBound(0, d.day() - 1, 30));
    } else {
        m_jourLabel->setText(tr("Jour"));
        for (int j = 1; j <= 31; ++j) {
            m_jourCombo->addItem(QString::number(j), j);
        }
    }
}

QDate RecurrenceDialog::calculerProchaineOccurrence(const QDate &courante, const QString &freq) const
{
    if (!courante.isValid()) return QDate();
    if (freq == QStringLiteral("quotidienne")) return courante.addDays(1);
    if (freq == QStringLiteral("hebdomadaire")) return courante.addDays(7);
    if (freq == QStringLiteral("annuelle")) return courante.addYears(1);
    return courante.addMonths(1);
}

void RecurrenceDialog::mettreAJourApercuEcheances()
{
    QDate d1 = m_premiereEcheanceEdit->date();
    if (!d1.isValid()) {
        m_apercuLabel->clear();
        return;
    }

    if (m_frequence == QStringLiteral("hebdomadaire") && m_jourCombo->currentData().isValid()) {
        const int cible = m_jourCombo->currentData().toInt();
        while (d1.dayOfWeek() != cible) {
            d1 = d1.addDays(1);
        }
    } else if (m_frequence == QStringLiteral("mensuelle") && m_jourCombo->currentData().isValid()) {
        const int jour = qMin(m_jourCombo->currentData().toInt(), d1.daysInMonth());
        d1.setDate(d1.year(), d1.month(), jour);
    } else if (m_frequence == QStringLiteral("annuelle")
               && m_moisCombo->currentData().isValid()
               && m_jourCombo->currentData().isValid()) {
        const int mois = m_moisCombo->currentData().toInt();
        const int maxJ = QDate(d1.year(), mois, 1).daysInMonth();
        const int jour = qMin(m_jourCombo->currentData().toInt(), maxJ);
        QDate candidate(d1.year(), mois, jour);
        if (candidate < d1) {
            const int nextMax = QDate(d1.year() + 1, mois, 1).daysInMonth();
            candidate.setDate(d1.year() + 1, mois, qMin(jour, nextMax));
        }
        d1 = candidate;
    }

    const QDate d2 = calculerProchaineOccurrence(d1, m_frequence);
    const QDate d3 = calculerProchaineOccurrence(d2, m_frequence);

    m_apercuLabel->setText(tr("Prochaines échéances : %1 · %2 · %3")
                               .arg(d1.toString(QStringLiteral("dd/MM/yyyy")),
                                    d2.toString(QStringLiteral("dd/MM/yyyy")),
                                    d3.toString(QStringLiteral("dd/MM/yyyy"))));
}

void RecurrenceDialog::mettreAJourValidation()
{
    bool finOk = true;
    if (m_finModeCombo->currentData().toInt() == 1) {
        finOk = m_dateFinEdit->date().isValid()
                && m_dateFinEdit->date() >= m_premiereEcheanceEdit->date();
    }

    const bool ok = !m_nomEdit->text().trimmed().isEmpty()
                    && m_montantSpin->value() > 0
                    && m_compteCombo->count() > 0
                    && m_categorieCombo->count() > 0
                    && finOk;
    m_btnEnregistrer->setEnabled(ok);
}

Recurrence RecurrenceDialog::recurrence() const
{
    Recurrence r = m_initial;
    r.setNom(m_nomEdit->text().trimmed());
    r.setMontant(static_cast<qint64>(m_montantSpin->value()));
    r.setAccountId(m_compteCombo->currentData().toInt());
    r.setCategoryId(m_categorieCombo->currentData().toInt());
    r.setFrequence(m_frequence);
    r.setIntervalle(1);

    const int catId = r.categoryId();
    // Si la catégorie sélectionnée est un approvisionnement, on aligne le type
    r.setType(Recurrence::Type::Depense);
    Q_UNUSED(catId);

    const QDate debut = m_premiereEcheanceEdit->date();
    r.setProchaineDate(debut);

    if (m_frequence == QStringLiteral("hebdomadaire")) {
        r.setJourSemaine(m_jourCombo->currentData().toInt());
        r.setJourMois(debut.day());
        r.setMoisAnnee(debut.month());
    } else if (m_frequence == QStringLiteral("mensuelle")) {
        r.setJourMois(m_jourCombo->currentData().toInt());
        r.setJourSemaine(debut.dayOfWeek());
        r.setMoisAnnee(debut.month());
    } else if (m_frequence == QStringLiteral("annuelle")) {
        r.setMoisAnnee(m_moisCombo->currentData().toInt());
        r.setJourMois(m_jourCombo->currentData().toInt());
        r.setJourSemaine(debut.dayOfWeek());
    } else {
        r.setJourSemaine(debut.dayOfWeek());
        r.setJourMois(debut.day());
        r.setMoisAnnee(debut.month());
    }

    if (m_finModeCombo->currentData().toInt() == 1) {
        r.setDateFin(m_dateFinEdit->date());
    } else {
        r.setDateFin(QDate());
    }

    if (m_initial.isNull()) {
        r.setActive(true);
    }
    return r;
}

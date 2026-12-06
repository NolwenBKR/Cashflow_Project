#include "BudgetsPage.h"

#include "../../../core/services/DataNotifier.h"
#include "../../dialogs/BudgetDialog.h"
#include "../../utils/Formatage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QtMath>

BudgetsPage::BudgetsPage(QWidget *parent)
    : QWidget(parent)
    , m_moisCourant(QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1))
{
    buildUi();

    connect(m_btnMoisPrec, &QPushButton::clicked, this, &BudgetsPage::onMoisPrecedent);
    connect(m_btnMoisSuiv, &QPushButton::clicked, this, &BudgetsPage::onMoisSuivant);
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &BudgetsPage::rafraichir);

    rafraichir();
}

void BudgetsPage::buildUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 20, 24, 20);
    mainLayout->setSpacing(16);

    // 1. En-tête : titre/sous-titre à gauche + sélecteur de mois + bouton Nouveau budget à droite
    auto *titre = new QLabel(tr("Budgets"), this);
    titre->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700;"));
    auto *sousTitre = new QLabel(tr("Vos plafonds de dépenses et où vous en êtes."), this);
    sousTitre->setStyleSheet(QStringLiteral("color: #6B7280;"));

    auto *titreBox = new QVBoxLayout();
    titreBox->setSpacing(4);
    titreBox->addWidget(titre);
    titreBox->addWidget(sousTitre);

    m_btnMoisPrec = new QPushButton(QStringLiteral("<"), this);
    m_btnMoisPrec->setFixedSize(32, 34);
    m_btnMoisPrec->setCursor(Qt::PointingHandCursor);

    m_moisLabel = new QLabel(this);
    m_moisLabel->setMinimumWidth(145);
    m_moisLabel->setAlignment(Qt::AlignCenter);
    m_moisLabel->setStyleSheet(QStringLiteral("font-weight: 600; font-size: 14px;"));

    m_btnMoisSuiv = new QPushButton(QStringLiteral(">"), this);
    m_btnMoisSuiv->setFixedSize(32, 34);
    m_btnMoisSuiv->setCursor(Qt::PointingHandCursor);

    auto *dateSelectorBox = new QHBoxLayout();
    dateSelectorBox->setSpacing(6);
    dateSelectorBox->addWidget(m_btnMoisPrec);
    dateSelectorBox->addWidget(m_moisLabel);
    dateSelectorBox->addWidget(m_btnMoisSuiv);

    auto *btnNouveau = new QPushButton(tr("+ Nouveau budget"), this);
    btnNouveau->setCursor(Qt::PointingHandCursor);
    btnNouveau->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #0F766E; color: #FFFFFF; border: none;"
        "  border-radius: 8px; padding: 8px 16px; font-weight: 600; }"
        "QPushButton:hover { background-color: #115E59; }"
    ));
    connect(btnNouveau, &QPushButton::clicked, this, &BudgetsPage::onNouveauBudget);

    auto *topBar = new QHBoxLayout();
    topBar->addLayout(titreBox);
    topBar->addStretch();
    topBar->addLayout(dateSelectorBox);
    topBar->addSpacing(12);
    topBar->addWidget(btnNouveau);
    mainLayout->addLayout(topBar);

    // 2. Bannière d'alerte de dépassement
    m_alerteBanner = new QFrame(this);
    m_alerteBanner->setStyleSheet(QStringLiteral(
        "QFrame { background-color: #FEF2F2; border: 1px solid #FECACA; border-radius: 10px; }"
    ));
    auto *alerteLayout = new QHBoxLayout(m_alerteBanner);
    alerteLayout->setContentsMargins(16, 10, 16, 10);
    alerteLayout->setSpacing(12);

    m_alerteTexte = new QLabel(m_alerteBanner);
    m_alerteTexte->setWordWrap(true);
    m_alerteTexte->setStyleSheet(QStringLiteral("color: #991B1B; font-size: 13px; font-weight: 500;"));

    m_btnVoirDepenses = new QPushButton(tr("Voir les dépenses"), m_alerteBanner);
    m_btnVoirDepenses->setCursor(Qt::PointingHandCursor);
    m_btnVoirDepenses->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFFFFF; color: #111827; border: 1px solid #E5E7EB;"
        "  border-radius: 6px; padding: 6px 12px; font-weight: 600; font-size: 12px; }"
        "QPushButton:hover { background-color: #F9FAFB; }"
    ));
    connect(m_btnVoirDepenses, &QPushButton::clicked, this, [this]() {
        emit voirDepensesRequested(m_alerteCategoryIds, m_moisCourant);
    });

    alerteLayout->addWidget(m_alerteTexte, 1);
    alerteLayout->addWidget(m_btnVoirDepenses);
    m_alerteBanner->hide();
    mainLayout->addWidget(m_alerteBanner);

    // 3. Ligne des 4 cartes KPI
    auto *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);
    kpiRow->addWidget(buildKpiCard(tr("Total budgeté"), m_kpiTotalValeur, m_kpiTotalSousTitre), 1);
    kpiRow->addWidget(buildKpiCard(tr("Dépensé"), m_kpiDepenseValeur, m_kpiDepenseSousTitre), 1);
    kpiRow->addWidget(buildKpiCard(tr("Reste à dépenser"), m_kpiResteValeur, m_kpiResteSousTitre), 1);
    kpiRow->addWidget(buildKpiCard(tr("Budgets dépassés"), m_kpiDepassesValeur, m_kpiDepassesSousTitre), 1);
    mainLayout->addLayout(kpiRow);

    // 4. Carte principale "Suivi des budgets"
    auto *suiviCard = new QFrame(this);
    suiviCard->setProperty("role", QStringLiteral("card"));
    suiviCard->setStyleSheet(QStringLiteral(
        "QFrame[role=\"card\"] { background: #FFFFFF; border: 1px solid #E5E7EB; border-radius: 12px; }"
    ));
    auto *suiviLayout = new QVBoxLayout(suiviCard);
    suiviLayout->setContentsMargins(20, 18, 20, 18);
    suiviLayout->setSpacing(14);

    auto *headerSuivi = new QHBoxLayout();
    auto *suiviTitre = new QLabel(tr("Suivi des budgets"), suiviCard);
    suiviTitre->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 700;"));

    auto *legende = new QLabel(
        tr("<span style='color:#059669;'>●</span> Moins de 80 % : sous contrôle &nbsp;&nbsp;"
           "<span style='color:#D97706;'>●</span> 80 à 100 % : attention &nbsp;&nbsp;"
           "<span style='color:#DC2626;'>●</span> Plus de 100 % : dépassé"),
        suiviCard);
    legende->setStyleSheet(QStringLiteral("color: #6B7280; font-size: 12px;"));

    headerSuivi->addWidget(suiviTitre);
    headerSuivi->addStretch();
    headerSuivi->addWidget(legende);
    suiviLayout->addLayout(headerSuivi);

    m_listeScroll = new QScrollArea(suiviCard);
    m_listeScroll->setWidgetResizable(true);
    m_listeScroll->setFrameShape(QFrame::NoFrame);
    m_listeScroll->setStyleSheet(QStringLiteral("QScrollArea { background: transparent; }"));

    m_listeContainer = new QWidget(m_listeScroll);
    m_listeContainer->setStyleSheet(QStringLiteral("background: transparent;"));
    m_listeLayout = new QVBoxLayout(m_listeContainer);
    m_listeLayout->setContentsMargins(0, 0, 0, 0);
    m_listeLayout->setSpacing(12);
    m_listeLayout->addStretch();

    m_listeScroll->setWidget(m_listeContainer);
    suiviLayout->addWidget(m_listeScroll, 1);

    mainLayout->addWidget(suiviCard, 1);
}

QFrame *BudgetsPage::buildKpiCard(const QString &titre, QLabel *&valeurLabel, QLabel *&sousTitreLabel)
{
    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("kpiCard"));
    card->setStyleSheet(QStringLiteral(
        "QFrame#kpiCard { background: #FFFFFF; border: 1px solid #E5E7EB; border-radius: 12px; }"
        "QFrame#kpiCard QLabel { border: none; border-radius: 0px; background: transparent; }"
    ));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(6);

    auto *lblTitre = new QLabel(titre, card);
    lblTitre->setStyleSheet(QStringLiteral("color: #6B7280; font-size: 13px; font-weight: 500;"));

    valeurLabel = new QLabel(QStringLiteral("0 FCFA"), card);
    valeurLabel->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: #111827;"));

    sousTitreLabel = new QLabel(QString(), card);
    sousTitreLabel->setStyleSheet(QStringLiteral("color: #6B7280; font-size: 12px;"));

    layout->addWidget(lblTitre);
    layout->addWidget(valeurLabel);
    layout->addWidget(sousTitreLabel);
    return card;
}

void BudgetsPage::clearBudgetCards()
{
    while (m_listeLayout->count() > 1) {
        QLayoutItem *item = m_listeLayout->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
}

QWidget *BudgetsPage::buildBudgetRowCard(const BudgetItemView &item)
{
    auto *card = new QFrame(m_listeContainer);
    card->setObjectName(QStringLiteral("budgetRowCard"));
    card->setStyleSheet(QStringLiteral(
        "QFrame#budgetRowCard { background: #FFFFFF; border: 1px solid #E5E7EB; border-radius: 10px; }"
        "QFrame#budgetRowCard QLabel { border: none; border-radius: 0px; background: transparent; }"
    ));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(10);

    // Ligne haute : Nom + badges catégories défilables à gauche ; Dates (début -> fin) + Modifier + Supprimer à droite
    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(8);

    auto *nomLbl = new QLabel(item.nom, card);
    nomLbl->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 700; color: #111827;"));
    topRow->addWidget(nomLbl);

    // Zone défilable horizontalement pour les catégories concernées
    auto *badgesContent = new QWidget();
    badgesContent->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    auto *badgesLayout = new QHBoxLayout(badgesContent);
    badgesLayout->setContentsMargins(0, 0, 0, 0);
    badgesLayout->setSpacing(6);

    for (const Category &cat : item.categories) {
        auto *badge = new QLabel(cat.nom(), badgesContent);
        badge->setObjectName(QStringLiteral("budgetCategoryBadge"));
        const QString couleur = cat.couleur().isEmpty() ? QStringLiteral("#0F766E") : cat.couleur();
        badge->setStyleSheet(QStringLiteral(
            "QLabel#budgetCategoryBadge {"
            "  background-color: #F3F4F6;"
            "  color: %1;"
            "  border: 1px solid #E5E7EB;"
            "  border-radius: 10px;"
            "  padding: 2px 10px;"
            "  font-size: 12px;"
            "  font-weight: 600;"
            "}"
        ).arg(couleur));
        badgesLayout->addWidget(badge);
    }
    badgesLayout->addStretch();

    auto *badgesScroll = new QScrollArea(card);
    badgesScroll->setWidget(badgesContent);
    badgesScroll->setWidgetResizable(true);
    badgesScroll->setFrameShape(QFrame::NoFrame);
    badgesScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    badgesScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    badgesScroll->setFixedHeight(28);
    badgesScroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    badgesScroll->setStyleSheet(QStringLiteral(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
        "QScrollBar:horizontal { height: 4px; background: transparent; }"
        "QScrollBar::handle:horizontal { background: #CBD5E1; border-radius: 2px; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }"
    ));
    topRow->addWidget(badgesScroll, 1);

    // Affichage de dateDebut -> dateFin à la place de periode
    const QString debutStr = item.dateDebut.isValid()
        ? item.dateDebut.toString(QStringLiteral("dd/MM/yyyy"))
        : QStringLiteral("—");
    const QString finStr = item.dateFin.isValid()
        ? item.dateFin.toString(QStringLiteral("dd/MM/yyyy"))
        : QStringLiteral("—");
    const QString datesTexte = tr("%1 → %2").arg(debutStr, finStr);

    auto *datesLbl = new QLabel(datesTexte, card);
    datesLbl->setStyleSheet(QStringLiteral("color: #6B7280; font-size: 12px; font-weight: 500;"));
    topRow->addWidget(datesLbl);

    const int budgetId = item.id;
    auto *btnEdit = new QPushButton(QStringLiteral("✎"), card);
    btnEdit->setFixedSize(30, 28);
    btnEdit->setCursor(Qt::PointingHandCursor);
    btnEdit->setToolTip(tr("Modifier le budget"));
    connect(btnEdit, &QPushButton::clicked, this, [this, budgetId]() {
        onModifierBudget(budgetId);
    });

    auto *btnDelete = new QPushButton(QStringLiteral("🗑"), card);
    btnDelete->setFixedSize(30, 28);
    btnDelete->setCursor(Qt::PointingHandCursor);
    btnDelete->setToolTip(tr("Supprimer le budget"));
    connect(btnDelete, &QPushButton::clicked, this, [this, budgetId]() {
        onSupprimerBudget(budgetId);
    });

    topRow->addWidget(btnEdit);
    topRow->addWidget(btnDelete);
    layout->addLayout(topRow);

    // Barre de progression colorée selon le ratio dépensé / plafond et seuil d'alerte
    const double ratio = item.plafond > 0
        ? (static_cast<double>(item.depense) / static_cast<double>(item.plafond)) * 100.0
        : 0.0;
    const int pctAffiche = qRound(ratio);
    const int pctBarre = qBound(0, pctAffiche, 100);

    QString barreCouleur = QStringLiteral("#059669"); // Vert : sous contrôle
    QString statutCouleur = QStringLiteral("#059669");
    if (item.depense > item.plafond) {
        barreCouleur = QStringLiteral("#DC2626"); // Rouge : dépassé
        statutCouleur = QStringLiteral("#DC2626");
    } else if (pctAffiche >= item.seuilAlerte) {
        barreCouleur = QStringLiteral("#D97706"); // Ambre : attention
        statutCouleur = QStringLiteral("#D97706");
    }

    auto *bar = new QProgressBar(card);
    bar->setRange(0, 100);
    bar->setValue(pctBarre);
    bar->setTextVisible(false);
    bar->setFixedHeight(8);
    bar->setStyleSheet(QStringLiteral(
        "QProgressBar { background-color: #E5E7EB; border: none; border-radius: 4px; }"
        "QProgressBar::chunk { background-color: %1; border-radius: 4px; }"
    ).arg(barreCouleur));
    layout->addWidget(bar);

    // Ligne basse : Montant dépensé sur plafond + % à gauche ; état restant / dépassé à droite
    auto *bottomRow = new QHBoxLayout();
    auto *montantLbl = new QLabel(
        tr("<b>%1</b> sur %2 · %3 %")
            .arg(Formatage::montant(item.depense),
                 Formatage::montant(item.plafond))
            .arg(pctAffiche),
        card);
    montantLbl->setStyleSheet(QStringLiteral("color: #4B5563; font-size: 13px;"));

    QString statutTexte;
    if (item.depense > item.plafond) {
        statutTexte = tr("Dépassé de %1").arg(Formatage::montant(item.depense - item.plafond));
    } else if (item.depense == item.plafond && item.plafond > 0) {
        statutTexte = tr("Plafond atteint");
    } else {
        statutTexte = tr("Reste %1").arg(Formatage::montant(item.plafond - item.depense));
    }

    auto *statutLbl = new QLabel(statutTexte, card);
    statutLbl->setStyleSheet(QStringLiteral("color: %1; font-size: 13px; font-weight: 600;").arg(statutCouleur));

    bottomRow->addWidget(montantLbl);
    bottomRow->addStretch();
    bottomRow->addWidget(statutLbl);
    layout->addLayout(bottomRow);

    return card;
}

void BudgetsPage::mettreAJourAlerte(const QList<BudgetItemView> &items)
{
    m_alerteCategoryIds.clear();
    const BudgetItemView *premierDepasse = nullptr;
    int nbDepasses = 0;

    for (const BudgetItemView &it : items) {
        if (it.depense > it.plafond) {
            if (!premierDepasse) {
                premierDepasse = &it;
            }
            ++nbDepasses;
            for (int cid : it.categoryIds) {
                if (!m_alerteCategoryIds.contains(cid)) {
                    m_alerteCategoryIds.append(cid);
                }
            }
        }
    }

    if (!premierDepasse) {
        m_alerteBanner->hide();
        return;
    }

    const qint64 ecart = premierDepasse->depense - premierDepasse->plafond;
    QString texte = tr("⚠ Budget %1 dépassé de %2.")
                        .arg(premierDepasse->nom, Formatage::montant(ecart));
    if (!premierDepasse->derniereDepenseResume.isEmpty()) {
        texte += QStringLiteral(" ") + premierDepasse->derniereDepenseResume;
    }
    if (nbDepasses > 1) {
        texte += tr(" (%n budget(s) dépassé(s) au total).", nullptr, nbDepasses);
    }

    m_alerteTexte->setText(texte);
    m_alerteBanner->show();
}

QString BudgetsPage::formaterLibelleMois(const QDate &date) const
{
    QLocale fr(QLocale::French);
    QString libelle = fr.toString(date, QStringLiteral("MMMM yyyy"));
    if (!libelle.isEmpty()) {
        libelle[0] = libelle.at(0).toUpper();
    }
    return libelle;
}

void BudgetsPage::rafraichir()
{
    m_moisLabel->setText(formaterLibelleMois(m_moisCourant));

    QString erreur;
    const QList<Budget> budgets = m_budgets.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger les budgets :\n%1").arg(erreur));
        return;
    }

    const QList<Category> categories = m_categories.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger les catégories :\n%1").arg(erreur));
        return;
    }

    const QList<Transaction> transactions = m_transactions.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger les transactions :\n%1").arg(erreur));
        return;
    }

    QHash<int, Category> catById;
    for (const Category &c : categories) {
        catById.insert(c.id(), c);
    }

    const QDate debutMois(m_moisCourant.year(), m_moisCourant.month(), 1);
    const QDate finMois(m_moisCourant.year(), m_moisCourant.month(), m_moisCourant.daysInMonth());

    QList<BudgetItemView> vues;
    qint64 totalBudgete = 0;
    qint64 totalDepense = 0;
    int nbDepasses = 0;
    QStringList nomsDepasses;

    for (const Budget &b : budgets) {
        const QDate debutBudget = b.dateDebut();
        const QDate finBudget = b.dateFin();

        // Vérifie si le budget recouvre le mois sélectionné (si des dates sont définies)
        if (debutBudget.isValid() && finBudget.isValid()) {
            const bool chevaucheMois = (debutBudget <= finMois) && (finBudget >= debutMois);
            if (!chevaucheMois) {
                continue;
            }
        }

        BudgetItemView view;
        view.id = b.id();
        view.nom = b.nom();
        view.dateDebut = debutBudget;
        view.dateFin = finBudget;
        view.categoryIds = b.categoryIds();
        view.plafond = b.plafond();
        view.seuilAlerte = b.seuilAlerte();

        for (int cid : b.categoryIds()) {
            if (catById.contains(cid)) {
                view.categories.append(catById.value(cid));
            }
        }

        qint64 sommePeriode = 0;
        QDate dateDerniere;
        QString nomDerniere;

        for (const Transaction &t : transactions) {
            if (t.type() == Transaction::Type::Approvisionnement) {
                continue;
            }
            if (!b.categoryIds().contains(t.categoryId())) {
                continue;
            }

            const QDate d = t.date();
            const bool apresDebut = !debutBudget.isValid() || d >= debutBudget;
            const bool avantFin = !finBudget.isValid() || d <= finBudget;
            const bool dansMoisCourant = (d >= debutMois && d <= finMois);

            if (apresDebut && avantFin && dansMoisCourant) {
                sommePeriode += t.montant();
                if (!dateDerniere.isValid() || d >= dateDerniere) {
                    dateDerniere = d;
                    nomDerniere = t.nom();
                }
            }
        }

        view.depense = sommePeriode;

        if (dateDerniere.isValid()) {
            view.derniereDepenseResume = tr("Dernière dépense : « %1 » le %2.")
                                              .arg(nomDerniere, dateDerniere.toString(QStringLiteral("dd/MM")));
        }

        totalBudgete += view.plafond;
        totalDepense += view.depense;
        if (view.depense > view.plafond) {
            ++nbDepasses;
            nomsDepasses.append(view.nom);
        }

        vues.append(view);
    }

    // Mise à jour des KPI
    m_kpiTotalValeur->setText(Formatage::montant(totalBudgete));
    m_kpiTotalSousTitre->setText(tr("%n budget(s) actif(s)", nullptr, vues.size()));

    m_kpiDepenseValeur->setText(Formatage::montant(totalDepense));
    const int pctGlobal = totalBudgete > 0
        ? qRound((static_cast<double>(totalDepense) / static_cast<double>(totalBudgete)) * 100.0)
        : 0;
    m_kpiDepenseSousTitre->setText(tr("%1 % du total").arg(pctGlobal));

    const qint64 reste = totalBudgete - totalDepense;
    m_kpiResteValeur->setText(Formatage::montant(qMax<qint64>(0, reste)));
    const QDate aujourdhui = QDate::currentDate();
    if (aujourdhui.year() == m_moisCourant.year() && aujourdhui.month() == m_moisCourant.month()) {
        const int joursRestants = aujourdhui.daysInMonth() - aujourdhui.day();
        m_kpiResteSousTitre->setText(tr("%n jour(s) restant(s)", nullptr, joursRestants));
    } else {
        m_kpiResteSousTitre->setText(formaterLibelleMois(m_moisCourant));
    }

    m_kpiDepassesValeur->setText(QString::number(nbDepasses));
    m_kpiDepassesValeur->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: %1;")
                                          .arg(nbDepasses > 0 ? QStringLiteral("#DC2626") : QStringLiteral("#111827")));
    m_kpiDepassesSousTitre->setText(nbDepasses > 0
                                        ? nomsDepasses.join(QStringLiteral(", "))
                                        : tr("Aucun dépassement"));

    mettreAJourAlerte(vues);

    clearBudgetCards();
    for (const BudgetItemView &item : vues) {
        m_listeLayout->insertWidget(m_listeLayout->count() - 1, buildBudgetRowCard(item));
    }
}

void BudgetsPage::onMoisPrecedent()
{
    m_moisCourant = m_moisCourant.addMonths(-1);
    rafraichir();
}

void BudgetsPage::onMoisSuivant()
{
    m_moisCourant = m_moisCourant.addMonths(1);
    rafraichir();
}

void BudgetsPage::onNouveauBudget()
{
    QString erreur;
    const QList<Category> categories = m_categories.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    BudgetDialog dlg(categories, Budget(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Budget nouveau = dlg.budget();
    if (!m_budgets.create(nouveau, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de créer le budget :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void BudgetsPage::onModifierBudget(int budgetId)
{
    QString erreur;
    const Budget existant = m_budgets.findById(budgetId, &erreur);
    if (!erreur.isEmpty() || existant.isNull()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de charger le budget :\n%1").arg(erreur));
        return;
    }

    const QList<Category> categories = m_categories.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    BudgetDialog dlg(categories, existant, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_budgets.update(dlg.budget(), &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de modifier le budget :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void BudgetsPage::onSupprimerBudget(int budgetId)
{
    QString erreur;
    const Budget existant = m_budgets.findById(budgetId, &erreur);
    if (!erreur.isEmpty() || existant.isNull()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    const QString msg = tr("Supprimer le budget « %1 » ?\n\nCette action est irréversible.")
                            .arg(existant.nom());
    if (QMessageBox::question(this, tr("Supprimer le budget"), msg,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    if (!m_budgets.remove(budgetId, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de supprimer le budget :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

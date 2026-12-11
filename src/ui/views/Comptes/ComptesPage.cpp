#include "ComptesPage.h"

#include "../../dialogs/CompteDialog.h"
#include "../../components/Icon.h"
#include "../../components/IconButton.h"
#include "../../components/PageHeader.h"
#include "../../utils/Formatage.h"
#include "../../utils/MessageBoxUtils.h"
#include "../../../core/router/AppRouter.h"
#include "../../../core/services/DataNotifier.h"

#include <QAbstractItemView>
#include <QColor>
#include <QDate>
#include <QFrame>
#include <QGridLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
#include <QStyle>
#include <QVariantMap>
#include <QVBoxLayout>

#include <utility>

ComptesPage::ComptesPage(QWidget *parent)
    : QWidget(parent)
{
    auto *entete = new PageHeader(
        tr("Comptes"),
        tr("Gérez vos comptes et suivez leur évolution."),
        this);
    auto *boutonNouveau = new QPushButton(tr("Nouveau compte"), this);
    boutonNouveau->setProperty("variant", QStringLiteral("primary"));
    Icon::setThemedButtonIcon(boutonNouveau, QStringLiteral("plus"));
    entete->actionsLayout()->addWidget(boutonNouveau);

    // --- Résumé des soldes
    auto *resume = new QFrame(this);
    resume->setProperty("role", QStringLiteral("card"));
    auto *resumeLayout = new QHBoxLayout(resume);
    resumeLayout->setContentsMargins(0, 0, 0, 0);
    resumeLayout->setSpacing(24);

    auto *soldeTotal = new QWidget(resume);
    auto *soldeTotalLayout = new QVBoxLayout(soldeTotal);
    soldeTotalLayout->setContentsMargins(0, 0, 0, 0);
    soldeTotalLayout->setSpacing(4);
    auto *labelSoldeTotal = new QLabel(tr("Solde total"), soldeTotal);
    labelSoldeTotal->setProperty("role", QStringLiteral("muted"));
    m_total = new QLabel(this);
    m_total->setProperty("role", QStringLiteral("summary-value"));
    soldeTotalLayout->addWidget(labelSoldeTotal);
    soldeTotalLayout->addWidget(m_total);
    resumeLayout->addWidget(soldeTotal);

    auto *repartition = new QWidget(resume);
    auto *repartitionLayout = new QVBoxLayout(repartition);
    repartitionLayout->setContentsMargins(0, 0, 0, 0);
    repartitionLayout->setSpacing(8);
    m_barreRepartition = new QWidget(repartition);
    m_barreRepartition->setProperty("role", QStringLiteral("account-distribution"));
    m_barreRepartition->setFixedHeight(12);
    auto *barreLayout = new QHBoxLayout(m_barreRepartition);
    barreLayout->setContentsMargins(0, 0, 0, 0);
    barreLayout->setSpacing(1);
    m_legendeComptes = new QWidget(repartition);
    m_legendeComptes->setLayout(new QGridLayout);
    m_legendeComptes->layout()->setContentsMargins(0, 0, 0, 0);
    m_legendeComptes->layout()->setSpacing(6);
    repartitionLayout->addWidget(m_barreRepartition);
    repartitionLayout->addWidget(m_legendeComptes);
    resumeLayout->addWidget(repartition, 1);

    // --- Liste des comptes
    m_liste = new QListWidget(this);
    m_liste->setProperty("role", QStringLiteral("accounts-list"));
    m_liste->setSelectionMode(QAbstractItemView::SingleSelection);
    m_liste->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_liste->setDragDropMode(QAbstractItemView::NoDragDrop);
    m_liste->setSpacing(8);
    m_liste->setFrameShape(QFrame::NoFrame);

    auto *astuce = new QLabel(tr("Utilisez les flèches pour modifier l'ordre des comptes."), this);
    astuce->setProperty("role", QStringLiteral("muted"));
    auto *colonneGauche = new QVBoxLayout;
    colonneGauche->addWidget(m_liste);
    colonneGauche->addWidget(astuce);

    // --- Détail du compte sélectionné
    auto *detail = new QFrame(this);
    detail->setProperty("role", QStringLiteral("card"));
    m_detailTitre = new QLabel(detail);
    m_detailTitre->setProperty("role", QStringLiteral("section-title"));
    m_detailType = new QLabel(detail);
    m_detailType->setProperty("role", QStringLiteral("muted"));
    m_detailSolde = new QLabel(detail);
    m_detailSolde->setProperty("role", QStringLiteral("account-balance"));

    auto *resumeMensuel = new QWidget(detail);
    auto *resumeMensuelLayout = new QHBoxLayout(resumeMensuel);
    resumeMensuelLayout->setContentsMargins(0, 0, 0, 0);
    resumeMensuelLayout->setSpacing(10);

    auto *carteEntrees = new QFrame(resumeMensuel);
    carteEntrees->setProperty("role", QStringLiteral("account-income"));
    auto *entreesLayout = new QVBoxLayout(carteEntrees);
    entreesLayout->setContentsMargins(10, 8, 10, 8);
    entreesLayout->setSpacing(4);
    auto *labelEntrees = new QLabel(tr("Entrées ce mois"), carteEntrees);
    labelEntrees->setProperty("role", QStringLiteral("muted-small"));
    m_detailEntrees = new QLabel(detail);
    m_detailEntrees->setProperty("role", QStringLiteral("financial-positive"));
    entreesLayout->addWidget(labelEntrees);
    entreesLayout->addWidget(m_detailEntrees);

    auto *carteSorties = new QFrame(resumeMensuel);
    carteSorties->setProperty("role", QStringLiteral("account-expense"));
    auto *sortiesLayout = new QVBoxLayout(carteSorties);
    sortiesLayout->setContentsMargins(10, 8, 10, 8);
    sortiesLayout->setSpacing(4);
    auto *labelSorties = new QLabel(tr("Sorties ce mois"), carteSorties);
    labelSorties->setProperty("role", QStringLiteral("muted-small"));
    m_detailSorties = new QLabel(detail);
    m_detailSorties->setProperty("role", QStringLiteral("financial-negative"));
    sortiesLayout->addWidget(labelSorties);
    sortiesLayout->addWidget(m_detailSorties);
    resumeMensuelLayout->addWidget(carteEntrees, 1);
    resumeMensuelLayout->addWidget(carteSorties, 1);

    auto *operationsTitre = new QLabel(tr("Opérations récentes"), detail);
    operationsTitre->setProperty("role", QStringLiteral("section-title"));
    m_detailOperations = new QListWidget(detail);
    m_detailOperations->setProperty("role", QStringLiteral("account-operations"));
    m_detailOperations->setSelectionMode(QAbstractItemView::NoSelection);
    m_detailOperations->setFrameShape(QFrame::NoFrame);
    m_detailOperations->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_boutonVoirTransactions = new QPushButton(tr("Voir les transactions de ce compte"), detail);
    m_boutonVoirTransactions->setProperty("variant", QStringLiteral("secondary"));

    auto *colonneDroite = new QVBoxLayout(detail);
    colonneDroite->setContentsMargins(0, 0, 0, 0);
    colonneDroite->setSpacing(10);
    colonneDroite->addWidget(m_detailTitre);
    colonneDroite->addWidget(m_detailType);
    colonneDroite->addWidget(m_detailSolde);
    colonneDroite->addWidget(resumeMensuel);
    colonneDroite->addWidget(operationsTitre);
    colonneDroite->addWidget(m_detailOperations, 1);
    colonneDroite->addWidget(m_boutonVoirTransactions);

    auto *colonnes = new QHBoxLayout;
    colonnes->setSpacing(16);
    colonnes->addLayout(colonneGauche, 3);
    colonnes->addWidget(detail, 2);

    auto *page = new QVBoxLayout(this);
    page->setContentsMargins(24, 24, 24, 24);
    page->setSpacing(16);
    page->addWidget(entete);
    page->addWidget(resume);
    page->addLayout(colonnes);

    // --- Connexions
    connect(boutonNouveau, &QPushButton::clicked, this, &ComptesPage::creerCompte);
    connect(m_liste, &QListWidget::itemDoubleClicked, this, &ComptesPage::modifierCompte);
    connect(m_liste, &QListWidget::currentRowChanged, this, [this] {
        if (!m_chargementEnCours) {
            afficherDetail();
            mettreAJourSelection();
        }
    });
    connect(m_boutonVoirTransactions, &QPushButton::clicked, this, [this] {
        const int accountId = idSelectionne();
        if (accountId <= 0) {
            return;
        }
        QVariantMap params;
        params.insert(QStringLiteral("accountId"), accountId);
        AppRouter::instance().navigateTo(QStringLiteral("transactions"), params);
    });
    // Quand n'importe quel ecran modifie les donnees, on se recharge
    connect(&DataNotifier::instance(), &DataNotifier::donneesModifiees,
            this, &ComptesPage::rafraichir);

    rafraichir();
}

void ComptesPage::rafraichir()
{
    m_chargementEnCours = true;

    const int idAvant = m_idAReselectionner > 0 ? m_idAReselectionner : idSelectionne();
    m_idAReselectionner = -1;
    m_liste->clear();

    QString erreur;
    const QList<Compte> comptes = m_comptes.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
    }

    QHash<int, int> transactionsDuMois;
    erreur.clear();
    const QList<Transaction> toutesTransactions = m_transactions.findAll(&erreur);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
    } else {
        const QDate aujourdhui = QDate::currentDate();
        for (const Transaction &transaction : toutesTransactions) {
            if (transaction.date().year() == aujourdhui.year()
                && transaction.date().month() == aujourdhui.month()) {
                transactionsDuMois[transaction.accountId()] += 1;
            }
        }
    }

    qint64 total = 0;
    int ligneASelectionner = comptes.isEmpty() ? -1 : 0;

    auto *barreLayout = qobject_cast<QHBoxLayout *>(m_barreRepartition->layout());
    while (QLayoutItem *item = barreLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    QLayout *legendeLayout = m_legendeComptes->layout();
    while (QLayoutItem *item = legendeLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    double totalPositif = 0.0;
    for (const Compte &compte : comptes) {
        total += compte.solde();
        if (compte.solde() > 0) {
            totalPositif += static_cast<double>(compte.solde());
        }
    }
    m_total->setText(Formatage::montant(total));

    auto *legendeGrille = qobject_cast<QGridLayout *>(legendeLayout);
    int indexCompte = 0;
    for (const Compte &compte : comptes) {
        QColor couleur(compte.couleur());
        if (!couleur.isValid()) {
            couleur = QColor(QStringLiteral("#0F766E"));
        }

        if (compte.solde() > 0 && totalPositif > 0.0) {
            auto *segment = new QFrame(m_barreRepartition);
            segment->setStyleSheet(QStringLiteral("background-color: %1;").arg(couleur.name()));
            segment->setToolTip(QStringLiteral("%1 : %2")
                                    .arg(compte.nom(), Formatage::montant(compte.solde())));
            const int poids = qMax(1, qRound(1000.0 * compte.solde() / totalPositif));
            barreLayout->addWidget(segment, poids);
        }

        auto *elementLegende = new QWidget(m_legendeComptes);
        auto *elementLayout = new QHBoxLayout(elementLegende);
        elementLayout->setContentsMargins(0, 0, 4, 0);
        elementLayout->setSpacing(6);
        auto *point = new QFrame(elementLegende);
        point->setFixedSize(8, 8);
        point->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 4px;")
                                 .arg(couleur.name()));
        auto *nom = new QLabel(compte.nom(), elementLegende);
        nom->setProperty("role", QStringLiteral("muted-small"));
        elementLayout->addWidget(point);
        elementLayout->addWidget(nom);
        if (legendeGrille) {
            legendeGrille->addWidget(elementLegende, indexCompte / 4, indexCompte % 4);
        }
        ++indexCompte;

        auto *item = new QListWidgetItem(m_liste);
        item->setData(Qt::UserRole, compte.id());
        item->setSizeHint(QSize(0, 76));
        if (compte.id() == idAvant) {
            ligneASelectionner = m_liste->count() - 1;
        }

        auto *ligne = new QFrame(m_liste);
        ligne->setProperty("role", QStringLiteral("account-row"));
        ligne->setProperty("selected", false);
        auto *ligneLayout = new QHBoxLayout(ligne);
        ligneLayout->setContentsMargins(12, 8, 12, 8);
        ligneLayout->setSpacing(10);

        auto *tuile = new QFrame(ligne);
        tuile->setFixedSize(40, 40);
        tuile->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 10px;")
                                 .arg(couleur.name()));
        auto *tuileLayout = new QHBoxLayout(tuile);
        tuileLayout->setContentsMargins(0, 0, 0, 0);
        auto *iconeCompte = new Icon(QStringLiteral("credit-card"), QSize(19, 19), tuile);
        iconeCompte->setColor(Qt::white);
        tuileLayout->addWidget(iconeCompte, 0, Qt::AlignCenter);
        ligneLayout->addWidget(tuile);

        auto *informations = new QWidget(ligne);
        informations->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        auto *informationsLayout = new QVBoxLayout(informations);
        informationsLayout->setContentsMargins(0, 0, 0, 0);
        informationsLayout->setSpacing(3);
        auto *nomCompte = new QLabel(compte.nom(), informations);
        nomCompte->setProperty("role", QStringLiteral("account-row-name"));
        auto *sousTitre = new QLabel(
            tr("%1 · %n transaction(s) ce mois", nullptr, transactionsDuMois.value(compte.id()))
                .arg(compte.typeDeCompte()),
            informations);
        sousTitre->setProperty("role", QStringLiteral("muted-small"));
        sousTitre->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        informationsLayout->addWidget(nomCompte);
        informationsLayout->addWidget(sousTitre);
        ligneLayout->addWidget(informations, 1);

        auto *soldeCompte = new QLabel(Formatage::montant(compte.solde()), ligne);
        soldeCompte->setProperty("role", QStringLiteral("account-row-balance"));
        soldeCompte->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        ligneLayout->addWidget(soldeCompte);

        auto *actions = new QWidget(ligne);
        auto *actionsLayout = new QHBoxLayout(actions);
        actionsLayout->setContentsMargins(0, 0, 0, 0);
        actionsLayout->setSpacing(2);
        const int accountId = compte.id();
        const int row = m_liste->count() - 1;
        auto *monter = new IconButton(QStringLiteral("chevron-up"), tr("Monter"), actions,
                                      QSize(16, 16));
        auto *descendre = new IconButton(QStringLiteral("chevron-down"), tr("Descendre"), actions,
                                         QSize(16, 16));
        auto *modifier = new IconButton(QStringLiteral("pencil"), tr("Modifier"), actions,
                                        QSize(16, 16));
        auto *supprimer = new IconButton(QStringLiteral("trash"), tr("Supprimer"), actions,
                                         QSize(16, 16));
        monter->setEnabled(row > 0);
        descendre->setEnabled(row < comptes.size() - 1);
        for (IconButton *bouton : {monter, descendre, modifier, supprimer}) {
            bouton->setFixedSize(30, 30);
            actionsLayout->addWidget(bouton);
        }
        ligneLayout->addWidget(actions);
        m_liste->setItemWidget(item, ligne);

        connect(monter, &QPushButton::clicked, this, [this, accountId] {
            deplacerCompte(accountId, -1);
        });
        connect(descendre, &QPushButton::clicked, this, [this, accountId] {
            deplacerCompte(accountId, +1);
        });
        connect(modifier, &QPushButton::clicked, this, [this, accountId] {
            selectionnerCompte(accountId);
            modifierCompte();
        });
        connect(supprimer, &QPushButton::clicked, this, [this, accountId] {
            selectionnerCompte(accountId);
            supprimerCompte();
        });
    }

    m_liste->setCurrentRow(ligneASelectionner);

    m_chargementEnCours = false;
    afficherDetail();
    mettreAJourSelection();
}

void ComptesPage::creerCompte()
{
    CompteDialog dialogue(Compte(), this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    Compte compte = dialogue.compte();
    QString erreur;
    if (!m_comptes.create(compte, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de créer le compte :\n%1").arg(erreur));
        return;
    }

    m_idAReselectionner = compte.id();       // le nouveau compte sera selectionne
    DataNotifier::instance().notifier();     // tous les ecrans se mettent a jour
}

void ComptesPage::modifierCompte()
{
    const int id = idSelectionne();
    if (id <= 0) {
        return;
    }

    CompteDialog dialogue(m_comptes.findById(id), this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    QString erreur;
    if (!m_comptes.update(dialogue.compte(), &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de modifier le compte :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void ComptesPage::supprimerCompte()
{
    const int id = idSelectionne();
    if (id <= 0) {
        return;
    }

    // Attention : a cause du ON DELETE CASCADE, les transactions du compte partent avec lui
    QString erreurLecture;
    const Compte compte=m_comptes.findById(id,&erreurLecture);
    if (!erreurLecture.isEmpty() || compte.isNull()) {
        QMessageBox::warning(this,tr("Erreur"),erreurLecture.isEmpty()?tr("Compte introuvable."):erreurLecture); return;
    }
    const int nombreTransactions=m_transactions.findByAccountId(id,&erreurLecture).size();
    if (!erreurLecture.isEmpty()) { QMessageBox::warning(this,tr("Erreur"),erreurLecture); return; }

    QString message = tr("Supprimer le compte « %1 » ?").arg(compte.nom());
    if (nombreTransactions > 0) {
        message += QStringLiteral("\n\n")
        + tr("Ses %n transaction(s) seront aussi supprimées.", nullptr, nombreTransactions);
    }
    message += QStringLiteral("\n") + tr("Les récurrences liées à ce compte seront également supprimées.") + QStringLiteral("\n") + tr("Cette action est irréversible.");

    const auto reponse = MessageBoxUtils::question(this, tr("Supprimer le compte"), message,
                                               QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reponse != QMessageBox::Yes) {
        return;
    }

    QString erreur;
    if (!m_comptes.remove(id, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), tr("Impossible de supprimer le compte :\n%1").arg(erreur));
        return;
    }

    DataNotifier::instance().notifier();
}

void ComptesPage::deplacerCompte(int accountId, int decalage)
{
    const QList<int> ids = idsDansLOrdreAffiche();
    const int ligne = ids.indexOf(accountId);
    const int nouvelleLigne = ligne + decalage;
    if (ligne < 0 || nouvelleLigne < 0 || nouvelleLigne >= ids.size()) {
        return;
    }

    QList<int> nouvelOrdre = ids;
    std::swap(nouvelOrdre[ligne], nouvelOrdre[nouvelleLigne]);

    QString erreur;
    if (!m_comptes.updateOrder(nouvelOrdre, &erreur)) {
        QMessageBox::warning(this, tr("Erreur"), erreur);
        return;
    }

    m_idAReselectionner = accountId;
    DataNotifier::instance().notifier();
}

void ComptesPage::afficherDetail()
{
    m_detailOperations->clear();

    const int id = idSelectionne();
    if (id <= 0) {
        m_detailTitre->setText(tr("Aucun compte"));
        m_detailType->clear();
        m_detailSolde->setText(QString());
        m_detailEntrees->setText(Formatage::montant(0));
        m_detailSorties->setText(QString());
        m_boutonVoirTransactions->setEnabled(false);
        auto *item = new QListWidgetItem(tr("Créez un compte pour commencer."), m_detailOperations);
        item->setFlags(Qt::NoItemFlags);
        return;
    }

    const Compte compte = m_comptes.findById(id);
    m_detailTitre->setText(compte.nom());
    m_detailType->setText(compte.typeDeCompte());
    m_detailSolde->setText(Formatage::montant(compte.solde()));
    m_boutonVoirTransactions->setEnabled(true);

    // Entrees et sorties du mois en cours
    const QDate aujourdhui = QDate::currentDate();
    const QList<Transaction> transactions = m_transactions.findByAccountId(id);   // les plus recentes d'abord
    qint64 entrees = 0;
    qint64 sorties = 0;
    for (const Transaction &t : transactions) {
        if (t.date().year() == aujourdhui.year() && t.date().month() == aujourdhui.month()) {
            if (t.type() == Transaction::Type::Approvisionnement) {
                entrees += t.montant();
            } else {
                sorties += t.montant();
            }
        }
    }
    m_detailEntrees->setText(Formatage::montantSigne(entrees));
    m_detailSorties->setText(Formatage::montantSigne(-sorties));

    // Les 5 dernieres operations
    for (int i = 0; i < transactions.size() && i < 5; ++i) {
        const Transaction &t = transactions.at(i);
        auto *item = new QListWidgetItem(m_detailOperations);
        item->setSizeHint(QSize(0, 34));
        auto *operation = new QWidget(m_detailOperations);
        auto *operationLayout = new QHBoxLayout(operation);
        operationLayout->setContentsMargins(4, 2, 4, 2);
        operationLayout->setSpacing(8);
        auto *nomOperation = new QLabel(t.nom(), operation);
        nomOperation->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        nomOperation->setToolTip(t.nom());
        auto *montantOperation = new QLabel(Formatage::montantSigne(t.montantDelta()), operation);
        montantOperation->setProperty(
            "role", t.type() == Transaction::Type::Depense
                        ? QStringLiteral("financial-negative")
                        : QStringLiteral("financial-positive"));
        montantOperation->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        operationLayout->addWidget(nomOperation, 1);
        operationLayout->addWidget(montantOperation);
        m_detailOperations->setItemWidget(item, operation);
    }
    if (transactions.isEmpty()) {
        auto *item = new QListWidgetItem(tr("Aucune opération pour l'instant."), m_detailOperations);
        item->setFlags(Qt::NoItemFlags);
    }
}

void ComptesPage::mettreAJourSelection()
{
    for (int i = 0; i < m_liste->count(); ++i) {
        QWidget *ligne = m_liste->itemWidget(m_liste->item(i));
        if (!ligne) {
            continue;
        }
        ligne->setProperty("selected", i == m_liste->currentRow());
        ligne->style()->unpolish(ligne);
        ligne->style()->polish(ligne);
        ligne->update();
    }
}

void ComptesPage::selectionnerCompte(int accountId)
{
    for (int i = 0; i < m_liste->count(); ++i) {
        if (m_liste->item(i)->data(Qt::UserRole).toInt() == accountId) {
            m_liste->setCurrentRow(i);
            return;
        }
    }
}

int ComptesPage::idSelectionne() const
{
    const QListWidgetItem *item = m_liste->currentItem();
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

QList<int> ComptesPage::idsDansLOrdreAffiche() const
{
    QList<int> ids;
    for (int i = 0; i < m_liste->count(); ++i) {
        ids.append(m_liste->item(i)->data(Qt::UserRole).toInt());
    }
    return ids;
}

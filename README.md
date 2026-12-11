# Ca$hfl00d

Application de gestion financière personnelle en C++11, Qt Widgets et SQLite. Projet académique Qt 2026-2027.

## Environnement de référence

- Qt **5.12.12** (version recommandée), kit Desktop 64 bits.
- Modules Qt Core, GUI, Widgets, SQL avec pilote QSQLITE, Charts, Network et SVG.
- Qt Creator, qmake, compilateur C++ compatible avec C++11, make (Linux) ou outil correspondant au kit Windows.
- Internet nécessaire uniquement pour le suivi boursier et l'installation des dépendances.

Qt Creator peut lui-même utiliser Qt 6 : le kit de compilation du projet doit cependant pointer vers Qt 5.12.12. Ne pas retirer Charts du fichier `.pro`.

## Installation Linux (Ubuntu)

Installer le compilateur et les outils de base :

```bash
sudo apt update
sudo apt install build-essential git python3-venv gdb
python3 -m venv ~/.venvs/aqt
source ~/.venvs/aqt/bin/activate
pip install aqtinstall
aqt install-qt linux desktop 5.12.12 gcc_64 -m qtcharts -O "$HOME/Qt"
```

Si Qt est déjà installé, ne pas réinstaller. Vérifier :

```bash
QMAKE="$HOME/Qt/5.12.12/gcc_64/bin/qmake"
"$QMAKE" --version
test -f "$HOME/Qt/5.12.12/gcc_64/mkspecs/modules/qt_lib_charts.pri"
```

Installer Qt Creator via le gestionnaire de paquets ou l'installateur Qt. Les dépendances système peuvent varier selon la distribution (notamment le plugin de plateforme XCB et les bibliothèques OpenGL). Vérifier les bibliothèques manquantes avec `ldd` si nécessaire.

```bash
git clone https://github.com/NolwenBKR/Cashflow_Project.git
cd Cashflow_Project
mkdir -p build/qt512
cd build/qt512
"$HOME/Qt/5.12.12/gcc_64/bin/qmake" ../../CashflowProject.pro
make -j2
./CashflowProject
```

Utiliser un dossier de compilation distinct pour chaque kit. Dans Qt Creator, ajouter le chemin de qmake dans Préférences > Kits > Versions de Qt, sélectionner le kit Qt 5.12.12, ouvrir `CashflowProject.pro`, exécuter qmake, compiler puis lancer. Si `Unknown module(s) in QT: charts` apparaît, vérifier le kit actif et la présence du module Qt Charts de cette même version. Les avertissements `-Wdeprecated-copy` provenant des en-têtes de Qt avec GCC récent ne sont pas automatiquement des erreurs ; lire la fin du journal de compilation.

## Windows

Installer Qt 5.12.12 avec Qt Charts, un kit Desktop et le compilateur correspondant exactement au kit (MinGW ou MSVC, même architecture). Ouvrir `CashflowProject.pro` dans Qt Creator et sélectionner ce kit. Ne pas mélanger les DLL de Qt de versions ou architectures différentes.

La branche intégrée contient des DLL OpenSSL 1.1 pour Windows. Leur provenance et leur intégrité doivent être vérifiées avant livraison. Ne pas télécharger des DLL au hasard sur des sites tiers. Qt 5.12.12 et OpenSSL 1.1 sont des dépendances anciennes ; le module Bourse doit être testé sur chaque environnement et ne doit pas désactiver la validation TLS pour contourner une incompatibilité. Les fonctionnalités locales peuvent être testées indépendamment de la Bourse. Aucune compatibilité Windows complète n'est attestée par ce document.

## Données locales et tests

Le fichier `cashflood.db` est placé dans `QStandardPaths::AppDataLocation`. Sous Linux, l'emplacement habituel est `~/.local/share/Cashflood/Cashflood/cashflood.db`. Fermer l'application avant toute copie de la base. Les exports ne constituent pas une sauvegarde intégrale : ils transportent les transactions et leurs étiquettes, pas les comptes inutilisés, budgets, récurrences ou préférences.

Les formats acceptés sont CSV (UTF-8, nouvel en-tête `date;nom;description;montant;type;compte;categorie;etiquettes`, la colonne `etiquettes` contenant un tableau JSON, avec prise en charge de l'ancien en-tête à sept colonnes), JSON (objet avec tableau `transactions`) et XML (racine `cashflood`). Les fichiers exportés transportent les étiquettes associées aux transactions; celles manquantes sont créées à l'import. Pour un compte absent, l'import permet de créer un compte de type « Autre » au solde initial de 0 FCFA, ou d'ignorer la ligne concernée. Montants en FCFA entiers, dates ISO `AAAA-MM-JJ`. Les catégories sont associées selon le nom et le type. La protection contre les doublons compare les données normalisées et leur multiplicité, sans identifiant externe stable. Les vrais doublons ne sont pas toujours distinguables d'opérations légitimes identiques ; vérifier les imports. Le CSV aplatit les retours ligne et ne doit pas être ouvert comme contenu de confiance dans un tableur lorsqu'il provient d'une source inconnue.

Consulter [le protocole d'intégration](docs/INTEGRATION.md).

## Configuration du suivi boursier

Sous Linux, le module Bourse utilise `curl` et les certificats du système. Installer au besoin `sudo apt install curl ca-certificates`. La validation HTTPS reste active.

Pour utiliser Twelve Data, récupérer une clé personnelle depuis le tableau de bord du fournisseur, puis lancer l'application dans le même terminal :

```bash
read -rsp "Clé API Twelve Data : " CASHFLOW_TWELVE_DATA_KEY
echo
export CASHFLOW_TWELVE_DATA_KEY
./CashflowProject
```

Ne jamais enregistrer la clé dans Git, dans le code source ou dans un rapport. Sans clé, le service utilise Yahoo Finance, dont l'accès peut être limité (HTTP 429). Les données Twelve Data affichées sont des clôtures journalières, pas une garantie de cotation en temps réel. Les titres suivis et les historiques reçus sont enregistrés dans SQLite. Les périodes sont calculées localement à partir de l’historique annuel, sans requêtes supplémentaires lors du changement de période. Les cours enregistrés restent consultables hors connexion ; la date de dernière réception est indiquée. La configuration Windows et les tests d’exécution restent à valider.

La page Paramètres permet également de saisir ou d'oublier la clé pour la session courante (sans stockage permanent de la clé), de choisir le thème, de sauvegarder la base SQLite avec `VACUUM INTO` si le pilote le prend en charge, et de réinitialiser les données. Une réinitialisation efface aussi le suivi boursier.

## Transactions et récurrences

Les transactions sont filtrables par compte, catégorie, type, période, montants et texte (libellé ou description). Au démarrage, les échéances actives jusqu'à la date du jour sont générées automatiquement avec leur date prévue. Une transaction déjà liée à la même récurrence et à la même date n'est pas recréée. La génération et l'avancement du calendrier sont atomiques. Le jour choisi (dont le 31 et le 29 février) est conservé pour les mois et années suivants. La catégorie détermine le type revenu/dépense. La validation anticipée demande confirmation. Les échéances en pause ou après la date de fin ne sont pas générées. Le garde-fou de 10 000 occurrences interrompt et annule une génération excessive. Une ancienne récurrence conserve comme ancrage sa prochaine date existante lors de la migration.

## Intégrité des données

Une catégorie utilisée par une transaction, une récurrence ou un budget ne peut pas changer de type. Les catégories liées à un budget ne peuvent pas être supprimées avant retrait du lien. Les budgets nécessitent un plafond positif, une période valide et au moins une catégorie de dépenses. Les transactions nécessitent une date, un libellé et un montant strictement positif. La suppression d’un compte supprime également ses transactions et ses récurrences, après confirmation.

## Interface améliorée (intégration PR #22)

Qt SVG est nécessaire aux icônes. Les transactions affichent dix lignes par page et permettent de sélectionner plusieurs comptes, catégories ou étiquettes. Les rapports proposent des périodes supplémentaires et des liens vers les transactions. Les résultats de la recette de la version précédente ne constituent pas une validation de cette nouvelle interface.

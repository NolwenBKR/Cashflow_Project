# Recette du module Edna

Statut initial : **à exécuter**. Ne pas présenter un test comme réussi sans résultat. Utiliser uniquement des données fictives et une base temporaire.

## Tests automatisés C++/Qt

Depuis la racine du dépôt :

```bash
mkdir -p build/edna-tests
cd build/edna-tests
"$HOME/Qt/5.12.12/gcc_64/bin/qmake" ../../tests/edna/edna_tests.pro
make -j2
./edna_tests
./edna_tests --legacy
```

Les deux exécutions doivent se terminer avec `RECETTE EDNA REUSSIE`. Elles créent leurs propres bases temporaires. La deuxième simule le schéma historique de novembre. La migration attribue un nom aux anciens budgets et infère leur période à partir de leur durée ; les dates, plafonds, identifiants et relations sont conservés. Une ancienne catégorie exclusivement utilisée pour des revenus est classée en revenu ; les catégories historiques mixtes nécessitent une vérification manuelle. Le champ historique `avancement` est remplacé par le calcul à partir des opérations. Aucun effacement de base utilisateur n'est nécessaire.

## Tests graphiques manuels

Lancer une instance de test, séparée des vraies données. Depuis le dossier qui contient le binaire Linux :

```bash
export XDG_DATA_HOME="$(mktemp -d)"
export XDG_CONFIG_HOME="$(mktemp -d)"
./CashflowProject
```

Créer le compte `Compte recette` (50 000 FCFA), puis une entrée Salaire de 100 000 et deux dépenses Alimentation de 15 000, toutes à la date du jour. Solde attendu : 120 000 FCFA. Effectuer les tests sur cette instance uniquement.

| ID | Action | Résultat attendu | Résultat réel |
|---|---|---|---|
| E01 | Exporter les 3 transactions en CSV | 3 lignes, accents conservés | À tester |
| E02 | Exporter en JSON | 3 objets, montants exacts | À tester |
| E03 | Exporter en XML | 3 éléments transaction | À tester |
| E04 | Réimporter CSV dans la même base | 0 ajout, 3 doublons | À tester |
| E05 | Réimporter JSON puis XML | 0 ajout à chaque fois | À tester |
| E06 | Supprimer une transaction puis réimporter | 1 ajout et 2 doublons | À tester |
| E07 | Importer un fichier avec compte inexistant | Ligne invalide, aucune insertion pour cette ligne | À tester |
| E08 | Importer catégorie inconnue en mode créer | Catégorie du bon type | À tester |
| E09 | Importer revenu inconnu en mode Autre | Catégorie Autres revenus | À tester |
| E10 | Importer date invalide et montant négatif | Lignes refusées | À tester |
| E11 | Annuler la réinitialisation | Aucune donnée supprimée | À tester |
| E12 | Réinitialiser avec conservation des catégories | Comptes, budgets, récurrences, opérations vidés ; catégories/étiquettes conservées | À tester |
| E13 | Réinitialiser sans conservation | 11 catégories par défaut et aucune étiquette | À tester |
| E14 | Relancer l'application | Données cohérentes, catégories non dupliquées | À tester |
| E15 | Vérifier dashboard, comptes, budgets après import/reset | Données actualisées | À tester |
| E16 | Essayer un chemin export non accessible | Message d'erreur, pas de faux succès | À tester |
| E17 | Tester noms comportant accents, guillemets et point-virgule | Lecture correcte | À tester |

Pour chaque anomalie, noter les étapes, le résultat obtenu, le résultat attendu, le commit et une capture si utile. Le module Bourse conserve encore des données en mémoire : contrôler son comportement après reset avec le membre 4.

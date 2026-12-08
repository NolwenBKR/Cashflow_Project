# Intégration et livraison

Responsable de l'intégration : Edna. Date limite officielle : 11 décembre 2026, 23h59.

## Règles Git

1. Chaque membre sauvegarde son travail local, récupère `origin/main`, puis fusionne cette référence dans sa branche personnelle (ou crée une nouvelle branche à partir de main si ses anciens travaux sont déjà intégrés).
2. Travailler sur une tâche identifiée et éviter de modifier les fichiers d'un autre membre sans coordination. Justine et André se coordonnent pour les étiquettes, Edna et Aurlane pour le reset et la Bourse.
3. Compiler sous Qt 5.12.12. Joindre à chaque PR le résultat des tests effectués et les limites connues.
4. Relire les diffs des PR avant fusion. Les anciennes PR redondantes ne doivent pas être fusionnées aveuglément.
5. Après chaque fusion, vérifier la compilation et les fonctions obligatoires. Préserver les branches et ne pas effectuer de force-push.

## Plan de fin de projet

- 8 décembre : Edna termine les corrections import/reset/migrations, puis exécute la recette. Les autres membres se synchronisent avec main.
- 9 décembre : intégration des derniers modules, tests croisés, résolution des anomalies bloquantes.
- 10 décembre : recette complète, captures, manuel, UML, rapport et test sur une installation propre.
- 11 décembre : validation finale, revue de l'archive et transmission anticipée avant 23h59.

## Liste de livraison

- [ ] Gestion des transactions, comptes, budgets, catégories, filtres et réinitialisation vérifiés.
- [ ] Bonus effectivement livrés et limites documentées (pas de fonctionnalités prétendument terminées).
- [ ] Compilation Qt Creator réussie depuis un clone propre avec Qt 5.12.12.
- [ ] Rapport : membres, liste des fonctionnalités, architecture UML, manuel avec captures.
- [ ] Vérification des dépendances Qt/OpenSSL et de leur provenance.
- [ ] Archive `Groupe_XX.zip` ou `.rar` avec numéro sur deux chiffres, une seule production.
- [ ] Code source complet et fichier `.pro` ; aucun binaire généré, dossier build, `.pro.user`, base personnelle ni secret.
- [ ] Clarifier avec l'enseignant le cas des DLL nécessaires embarquées : ne pas supprimer aveuglément les ressources référencées par le `.qrc`.
- [ ] Décompresser l'archive de livraison dans un dossier distinct et refaire la compilation.
- [ ] Transmettre avant la date limite et conserver le justificatif de remise.

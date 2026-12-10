# Bilan de validation du projet

## Version de référence

PR #21, branche fix/audit-final, commit testé 9208e4c229090374c21c44877533b19fe3417a28.
Environnement communiqué par l'équipe : Ubuntu, Qt 5.12.12 (gcc_64), SQLite.

## Résultats de recette

| Étape | Résultat |
|---|---|
| Clone propre | Réussi |
| Compilation complète | Réussie |
| Démarrage isolé | Réussi |
| Intégration Edna et André | 9 réussites, 0 échec (relance ciblée) |
| Non-régression Justine | 11 réussites, 0 échec |
| Non-régression Aurlane | 10 réussites, 0 échec |

Total cumulé : 30 réussites dont 24 scénarios fonctionnels et 6 initialisations/clôtures. Le premier test global a échoué dans le code de test du reset (signal 11). La version corrigée de la suite d'intégration a été exécutée séparément et réussie. Les résultats sont issus des journaux communiqués par l'équipe, et non d'une exécution CI GitHub.

## Périmètre et limites

Les tests utilisent une base isolée. La vérification visuelle des rapports et thèmes a été confirmée par l'intégratrice. La compatibilité Windows et les appels réels à l'API boursière ne sont pas certifiés par ces suites. Les DLL OpenSSL référencées par le fichier de ressources sont conservées pour ne pas casser la compilation ; leur provenance et leur conformité aux consignes de remise doivent être vérifiées. Aucun dossier de compilation, base de données personnelle ni clé API ne doit être inclus dans l'archive.

Le nettoyage ultérieur ne change pas le code compilé ni les ressources référencées par qmake. Une dernière compilation depuis la version nettoyée reste nécessaire avant livraison.

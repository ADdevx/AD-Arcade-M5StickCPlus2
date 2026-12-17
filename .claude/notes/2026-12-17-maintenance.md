# Maintenance audit, 2026-12-17 (routine "Tri des tickets")

## Dépôt / release
- Code `AD_VERSION` = 1.10.4 = dernière release publiée (v1.10.4, 2026-12-11). 5 .bin + SHA256SUMS attachés. `release/` contient v1.10.3 et v1.10.4 (règle "2 dernières versions") : OK. CHANGELOG et RELEASE_NOTES à jour pour v1.10.4.
- README : noms de fichiers encore en v1.10.1 (absents de `release/`) -> corrigés en v1.10.4. Ajout des contrôles Tetris StickS3 et M5Stack (v1.10.2 / v1.10.3), statut StickS3 ajusté.
- La PR #40 (ouverte depuis le 2026-12-09) fait la même correction mais en v1.10.3 : devenue obsolète, remplacée par la branche `claude/nifty-dirac-de3maa`. À fermer sans fusionner si cette branche est reprise.

## Issues
Aucune nouvelle activité depuis le dernier audit (rien de nouveau de la part d'un utilisateur ; dernier message sur chaque ticket ouvert = mainteneur).
- #21 (Bug, Haute, Cardputer-ADV, réglages perdus après coupure) : relancé le 2026-12-11, pas de réponse de @NiNE99410. Pas de nouvelle relance (déjà faite). v1.10.4 ne règle pas ce cas (M5Launcher garde sa propre table de partitions). Fermeture possible sans retour sous quelques semaines.
- #36, #11 : fermées, tout confirmé par @Senshu-hiro2 sur matériel réel. Rien à faire.
- Aucun doublon repéré.

## Intervention humaine requise
- Fusionner (ou fermer) la PR #40 / la branche de cette routine pour la mise à jour du README.
- Aucune release à publier, aucun ticket Critique/Haute nouveau.

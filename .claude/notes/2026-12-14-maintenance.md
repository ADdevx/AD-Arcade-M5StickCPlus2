# Maintenance audit, 2026-12-14 (routine "Tri des tickets")

## Dépôt / release
- `AD_VERSION` = 1.10.4 = dernière release (v1.10.4, 2026-12-11). Le tag v1.10.4 pointe sur le HEAD de `main` (539e590). Les 5 .bin + SHA256SUMS sont attachés. `release/` contient v1.10.3 et v1.10.4 (règle "2 dernières versions") : OK. Rien à publier.
- README : les noms de fichiers étaient encore en v1.10.1 (absents de `release/`) -> corrigés en v1.10.4 (tableau des appareils + commande esptool). Ajout des contrôles Tetris StickS3 et M5Stack (v1.10.2 / v1.10.3) et mise à jour de la ligne "testé" de la StickS3.
- CHANGELOG, RELEASE_NOTES, templates d'issues : à jour.
- **PR #40** (même correction README, mais en v1.10.3 + note du 2026-12-09) est dépassée par la sortie de v1.10.4 : à fermer sans fusionner (ou fusionner seulement sa note `.claude/notes/2026-12-09-maintenance.md`). Je n'ai pas touché à cette PR.

## Issues
Aucune nouvelle activité depuis le dernier audit (aucun nouveau ticket ; seuls messages récents : #36 fermée, #11 fermée avec un simple lien de @Senshu-hiro2, #21 relance du mainteneur le 2026-12-11).
- #21 (Bug, Haute, Cardputer-ADV, réglages perdus après coupure) : seule issue ouverte. Toujours en attente du retour de @NiNE99410 (v1.9.5+ avec carte SD, compteur de boot, log série). Pas de nouvelle relance (dernière le 2026-12-11). Note : v1.10.4 ne corrige pas ce cas (M5Launcher garde sa propre table de partitions). Pas de doublon.

## Intervention humaine requise
Aucune action urgente. Décision : fermer la PR #40 (obsolète). Si pas de réponse de @NiNE99410 d'ici fin décembre, envisager de fermer #21 en "needs info".

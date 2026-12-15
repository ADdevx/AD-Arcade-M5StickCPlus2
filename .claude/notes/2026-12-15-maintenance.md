# Audit de maintenance, 2026-12-15 (routine "Tri des tickets")

## Dépôt / release
- `AD_VERSION` = 1.10.4 = dernière release publiée (v1.10.4, 2026-12-11, 5 .bin + SHA256SUMS). `release/` contient v1.10.3 et v1.10.4 : OK.
- README : noms de fichiers encore en v1.10.1 (absents de `release/`) -> v1.10.4. Ajout des contrôles Tetris StickS3 / M5Stack (v1.10.2, v1.10.3), mention du test StickS3 mise à jour.
- PR #40 (même correction mais en v1.10.3) est ouverte et obsolète depuis la release v1.10.4 : à fermer ; ce correctif la remplace (branche `claude/nifty-dirac-3ua3dg`).

## Issues
Aucune nouvelle activité (#36 et #11 fermées ; le dernier message de #21 est celui du mainteneur du 2026-12-11).
- #21 (Bug, Haute, Cardputer-ADV, réglages perdus après coupure) : toujours en attente du retour de @NiNE99410 (v1.9.5+ avec carte SD, compteur de boot, log série). Pas de nouvelle relance (déjà faite le 11/12). Note : v1.10.4 (NVS déplacé après l'app) corrige la perte lors des mises à jour, pas forcément ce cas précis.
- Aucun doublon repéré.

## Intervention humaine requise
Aucune (pas de ticket Critique/Haute nouveau, pas de release à publier). Optionnel : fermer la PR #40, ou fusionner la branche de ce correctif README.

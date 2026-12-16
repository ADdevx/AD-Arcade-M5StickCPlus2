# Maintenance audit, 2026-12-16 (routine "Tri des tickets")

## Dépôt / release
- `main` = tag `v1.10.4` (539e590), `AD_VERSION` = 1.10.4, release publiée le 2026-12-11 avec les 5 .bin + SHA256SUMS. `release/` contient v1.10.3 et v1.10.4 : OK. Rien à publier.
- README : les noms de .bin étaient encore en v1.10.1 -> v1.10.4. Contrôles Tetris corrigés (ancien texte "PWR = gauche" faux depuis v1.10.2) avec un tableau par appareil (Stick, StickS3, M5Stack 320x240). Statuts StickS3 / M5Stack mis à jour d'après les tests de @Senshu-hiro2 (#36).
- PR #40 (même correctif, v1.10.3) est obsolète : sa branche est basée sur un ancien main (supprimerait v1.10.4 si fusionnée). À fermer sans fusionner ; le correctif est repris ici.

## Issues
Aucune nouvelle activité : aucun nouveau message de contributeur depuis le 2026-12-09 (le dernier message sur #21 est la relance du mainteneur du 2026-12-11).
- #21 (Bug, Haute, Cardputer-ADV + M5Launcher, réglages perdus) : toujours ouverte, en attente du retour de @NiNE99410 (aucune réponse depuis le 2026-12-02). v1.10.4 ne la résout pas (M5Launcher garde sa propre table de partitions). Pas de relance supplémentaire.
- #36, #11 : fermées / traitées, rien à faire. Pas de doublon repéré.

## Intervention humaine requise
Aucune pour l'instant. Option : si @NiNE99410 ne répond pas, envisager de fermer #21 comme "needs info" ou de tester avec un Cardputer-ADV + M5Launcher.

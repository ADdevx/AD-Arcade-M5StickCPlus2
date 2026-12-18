# Maintenance audit, 2026-12-18 (routine "Tri des tickets")

## Dépôt / release
- Code `AD_VERSION` = 1.10.4 = dernière release publiée (v1.10.4, 2026-12-11, tag sur 539e590 = HEAD de main). 5 .bin + SHA256SUMS attachés. `release/` contient v1.10.3 et v1.10.4 (règle "2 dernières versions") : OK. CHANGELOG et RELEASE_NOTES à jour pour v1.10.4.
- README : noms de fichiers encore en v1.10.1 (absents de `release/`) -> corrigés en v1.10.4. Ajout des contrôles Tetris StickS3 (v1.10.2) et M5Stack 320x240 (v1.10.3), et d'une phrase sur la conservation des réglages depuis v1.10.4.
- La PR #40 (audit du 2026-12-09, README en v1.10.3) est devenue obsolète : remplacée par ce changement. À fermer à la main.

## Issues
Aucune nouvelle activité à traiter : 2 issues ouvertes (#21 + PR #40), dernier message du mainteneur sur #21 (relance du 2026-12-11, sans réponse).
- #21 (Bug, Haute, Cardputer-ADV, réglages perdus après coupure) : en attente de @NiNE99410. v1.10.4 corrige la perte de réglages lors des mises à jour mais pas ce cas (M5Launcher garde sa table de partitions). Pas de doublon.
- #36 et #11 : fermées, dernier message = simple lien de @Senshu-hiro2 vers son rapport de test (#11, 2026-12-11), rien à répondre.

## Intervention humaine requise
- Fermer la PR #40 (remplacée).
- #21 : si pas de retour du rapporteur, envisager de la fermer comme "needs info" ou de tester sur un vrai Cardputer-ADV via M5Launcher.

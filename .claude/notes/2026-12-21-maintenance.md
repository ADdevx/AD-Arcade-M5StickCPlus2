# Maintenance audit, 2026-12-21 (routine "Tri des tickets")

## Dépôt / release
- `AD_VERSION` = 1.10.4 = dernière release publiée (v1.10.4, 2026-12-11). `release/` contient v1.10.3 et v1.10.4 : OK. Aucun commit sur `main` depuis la release.
- README : les noms de fichiers `.bin` étaient encore en v1.10.1 (absents de `release/`) -> v1.10.4. Ajout des contrôles Tetris StickS3 (v1.10.2) et M5Stack 320x240 (v1.10.3). Ce travail reprend et remplace la PR #40 (restée ouverte, devenue obsolète : elle visait v1.10.3).
- Image `docs/images/cover.png` : mention « V1.9 » retirée (demande de #42, qui n'allait pas être tenue à jour).

## Issues
Aucune nouvelle activité depuis le dernier audit (09/12) : seule la clôture de #42 (par son auteur, 19/12).
- #21 (Bug, Haute, Cardputer-ADV, réglages perdus) : ouverte, dernier message = relance du mainteneur (11/12), toujours sans réponse de @NiNE99410. v1.10.4 ne la corrige pas (M5Launcher garde sa propre table de partitions). Pas de nouvelle relance (trop tôt).
- #42 (Amélioration, Basse, doc/image README) : fermée ; correction appliquée (voir ci-dessus).
- Aucun doublon repéré.

## À signaler (non bloquant, pas d'action faite)
- `docs/images/cover.png` affiche toujours « 18 RETRO GAMES » et les anciens noms « POCKET SIEGE » / « EMBER PINBALL » (renommés Tower Defense / Flipper en v1.9/v1.10). Il faudra régénérer l'image un jour (travail graphique, pas une correction mineure).
- PR #40 peut être fermée (remplacée).

## Intervention humaine requise
Aucune urgente (pas de ticket Critique/Haute nouveau, pas de release à publier).

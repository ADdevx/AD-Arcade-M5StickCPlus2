# Maintenance audit, 2026-12-11 (routine "Tri des tickets")

## Dépôt / release
- `main` = de5544e = merge de v1.10.3. `AD_VERSION` = 1.10.3 = dernière release publiée (v1.10.3, 2026-12-08). `release/` contient v1.10.2 et v1.10.3 : OK.
- README sur `main` : les noms de fichiers `.bin` sont encore en **v1.10.1** (fichiers absents de `release/`, la commande esptool ne marche pas telle quelle). Le correctif existe déjà : **PR #40** (ouverte le 2026-12-09, mergeable, sans review). Je n'ai pas dupliqué la correction.
- Branches `claude/nifty-dirac-*` des runs précédents : à supprimer après merge de #40.

## Issues
Aucune nouvelle issue ni nouveau message depuis le dernier audit, sauf :
- #36 : testée et confirmée par @Senshu-hiro2 sur StickS3, Grey, Core2 -> fermée par le mainteneur. RAS.
- #11 : fermée, simple lien de @Senshu-hiro2 vers #36. RAS.
- #21 (Bug, Haute, Cardputer-ADV, réglages perdus) : toujours sans retour du rapporteur depuis 2026-12-02. Relance polie postée dans l'issue (v1.9.5 + v1.10.3, 3 questions de diagnostic). Pas de doublon.

## Intervention humaine requise
- Merger la PR #40 (README pointe vers des binaires v1.10.1 inexistants).
- Pas de release à publier, pas de ticket Critique/Haute nouveau.

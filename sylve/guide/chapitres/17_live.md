# Le live — sets, synchro, enregistrement

**Ce que c'est.** La page **SETS** de Core : garder le rack entier, passer d'un set à l'autre sans arrêter la musique, jouer avec Ableton Live ou une machine MIDI, enregistrer en WAV. Session, puis **User** (User encore = retour ; Note ferme). **Un set = tout le rack** (patterns, sons, MOD, LIVE, inserts, tout Core), **sauf RÉCOLTE** (`RECOLTE keeps its loops`). Conseil : **deux morceaux par set** (un dans les scènes A-B, l'autre dans C-D), et un set par paire de morceaux.

## Les boutons

| Rangée de pads            | Rôle                                                                                              |
| ------------------------- | ------------------------------------------------------------------------------------------------- |
| 4 du haut                 | 32 sets                                                                                           |
| 4e depuis le bas          | QUANT : NOW, BEAT, 1 BAR, 2, 4, 8, 16 BARS (encodeur 1)                                           |
| 3e                        | SYNC : OFF, LEAD, FOLLOW, LINK (encodeur 2)                                                       |
| 2e                        | REC : 1 = enregistrer, 2 = STEMS, 3 / 4 = 24 bits / 32 flottant                                   |
| 1re (du bas)              | Pads 1-5 = **SONG RAMP** (la durée du passage d'un set à l'autre) ; pad 8 = **LAUNCH ON RELEASE** |
| Rangée au-dessus des pads | **HOLD ON SET**                                                                                   |

| Geste                                     | Effet                                                                                  |
| ----------------------------------------- | -------------------------------------------------------------------------------------- |
| Duplicate + pad                           | Gardé (`SET 03 SAVED`) ; un set pris demande un 2e appui dans les 2 s                  |
| Pad                                       | Arrive sur QUANT (clignote ; encore = annulé ; le set qui joue : 2e appui = recharger) |
| Shift + pad / Delete + pad / Select + pad | Tout de suite / effacé (`.trash`) / son nom                                            |
| Record (sur SETS)                         | Enregistrer                                                                            |
| **Delete tenu + Stop tenu 1 s**           | **PANIC** : tout se tait                                                               |

L'écran : `> SET 05 in 1.3`, `REC 02:31`, `LINK 128.0 2p`, `FOLLOW 127.9` ; Session montre le compte à rebours du set qui attend. Dès 70 % de processeur, un voyant `CPU xx% NOM` dit quelle machine coûte le plus. **Rien ne s'arrête** quand un set arrive : horloge, enregistrement, synchro, volume Master continuent ; l'Undo n'est pas vidé.

**Côté Session, pour le live** : scène tenue + User + rangée au-dessus des pads = un nom de rôle (INTRO, GROOVE, BUILD, DROP, BREAK, PEAK, OUTRO, AMBI : SENTIER s'en sert) ; Duplicate + scène = une vraie copie (Duplicate + Shift + scène = un lien). Avec la Launch Control XL : Device + bouton du bas = pistes de FORÊT ; Solo latéral + bouton du bas = une scène du rack (chapitre XL).

## Jouer avec les autres

- **LINK** : tempo et mesure partagés avec Live ; Play attend la mesure de Link ; Core rejoint la mesure en accélérant ou ralentissant (25 % au plus). Windows peut demander l'autorisation réseau.
- **FOLLOW** : Core suit une horloge MIDI. **LEAD** : Core l'envoie. Ports : clic droit de Core > SYNC.

## Enregistrer

Pad rouge (ou Record sur SETS) : un WAV daté dans `%LOCALAPPDATA%\Sylve\PushRack\recordings` ; **STEMS** = un WAV par machine et par retour, même longueur. Un fichier n'est jamais écrasé.

## Nouveau du 09/12 (lot 0812F)

- **PANIC** (Delete tenu + Stop tenu 1 s) : en plus du silence, Core vide ses retours et inserts, chaque machine ses queues (FORÊT, RACINE, SPORE, BRUME, CANOPÉE, ROSÉE, ATELIER, ÉPINE, RÉCOLTE), ORAGE lâche ce que HOLD verrouillait. Play ne ramène plus de queue infinie. Rien de sauvé n'est touché.

## Parcours d'essai

1. **Garder.** Duplicate + SET 01. _Attendu :_ `SET 01 SAVED`.
2. **Deuxième set.** Autre morceau, Duplicate + SET 02.
3. **Rappeler.** SET 01. _Attendu :_ bascule sur la mesure, sans arrêt.
4. **QUANT.** 8 BARS, SET 02 ; retaper = annulé.
5. **Nom.** Select + SET 01.
6. **Enregistrer.** STEMS, puis pad 1.
7. **LINK.** _Attendu :_ `LINK 128.0 1p` ; le tempo du Push change celui de Live.
8. **RÉCOLTE dans les sets.** _Attendu :_ `RECOLTE keeps its loops`.
9. **PANIC.** Delete tenu + Stop tenu 1 s. _Attendu :_ silence immédiat.
10. **SONG RAMP.** Pad 3 de la rangée du bas, SET 01. _Attendu :_ le passage s'étale au lieu de tomber net.
11. **LAUNCH ON RELEASE.** Pad 8 du bas, tenir SET 02, lâcher. _Attendu :_ le set part au lâcher.
12. **Rôle de scène.** Session, scène tenue + User + bouton DROP. _Attendu :_ la scène s'appelle DROP.
13. **Voyant CPU.** Charger le rack (huit couches de BRUME). _Attendu :_ `CPU xx% BRUME`.
14. **Compte à rebours.** QUANT 8 BARS, SET 02, revenir sur Session. _Attendu :_ le compte à rebours s'affiche.
15. **Nouveau PANIC.** Un écho long sur RACINE, ORAGE FREEZE verrouillé, Nebula sur BRUME ; PANIC, puis Play. _Attendu :_ silence, aucune queue au Play.

## Pièges

- Un set se sauve depuis le rack où il sera joué.
- Le set arrive quelques ticks avant la mesure.
- Pas d'Undo du rappel : le set d'avant se rappelle par son pad.

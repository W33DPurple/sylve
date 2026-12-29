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
- **FOLLOW** : Core suit une horloge MIDI. **LEAD** : Core l'envoie. Dans PUSH CORE, ouvrez **TEMPO > CLOCK** pour choisir qui donne le tempo, puis **SETUP > PUSH + CLOCK** pour les ports MIDI.

## Enregistrer

Pad rouge (ou Record sur SETS) : un WAV daté dans `%LOCALAPPDATA%\Sylve\PushRack\recordings` ; **STEMS** = un WAV par machine et par retour, même longueur. Un fichier n'est jamais écrasé.

## L’arrangement et ses courbes

Appuyez sur **A**. **WHAT I PLAY** garde les vingt dernières minutes de jeu, y compris les gestes sur le Push, la Launch Control XL et les pages. Cliquez sur **Put everything into the song**. Pour ne prendre qu’un passage, glissez sur les mesures puis cliquez sur **Put the zone into the song**. Ouvrez **SONG**. **Replay** lance la lecture. Sélectionnez des mesures puis cliquez sur **Loop** pour les répéter.

- Cliquez avec le bouton droit sur une machine puis sur **Add a curve**. Le dernier réglage touché vient en tête. Dans un morceau vide, vous obtenez huit mesures. La flèche près du nom de la machine replie ses courbes.
- En mode **Lines**, cliquez pour poser un point. Glissez pour le déplacer, avec Shift pour quitter la grille. Alt + glisser courbe le trait. Un double clic retire le point. Sous **TO THE NEXT POINT**, choisissez **Straight**, **Slow, fast**, **Fast, slow** ou **Held** pour régler le trajet jusqu’au point suivant. En mode **Steps**, choisissez 1/4, 1/8, 1/16 ou 1/32 puis glissez de gauche à droite pour écrire une valeur par pas.
- Sélectionnez une zone pour appliquer **Rise**, **Fall**, **The value now** ou **Fewer points**. Déplacer un bloc emporte ses courbes. Là où la courbe s’arrête, le motif reprend son propre son.
- Tournez un réglage pour en reprendre la main. **Take back** rend la main aux courbes. Une boucle enregistrée sur le Push attend pendant la courbe. **Copy the Push loop here** copie la boucle dans la courbe.

## Les pistes audio

Dans **SONG**, cliquez sur **+ Audio track** ou déposez un WAV ou un AIFF. Vous pouvez ajouter huit pistes. Le fichier suit le tempo sans changer de hauteur. Corrigez sa vitesse avec un clic droit puis **The file's tempo**. Désactivez **Follow the tempo** pour le lire à sa vitesse d’origine.

- Glissez un bloc pour le déplacer, avec Ctrl pour le copier ou Shift pour suivre la grille. Tirez ses bords pour le raccourcir ou le répéter. Les deux points du haut règlent les fondus. Ctrl + E coupe au trait blanc. Un clic droit ouvre le gain, la boucle et le remplacement du fichier.
- Cliquez sur le point rouge de la piste, choisissez l’entrée puis **● Record**. **● End** termine à la prochaine mesure, **Stop** tout de suite. On peut armer plusieurs pistes. Pour écouter un micro, utilisez un casque et **Hear it while its dot is red**.
- Le numéro **ch** choisit la voie du mixer. Les prises vont dans le dossier des sons de la session ou dans **Audio tracks** avant la première sauvegarde. Un fichier déposé reste à son emplacement. S’il manque, le bloc devient rouge. Remettez le fichier ou choisissez-en un autre.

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

# RÉCOLTE — capturer le rack en boucles

**Ce que c'est.** Un looper à 8 pistes stéréo. Il capture ce que joue le rack, sans câble, en boucles calées sur les mesures, puis les rejoue, les découpe en 8 à 64 tranches, les bégaie, les ralentit, les inverse, les transpose, les scratche ou les passe en grains. **Dans tes genres** : figer un bon passage pour jouer par-dessus, le break découpé, le stutter de transition, la boucle tekno fournie.

**Source** de chaque piste : MAST-REC (au départ : tout le rack sans RÉCOLTE), MASTER (avec RÉCOLTE), slot 1 à 16 (une machine dont les sorties ne sont pas câblées), IN L/R. Une boucle prise sur MASTER ou MAST-REC revient au niveau où tu l'entendais, même si les faders ne sont pas à fond (25/12).

**Au départ** : 8 pistes vides, `EMPTY  New=REC` / `Shift+Rec=RETRO`. **Sans Play, pas de capture.**

## À la souris

Pour remplacer une seule boucle, sélectionnez sa ligne. Ouvrez **SOURCE > SPEED + PITCH** et cliquez sur **LOAD A WAV…**. Le fichier peut durer cinq minutes. **YOUR LOOPS** charge ou garde les huit boucles ensemble.

Dans ATELIER, cliquez sur la destination à côté de **SEND**. Choisissez RÉCOLTE puis la piste. **SEND** y charge un WAV de la note choisie.

- Ouvrez **YOUR LOOPS** ou sélectionnez une ligne dans **LOOPS**, puis **SETUP > SOUND > Load A WAV Into It**. Vous pouvez aussi enregistrer. Choisissez la source et le nombre de mesures. Cliquez sur **REC** pour partir à la mesure suivante, de nouveau pour annuler l’attente. **RETRO** reprend ce qui vient de jouer. **DUB** superpose une prise.
- Double-cliquez sur l’onde pour poser un repère. **GENES** lit entre deux repères. Jouez les tranches avec **SLICES** ou leurs hauteurs avec **KEYS**. Dans **STEPS**, cliquez pour les séquencer. En haut, essayez **STUTTER**, **SCRATCH** et **SWEEP**.
- **AMP > LEVEL** règle le volume de chaque tranche avec Attack, Hold et Decay. Raccourcissez Hold puis Decay pour détacher les coups. **FILTER > FILTER** propose ORIG et 26 modèles. Avec CLEAN 24, baissez Filter. Montez Amount puis réglez Attack, Decay et Sustain pour rouvrir le filtre à chaque tranche. **Follows Its Level** suit le niveau de la boucle.
- Dans **FILTER > DRIVE + FOLD**, choisissez Type et Place pour chaque effet, PRE avant le filtre ou POST après. Montez Drive ou Amount. Dans **FX > INSERTS**, choisissez Family, Effect et Mix pour chacun des deux effets de la boucle.

**Les huit grands boutons**. De gauche à droite au départ, Loop Level, Pan, Filter, Resonance, Transpose, Wear, To Reverb, To Echo.

Sur le Push, sélectionnez la piste. **Device** avance d’une page. **Shift + Device** revient en arrière. Voici les encodeurs de gauche à droite.

- **FILTER 2/3 ENVDRV** · F.Amt, F.Atk, F.Dec, F.Sus, 5 libre, Drive, DrvType, DrvPos.
- **FILTER 3/3 FOLD** · Fold, Symm, FoldEnv, FoldVel, FoldTyp, FoldPos.
- **AMP 2/2 VOLUME** · Attack, Hold, Decay. FREE laisse durer Hold. Seuls Level et Filter se verrouillent par pas. Ces nouvelles pages changent toute la piste.

## Les boutons

**Note** : colonne = piste ; rangée 8 = tranche 1 … rangée 1 = tranche 8 (au-delà de 8 tranches, les 64 pads jouent les tranches de la piste choisie, 8 par rangée depuis le haut à gauche ; la rangée du bas choisit toujours la piste) ; tap = saut à la double croche suivante, puis retour en phase ; pad tenu = la tranche boucle. **Note tenu + pad = KEYS** (la tranche à toutes les hauteurs). Rangée du bas = piste (Shift = mute ; **Mute / Solo tenu + bouton**). Encodeurs : Level, Pan, Filter, Reso, Half, Rev, Keep, Start (Shift + n = le dernier réglage touché pour la piste n). Strip = SWEEP (filtre de toute la sortie). Octave Down / Up = HALF / REV. **Repeat tenu = STUTTER** (scène = vitesse ; Shift en lâchant = il reste). **Shift + Repeat = SCRATCH** (8 gestes ; platine sur Shift + strip). Accent = écoute d'IN L/R.

**Clip** : colonne = piste, rangée 8 = mesure 1 … 1 = mesure 8 ; ◄ ► = mesures suivantes ; tap = choisir, puis lecture / arrêt à la mesure ; Fixed Length tenu + pad = longueur (1-16) ; encodeurs = `Source` de chaque piste.

**Track** : mute, solo, niveau ; encodeurs = niveaux (Shift = filtres).

**Device**

| Onglet / page           | Encodeurs 1 à 8                                                                                                                                    |
| ----------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| SOURCE                  | Source, In gain, Monitor, Keep, GRAINS, Gr Size, Gr Dens, Gr Spray                                                                                 |
| FILTER 1/3 · AMP 1/2          | Filter, Reso, Sweep, THRU, MUTED TAKE, **Model** / Level, Pan, Mute, Master, FADE, QUANT                                                           |
| FX 1/4                  | MstRvb, Stutter, Xfade, `REVERB`, `ECHO`, Duck, DuckRel (sous le kick de FORÊT)                                                                    |
| FX 2/4, 3/4             | Insert de la piste (Add Effect y mène)                                                                                                             |
| FX 4/4                  | `REVERB`, `ECHO`, `GRAINS`, `SHIMMER` de la piste ; CRUSH, RING, COMB, WOW                                                                          |
| MOD (3 pages)           | Rate, Shape, Sync ; CV IN ; CV OUT                                                                                                                 |
| SEQ 1/3                 | SlcQuant, Half, Rev, Start, **Pitch** (follows / keeps / stretch), Slices (eighths, onsets, 16, 32, 64, 16 onset…), Transp, Play (loop / one-shot) |
| SEQ 2/3 CLIP, 3/3 CHAIN | PAGE, LEN, RETRO, DUB, SOURCE, MON, SL GEN, SL AMT ; Next, Bars, GRID (loop / bar), STYLE (OWN ou un genre du rack), Vel>Vol                                |
| MACHINE                 | Master, In gain, SlcQuant, Xfade, MstRvb, RackNrg                                                                                                  |

- `Pitch` : follows = la boucle suit le tempo en hauteur ; keeps = garde sa hauteur ; stretch = garde hauteur et durée.
- **Vel>Vol** (SEQ 3/3, encodeur 5) : ce que la force du pad fait au niveau de la tranche, du one-shot ou de la note KEYS qu'il joue. 35 % sur une RÉCOLTE neuve, 0 dans les sessions d'avant ; à 0, tous les pads jouent pareil.
- **SLICES** (SEQ 1/3, encodeur 6) : après eighths et onsets viennent 16, 32, 64 (parts égales) et 16 onset… (bords posés sur les attaques à ±1 ms).
- **Model** (FILTER 1/3, encodeur 6) : ORIG = le filtre d'avant, puis LADDER, 303, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, HP 24, BANDPASS, BELGRAD, CLEAN 12, CLEAN 24, HP 12, BP 12, NOTCH, COMB+, COMB-, VOWEL, MORPH, SCREAM, SYNTHI (fondu de 15 ms). Avec un modèle, Filter devient sa coupure sur toute la course (fermé à gauche, ouvert à droite, l'écran donne les Hz) ; ses verrous de pas suivent. WASP coûte 15 à 20 % d'un cœur par piste.
- **FADE** (AMP 1/2, encodeur 5) : montée / descente sur 1 temps à 8 mesures (`T3: fade out 2 bars on bar`). **QUANT** (AMP 1/2, encodeur 6) : à la mesure, à la fin de la boucle, sur la phrase.
- **Overdub** : Record sur une piste pleine l'arme pour la mesure suivante (encore pendant l'attente = `DUB T1: let go`). `Keep` jusqu'à 0 %.
- Rappeler un set ne touche pas RÉCOLTE (`RECOLTE keeps its loops`). 32 scènes.
- **La mesure du rack** (21/12) : une capture (New, RETRO, TAKE) compte des mesures de la mesure de Core : 4 mesures de 3/4 durent 12 temps. Chaque prise garde la mesure où elle a été enregistrée, même si le rack change ensuite ; elle est rangée avec le patch. QUANT « à la mesure » tombe sur la barre de la mesure du rack. Un WAV chargé (FILES) reste en 4/4.
- **FILES** (Shift + Browse) : encodeur 1 = fichier, 2 = famille, bouton n du bas = charger dans la piste n ; 66 sons fournis (boucles indus 140, psy 145, tekno 165, tribe 175). Les rendus d'ATELIER (RENDER) sont en tête, le plus récent d'abord, marqués ATELIER, relus à chaque ouverture.
- **Une tranche d'une prise FICHIER vers FORÊT** part au tempo du patch : VARI (la hauteur suit, par défaut) ou STRETCH (hauteur gardée : Shift + Duplicate sans pad tenu, ou le menu).

**Gestes propres**

| Geste                                          | Effet                                                            |
| ---------------------------------------------- | ---------------------------------------------------------------- |
| New / bouton de piste tenu + New               | Capture dès la mesure suivante (`REC T1 4bar MAST-REC next bar`) |
| Shift + Record                                 | RETRO : les mesures déjà jouées deviennent la boucle             |
| Shift + New                                    | GEN des pas de la piste, dans toutes les vues (15/12)            |
| Delete + bouton de piste, deux fois            | Efface la boucle                                                 |
| Delete + New                                   | La boucle revient intacte (tranches, ordre)                      |
| Duplicate + bouton de piste                    | Y copie la piste choisie                                         |
| Pad tenu + Duplicate / Shift + pad + Duplicate | Une tranche / les 8 vers FORÊT                                   |
| Shift + tranche + Duplicate                    | Le break                                                         |
| Fixed Length tenu + scène                      | Longueur de la prochaine capture                                 |
| Delete / Duplicate / Shift + scène             | Vider / copier / tout de suite                                   |

## Nouveau du 09/12 (lot 0812F)

### La vue STEPS : 16 pas par piste

**Shift + Clip = vue STEPS** de la piste choisie ; Clip seul = retour aux clips. GRID `loop` = 16 pas sur la boucle (un pas = 1/16 de la boucle) ; GRID `bar` (20/12) = 16 pas par mesure, 64 au plus ; une prise faite dans une autre mesure en a 12 (3/4, 6/8) ou 24 (12/8) par mesure, en croches quand cela passe 64 (12/8 sur 4 mesures = 48), et ses temps en gris (21/12). Les gabarits de break du GEN sont lus par rôle dans cette mesure. **Rangée 5** : pads 1-4 = les pages de 16 pas (la page suit la lecture ; un tap la fige, un 2e tap la relâche) ; pads 5 / 6 = les tranches 1-8, 9-16… sur la rangée 4 (allumés en ambre quand la piste a plus de 8 tranches) ; pad 8 = GRID (aussi SEQ 3/3, encodeur 3). Un pas tenu + un pad de la rangée 4 prend n'importe laquelle des 64 tranches.

| Pads        | Rôle                                                                                      |
| ----------- | ----------------------------------------------------------------------------------------- |
| Rangées 8-7 | Les 16 pas (tête blanche ; verrous = teinte décalée ; PROB ou COND = pulse ; CUT = rouge) |
| Rangée 6    | Choisir la piste                                                                          |
| Rangée 4    | Les 8 tranches                                                                            |
| Rangée 3    | REV, HALF, STUT, CUT, LOOP (la boucle telle quelle), 1:2, 2:2, 50 %                       |
| Rangée 2    | VOL 1/8 … 8/8                                                                             |
| Rangée 1    | FILTER (4 passe-bas à gauche, 4 passe-haut à droite)                                      |

- Rangées 4-1 donnent au **pas tenu** ; sans pas tenu, elles règlent le **stylo** (ce qu'un tap sur un pas vide écrit ; stylo vide = la tranche où est le pas). Un drapeau allumé, appuyé encore, s'éteint.
- Tap bref sur un pas plein = vidé ; Delete + pas = vidé ; Duplicate + pas + pas = copié.
- **Pas tenu + encodeurs** : SLICE, VOL, FILTER, PROB, COND, —, —, SLIDE (off / LOCK) ; Delete + VOL / FILTER = verrou enlevé ; dans un onglet, pas tenu + LEVEL ou FILTER = son verrou. Sans pas tenu : LEVEL, PAN, FILTER, RESO, HALF, REV, STUTTER, SL AMT.
- **Shift + New = GEN des pas** (le tirage de SL GEN à SL AMT, quelques STUT / HALF / CUT, des verrous VOL / FILTER ; sur des pas vides et une boucle de deux mesures ou plus, le premier GEN met GRID sur `bar` : il découpe à la double croche ; la dernière mesure répond aux autres ; aucun des quatre derniers tirages ne revient ; avec STYLE sur un genre, SEQ 3/3 encodeur 4, il tire des découpes de break du genre : jungle hachée, house répétée, hip-hop paresseux, swing long-court…, quatre gabarits par famille ; le GEN du rack y met son genre ; STYLE revient avec Undo) ; **New = MUTATE** (un à trois pas) ; **Delete + New = pas enlevés**. À la mesure si la piste joue. Dans cette vue, New n'est plus la capture (Shift + Record = RETRO reste).
- **VARY : Shift + encodeur 8** (vue STEPS) = les pas changent tout seuls. Un tour sur quatre est celui que tu as écrit ; les trois autres s'en éloignent de plus en plus (tranche du même endroit d'un autre temps, répétition, envers, demi-vitesse, trou), puis retour. 0 % = comme écrit. Marche aussi sur une boucle sans pas. Par piste, gardé dans le projet et l'Undo ; Delete + New le remet à 0.
- Un pas peut partir de l'intérieur de sa tranche (le GEN le fait) : l'écran écrit `s3+1`, la tranche 3 et un pas plus loin. Tourner SLICE ou taper une tranche le ramène au début.
- Deux pas de suite pareils jouent la tranche d'un trait. Une voie vide = le son d'avant, rien de calculé. Gardés dans le patch et l'Undo, **dans les scènes et la banque User** (lot 0812G ; une scène d'avant laisse les pas tels quels), et dans la vue **STEPS**. Cliquez sur un pas pour écrire la tranche ou vider le pas.

**Aussi** : Duplicate + scène + autre scène copie vraiment la scène ; PANIC vide les inserts des pistes ; un GEN du rack dans une scène qui ne joue pas écrit les pas de ses pistes à boucle sans la lancer (lot 0812G).

## Parcours d'essai

Prérequis : un rack qui joue, Play.

1. **État vide.** _Attendu :_ `EMPTY  New=REC`.
2. **Capturer.** New. _Attendu :_ `REC T1 4bar MAST-REC next bar`, puis `T1: 4bar captured, plays`.
3. **Vérifier.** Couper la machine source. _Attendu :_ la boucle continue.
4. **RETRO.** Piste 2, Shift + Record.
5. **Tranches.** Taper, tenir.
6. **STUTTER.** Repeat tenu ; + scène 7.
7. **HALF et REV.**
8. **Filtre.** Encodeur 3 ; strip.
9. **Une seule machine.** Clip, piste 3 `3 CANOPEE`, New.
10. **Overdub.** Record, `Keep` 80 %.
11. **Longueur.** Fixed Length + rangée 7.
12. **Lecture / arrêt.**
13. **Hauteur.** `Transp` +12 ; `Pitch` keeps et tempo.
14. **Onsets.**
15. **Réordonner.** `SL GEN`.
16. **Grains.**
17. **KEYS.** Note tenu + pad.
18. **One-shot.**
19. **Insert.** Add Effect.
20. **Vers FORÊT.** Pad + Duplicate, puis Duplicate + Browse sur FORÊT.
21. **Fichier.** Shift + Browse, bouton 4.
22. **Scènes.**
23. **Grain invité** (vieux patch).
24. **FADE.** 2 bars. _Attendu :_ `T1: fade out 2 bars on bar`.
25. **Overdub armé.** _Attendu :_ `DUB T1: let go`.
26. **QUANT fin de boucle.**
27. **Boucle fournie.** tekno 165.
28. **Sans clic.**
29. **Boucles gardées.** _Attendu :_ `RECOLTE keeps its loops`.
30. **SCRATCH.** Shift + Repeat, puis Shift + strip. _Attendu :_ des gestes de scratch, puis la platine sous le doigt.
31. **STUTTER qui reste.** Repeat tenu, Shift, lâcher Repeat. _Attendu :_ le bégaiement continue ; Repeat l'arrête.
32. **Break.** Shift + tranche + Duplicate. _Attendu :_ un break des tranches.
33. **Stretch.** `Pitch` stretch, changer le tempo de 10 bpm. _Attendu :_ même hauteur.
34. **Retour intact.** SL GEN, puis Delete + New. _Attendu :_ la boucle d'origine.
35. **Mute tenu.** Mute tenu + bouton de piste 2. _Attendu :_ la piste 2 se tait.
36. **Vue STEPS.** Piste 1 pleine, Shift + Clip. _Attendu :_ 16 pas en rangées 8-7, la tête blanche qui court ; Clip = retour.
37. **Stylo.** Sans pas tenu : rangée 4 pad 3, rangée 3 REV ; tap sur un pas vide. _Attendu :_ ce pas joue la tranche 3 à l'envers.
38. **Verrous.** Pas tenu + rangée 2 pad 4 (VOL 4/8), rangée 1 pad 1. _Attendu :_ ce pas plus bas et étouffé.
39. **GEN des pas.** Shift + New, puis New ×3. _Attendu :_ sur la mesure, la boucle réordonnée avec quelques STUT et CUT ; trop de CUT ?
40. **Retour.** Delete + New. _Attendu :_ la boucle telle quelle.
41. **Coutures.** Une nappe en boucle, des pas à tranches différentes. _Attendu :_ ni clic ni trou aux coutures : des pas qui se suivent dans la boucle la jouent d'un trait, les autres se croisent en 8 ms, ou net sur une attaque.

## Pièges

- Sans Play, New refuse (sauf one-shot et KEYS).
- Source MASTER : la capture contient RÉCOLTE et l'overdub est refusé ; préférer MAST-REC.
- Une machine aux sorties câblées ne se capture pas par son slot (`NO SIGNAL`).
- Changer la Source vide la mémoire du RETRO.
- Une scène garde « qui joue, qui est muet », pas l'audio.
- La strip est le SWEEP, pas ENERGY.
- La piste est muette pendant qu'elle capture.
- New = capture (geste de looper), pas GEN. Pas de BOUNCE.

## Resampling en boucle (comme l'Octatrack)

- **Prendre une machine d'un geste : Record tenu + un bouton du bas.** Le bouton n = la machine du bouton n de la rangée du haut (Shift : 9-16). Elle est enregistrée dès la mesure suivante, sur LEN mesures, sans câble, dans la piste choisie si elle est vide (sinon la première vide). Écran : `TAKE CANOPEE>T3 4bar`. La même chose dans GRAINE : la machine va dans l'emplacement de RES.DST, sur RES.LEN.
- **Rejouer et réenregistrer.** Source `T1 OUT` à `T8 OUT` (à la fin de la liste des sources) : ce que joue une piste de RÉCOLTE, avec ses grains, son filtre et son insert, sans son niveau ni son mute. Une piste en prend une autre, même muette ; ou elle se prend elle-même (Source = elle-même, New) : elle continue de jouer pendant la prise, la nouvelle prise la remplace à la mesure, Undo rend l'ancienne. Recommencer autant de fois que voulu.
- **THRU** (FILTER 1/3, encodeur 4) : la piste joue sa source en direct au lieu de sa boucle, à travers ses grains (GRAINS = nuage sur le son en direct), ses déformations, son filtre et son insert. Avec la source `T1 OUT`, la piste traite la piste 1 (machine voisine). Une piste THRU se capture par une autre (source `T n OUT`).

### Essayer

42. **Take.** Une nappe de CANOPÉE qui joue, Play. Dans RÉCOLTE : Record tenu, bouton du bas sous CANOPÉE. _Attendu :_ `TAKE CANOPEE>T1 4bar`, la boucle part à la mesure suivante, calée.
43. **Resample.** T1 avec un filtre et GRAINS ; T2 : Source `T1 OUT`, New ; muter T1. _Attendu :_ T2 joue le son filtré et granulé de T1, T1 muette.
44. **Sur elle-même.** T2 : Source `T2 OUT`, un filtre, New. _Attendu :_ T2 ne se tait pas pendant la prise ; à la mesure, le filtre est dans la boucle ; Undo = avant.
45. **THRU.** T3 : Source la machine, FILTER encodeur 4 = on, GRAINS on. _Attendu :_ la machine en grains en direct ; aucun clic à l'allumage.

### Pièges du resampling

- Le mute musical de Core coupe les notes d'une machine : une machine muette par Core ne se prend pas, sauf avec MUTED TAKE (ci-dessous).
- DUB d'une piste sur sa propre sortie : refusé. MASTER en THRU : silence (RÉCOLTE est dans le master).

### Suite du resampling (nuit du 15/12)

Toutes ces options sont éteintes par défaut : un patch d'avant sonne pareil.

- **Bus A-D comme source.** Sources `BUS A` à `BUS D` (après `T8 OUT`) : le retour du bus de Core avant son fader (la réverbe ou l'écho seuls). Un retour baissé se prend quand même.
- **MUTED TAKE** (FILTER 1/3, encodeur 5) : une machine que RÉCOLTE prend (la source de l'anneau, celle d'une piste THRU) continue de jouer quand Core la mute. Son canal se coupe net (5 ms) au lieu du mute musical. Éteint : le mute d'avant.
- **MORPH** (MACHINE, encodeur 7) : le crossfader du rack (Session, Shift + strip) fait aussi glisser les réglages continus (niveau, pan, filtre, envois…) des réglages du moment vers ceux de la scène B. Une scène garde ses réglages quand on la stocke ; une scène d'avant n'en a pas (rien ne glisse). Prendre B : ses réglages restent ; revenir : ceux d'avant.
- **TAKE d'un pas** (vue STEPS, pas tenu, encodeur 6) : le pas joue la boucle d'une autre piste à ce pas (ou à sa SLICE), à la vitesse de cette piste (le sample lock de l'Octatrack). `own` = sa propre boucle.
- **AUDIO UNDO** (MACHINE, encodeur 8) : de 1 (comme avant) à 4 prises remplacées qu'Undo rend, une à une. Chaque prise de plus réserve 12 Mo (64 s à 48 kHz) dès que l'option est montée.
- **GRAINE** : RES.SRC propose aussi `REC T1` à `REC T8` (les pistes de RÉCOLTE, même muettes) et `BUS A` à `BUS D` ; RES.MUTE (page RESAMPLE, encodeur 5) = la machine prise continue de jouer quand Core la mute.

### Essayer (suite)

46. **Bus.** Une machine avec SEND A ; T4 : Source `BUS A`, New. _Attendu :_ T4 joue la réverbe seule.
47. **Muted take.** MUTED TAKE on ; T1 : Source le slot d'une machine, muter cette machine dans Core, New. _Attendu :_ la machine ne s'entend plus, mais T1 la capture.
48. **Morph.** Stocker une scène B avec un filtre fermé ; MORPH on ; Session, Shift + strip vers B. _Attendu :_ le filtre se ferme en suivant le doigt ; relâcher sans prendre B : le filtre revient.
49. **Pas.** T1 et T2 avec des boucles différentes ; vue STEPS de T1, tenir le pas 5, encodeur 6 = T2. _Attendu :_ au pas 5, on entend T2.
50. **Undo profond.** AUDIO UNDO = 4 ; cinq prises de suite sur T1 ; Undo quatre fois. _Attendu :_ les quatre prises reviennent dans l'ordre ; Redo les rend.
51. **64 tranches.** SEQ 1/3 SLICES 32 ; Note. _Attendu :_ les pads jouent 32 tranches, 8 par rangée.
52. **GRID bar.** Boucle de 4 mesures, vue STEPS, rangée 5 pad 8. _Attendu :_ `T1 GRID bar: 64 steps` ; pads 1-4 de la rangée 5 = les 4 pages.
53. **Break du genre.** SEQ 3/3 encodeur 4 sur DNB, Shift + New. _Attendu :_ une découpe jungle hachée.
54. **Model.** FILTER encodeur 6 sur 303, puis Filter. _Attendu :_ l'écran donne les Hz ; la boucle passe dans le 303.

### Pièges de la suite

- MUTED TAKE posé après le mute : la machine reprend ses notes, son canal se ferme en 5 ms. MUTED TAKE éteint pendant que la machine est muette : ses notes s'arrêtent de nouveau, comme le mute d'avant.
- Les instantanés USER gardent aussi les réglages des scènes (MORPH) et les TAKE des pas (version A ; les entrées d'avant se relisent sans eux).
- MORPH glisse aussi SIZE, DENS, SPRAY de GRAINS et les déformations (CRUSH, RING, COMB, WOW), pas GRAINS on / off.
- Deux RÉCOLTE dans le rack : celle du slot le plus bas fournit `REC T n` à GRAINE.

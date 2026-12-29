# BRUME — le drone et les nappes

**Ce que c'est.** Huit couches, une par colonne de pads, chacune tient un moteur. Un pad tapé ajoute une note qui reste jusqu'à ce qu'on la retape. La strip est le **souffle**. Les scènes sont des **atmosphères** (32, A1-D8) qui se fondent l'une dans l'autre ; le **Voyage** les enchaîne seul. Pas de séquenceur de notes. **Dans tes genres** : le lit du psychill et de l'ambient, la nappe sombre du darkpsy, le grondement des styles durs.

**37 moteurs** (Engine, par familles) : Mangrove (3 notes), Easel (2), Solina, PS-3100, SMR (6), Plonk (3), **Resona**, Baschet, Scanned, ANS, DroneCmd, 3Sisters, FM (4), PPG, **Xpander** (6) ; Nature, **Storm**, Additive, Drones, **Tanpura** (1), **Chaos** (4) ; Subharm, Feedback, Metal, Shepard, Rumble, Hum, Lyra, **Fourses** (quatre pentes qui rebondissent ; `Lock` = juste), **Weird** (deux carrés qui se retiennent), Spectral, **Synthi** (2), **Binaural** ; Taurus (1) ; Grains, Tape, Mimeo (`needs a SOURCE`, une colonne chacun). Les autres jouent 8 notes.

- **Nature** (et **Storm**), `Scene` : wind, rain, sea, fire, storm, stream, birds, night, et depuis le 26/12 **swamp** (deux à six grenouilles sur tes notes ; chacune se cale dans le silence des autres), **roof** (la pluie sur une tôle accordée sur la note la plus grave) et **cicada** (une à quatre cigales qui finissent par chanter ensemble). `Density` = combien, `Size` = la taille des bêtes ou de la tôle, `Tone` = leur hauteur.
- **Tanpura** : tenir la tonique ; quatre cordes se pincent seules sur le tempo (Rate, Jawari, String 1 PA / MA / NI, Damp, Symp, Bright, Spread, Drift).
- **Chaos** : Attract (ROSSLER, CHUA, LOGISTIC), Chaos, Lock (1 = note juste).
- **Xpander** : six voix qui respirent chacune ; dernière page de SOURCE = sa **matrice** (encodeur 1 View MATRIX / LFO / ENV / RAMP, 2 la case ; MATRIX : Source, Dest, Amount, `Used n/20`).
- **Resona** : chaque note tenue est un résonateur (Model MODAL, SYMPA, STRING, FM, BOWED), frappé sur le tempo (Strike), soufflé (Breath ; sur BOWED, verre ou cloche frottés, Breath est l'archet), ou excité par la SOURCE de la couche ; Struct, Damping, Wide.
- **Additive** : Scan ne laisse passer qu'une bande d'harmoniques (Center, Span), Travel la promène seule, FM tord le tout.
- **Tape** : elle joue aussi fort que les autres moteurs dès son premier passage, et garde ce niveau quand la boucle se remplit.
- **Mimeo** (Hold = PADS) : un pad tient la boucle une fois que la mémoire en a entendu une entière ; tapé plus tôt, il la prend dès qu'elle est là.
- **Binaural** : au casque (le battement est entre les oreilles) ; sur enceintes, Width 0 ou Pulse.
- **Synthi** : 8 patchs (DRONE, XMOD, RING, BLEEP, WIND, CHAOS, TRAPEZ, RUN), 4 broches libres ; TIMBRE / POSITION = le manche ; **une seule colonne**, tiré par GEN dans 12 styles sur 20.
- **Lyra** : les 8 rangées = les 8 capteurs ; Hold = drone sans rien tenir, Tail = relâché jusqu'à 20 s.

**8 atmosphères d'usine** : Aube, Sousbois, Mycelium, Lagon, Nebula, Cathedra, Breakdwn, Ombre. **Au départ** : vide, `EMPTY  Brws=ATMOS` / `Shift+New=GEN` ; un pad tapé sonne déjà. Colonnes : Mangrove, Solina, PS-3100, SMR, Grains, Plonk, 3Sisters, Tape.

## À la souris

Choisissez une couche et son moteur, puis cliquez sur **ITS SOUND**. La liste propose les sons de départ de ce moteur. **ATMOSPHERES** change l’ensemble des couches.

Dans ATELIER, cliquez sur la destination à côté de **SEND**. Choisissez BRUME puis la couche GRAINS. **SEND** y charge un WAV de la note choisie. Si aucune couche ne lit de grains, choisissez celle à convertir en GRAINS.

- Ouvrez **ATMOSPHERES**. Dans **LAYERS**, choisissez un moteur dans la liste d’une couche. Tirez son onde vers le haut pour monter le volume, de côté pour régler le panoramique. M coupe la couche, S l’isole.
- Cliquez sur un cercle pour tenir une note. La molette ou le clic droit change sa hauteur. Cliquez à nouveau pour la couper. **SILENT** ajoute une première note. Le clavier sous les couches joue celle qui est ouverte.
- Tirez le dessin vers le haut pour augmenter l’énergie. Au-dessus des couches, vous trouvez HOLD, TRAVEL, FREEZE, ABSORB et TAPE. Dans **MOVES**, tirez une couche vers le haut pour amplifier le mouvement, de côté pour changer sa vitesse. Dans **VOYAGE**, cliquez sur une étape et tirez sa durée de côté.
- **SOURCE** règle le moteur. Dans **SETUP > SOUND**, **Load A WAV (10 s)** fournit jusqu’à dix secondes de son aux grains.
- Dans **AMP > SWELL**, allongez Swell pour faire entrer la couche lentement. Decay mène au niveau Sustain. Release prolonge la fin. Dans **FILTER > FILTER**, choisissez TONE ou un des 26 modèles. Essayez CLEAN 24 et baissez Tone. Montez Amount pour ouvrir le filtre au départ de chaque note. Attack, Decay, Sustain et Release règlent cette ouverture. **Follows Its Level** suit le niveau.
- Dans **FILTER > DRIVE + FOLD**, montez Drive ou Amount. Pour chacun, choisissez Type et Place, PRE avant le filtre ou POST après. **FX > INSERTS** traite la couche, **WHOLE MACHINE** le mélange. Chaque paire d’inserts a ses réglages Family, Effect, Place et Mix.

**Les huit grands boutons**. De gauche à droite au départ, Layer Level, Timbre, Tone, Swell, Release, Space, Move, Pan.

Sur le Push, sélectionnez la couche. **Device** avance d’une page. **Shift + Device** revient en arrière. Voici les encodeurs de gauche à droite.

- **FILTER 3/4 ENVDRV** · F.Amt, F.Atk, F.Dec, F.Sus, F.Rel, Drive, DrvType, DrvPos.
- **FILTER 4/4 FOLD** · Fold, Symm, FoldEnv, FoldVel, FoldTyp, FoldPos.
- **AMP VOLUME** · Decay, Sustain. VOLUME termine AMP en 2/2, 3/3 ou 4/4 selon le moteur. Swell et Release restent sur AMP 1, encodeurs 2 et 3. Avec PS-3100 et Plonk, ENVDRV et FOLD passent en 4/5 et 5/5. Les verrous sont ceux du voyage.

## Les boutons

**Note, le champ** : colonne = couche ; rangée = note ajoutée (tonique, quinte, octave, dixième, douzième, quatorzième, 2 octaves, neuvième). Tap = la note entre et reste ; tap bref sur une note qui sonne = elle s'éteint ; l'écran dit `L2 Solina: C5  min 10th`. Pression = la note gonfle. Un pad frappé plus fort rend sa couche plus forte et plus claire, un pad doux plus sombre (une BRUME de la 1.6). Rangée du bas = choisir la couche (Shift = muet, **Mute tenu + bouton** = muet aussi, Solo tenu + bouton = solo, Delete + bouton = ses notes s'en vont). Encodeurs : Level, Timbre, Tone, Swell, Release, **Space**, Move, Pan de la couche (toucher un encodeur = les pads montrent ce réglage pour les 8 ; Shift + encodeur n = couche n). Strip = souffle (50 % neutre). **Repeat = FREEZE** (tap = bascule, tenu = le temps de l'appui) ; **Delete + Repeat = TAILS**. **Accent = ABSORB** (tenu + enc. 1 / 2 = source / niveau). Record = la colonne Tape enregistre. Pédale 1 = tenir toutes les notes.

**Note une 2e fois : KEYS.** Clavier dans la gamme pour la couche choisie (en bas à gauche = tonique ; à droite = degré suivant ; une rangée = trois degrés). 8 notes par couche, communes au champ (`L2: 8 notes, take one away`). **Shift + Note = IN KEY / CHROMATIC** (`KEYS CHROMATIC: lit = in key`) ; la vue est gardée dans le patch.

**Note une 3e fois : GATE**, le pouls de FRICHE (20/12) : rangée = couche, pad = pas ; encodeur 8 FILL et ses gabarits ; Shift + pas = le niveau du pas ; les portes suivent le swing de Core. **Dans la mesure du rack** (21/12) : les portes tournent sur la barre (une porte en 1/16 fait 12 pas en 3/4 et 6/8, 14 en 7/8 ; en 12/8, une demi-mesure de 12) ; FILL, ses gabarits, l'Euclide, le roulement psy, GEN et MUTATE sont lus par rôle (en 6/8, la basse roule sur les croches de triolet après le kick) ; les accents tombent sur les temps de la mesure. Note encore = retour au champ. Aussi en Device, + 4/4 PULSE. Un patch d'avant : pas de pouls.

**Clip, le temps** : rangée 8 = 8 pas du Voyage (tap = choisir ; tenu + encodeur = verrou ; **Delete + pas = ses verrous effacés**) ; rangée 7 = l'atmosphère du pas ; rangée 6 = 8 modulateurs ; rangée 5 = cibles (LEVEL, TIMBRE, TONE, PAN, SEND, PITCH, POSITN, toutes) ; rangées 4-1 = le bas du champ. Encodeurs = longueurs des pas (1-64 mesures) ou réglages du modulateur. **Shift + Clip = Voyage on / off.**

**Track** : colonne = couche ; encodeurs = niveaux (Shift = envois).

**Device**

| Onglet / page           | Encodeurs 1 à 8                                                                                                                  |
| ----------------------- | -------------------------------------------------------------------------------------------------------------------------------- |
| SOURCE 1                | Engine, Octave, Partials, Spread, Source, Src Lvl, Position, Timbre (`--` = pas entendu)                                         |
| SOURCE 2+               | Les réglages du moteur (Synthi : SOURCE 5/5 MATRIX ; Xpander : sa matrice)                                                       |
| FILTER / AMP          | Tone, Timbre, filtre du moteur ; page du modèle avec Model, Tone, Reso, XFM / Level, Swell, Release, Pan, Mute, Vel to, Press to, RackNrg |
| AMP MOD ENV         | Les enveloppes du moteur quand il en a (Mangrove, Solina, PS-3100, Plonk, Taurus, FM, Subharm, Metal, Rumble, Xpander, Synthi) : les mêmes réglages que sur SOURCE |
| FX 1/7                  | `Space`, `REVERB`, `ECHO`, Duck, `Own Rvb`, `EchoRet`, LInsMIX, InsMIX                                                          |
| FX 2/7, 3/7             | Insert général                                                                                                                   |
| FX 4/7, 5/7             | Insert de la couche (Add Effect y mène)                                                                                          |
| FX 6/7                  | `REVERB`, `ECHO`, `GRAINS`, `SHIMMER` de la couche                                                                                |
| FX 7/7 REVERB/ECHO/DUCK | `REVERB`, `ECHO`, DuckSrc, `Depth`, Attack, Hold, `Release`, Curve                                                               |
| MOD (3 pages)           | Rate, Depth, Shape, Layer, Targets (`LvTn`), Offset, Move, Sync ; CV IN ; CV OUT                                                 |
| SEQ 1/4 LENGTH, 3/4     | Longueurs et atmosphères des pas du Voyage                                                                                       |
| SEQ 2/4 GEN             | Style, Density, Engines, GenVoy, Gen Lvl (−25 LUFS), GenBars, Target, Mutate ; rangée 8 = KEEP                                   |
| SEQ 4/4 CLIP            | PAGE, LEN, VOYAGE, FREEZE, OCT, Next, Bars, **CHORDS** (suivre CANOPÉE)                                                          |
| MACHINE                 | Master, MORPH, Breath, Voyage, Glide, Tuning (scale / partials), Notes in, AutoStor                                              |
| +SPACE 1/4 … 4/4       | Decay, Program, Shimmer, Own Rvb, EchoTim, EchoFbk, EchoRet, Low Cut ; DETAIL ; ABSORB / FREEZE ; PULSE                       |

`Source` (SOURCE enc. 5) = ce qu'écoutent Grains, Tape, Mimeo, SMR, 3Sisters, Spectral : `own`, `L1`-`L8`, `absorb`.

**GrnSync** (couche Grains, dernier réglage de SOURCE) : off (comme avant) / 1/4 / 1/8 / 1/16 / 1/8T. Hors off, le nuage continu se tait et un grain part à chaque pas de la grille de Core, swing compris (les triolets restent droits) : les grains battent au tempo.

**Filtre de couche** (FILTER 2/4 ou 3/5 pour PS-3100 et Plonk) : encodeur 1 **Model** (TONE = le Tone d'avant, puis LADDER, 303, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, HP 24, BANDPASS, BELGRAD, CLEAN 12, CLEAN 24, HP 12, BP 12, NOTCH, COMB+, COMB-, VOWEL, MORPH, SCREAM, SYNTHI), 2 **Tone** (la coupure, la même qu'en FILTER 1), 3 **Reso**, 4 **XFM** (21/12). La couche passe dans le circuit choisi, à la coupure du Tone (MOD, pression et souffle le bougent aussi) ; l'insert reste libre. Chaque atmosphère garde son filtre ; un GEN en tire parfois un (jamais sur la couche la plus grave, jamais MS-20 ni WASP). MS-20 et WASP tournent en mono au milieu (moitié moins cher, même largeur). Coût : TONE rien, LADDER ~3 %, WASP ~14 % d'un cœur par couche.

**XFM** (même page, encodeur 4, 21/12) : la hauteur de la couche bouge avec le son d'une autre couche, celle choisie en `Source` (SOURCE 1, enc. 5 : `L1`-`L8`), sinon sa voisine (1↔2, 3↔4, 5↔6, 7↔8) ; cette couche doit jouer. Peu = un frisson métallique ; beaucoup = une FM granuleuse, sale (jusqu'à ± 2 octaves). À 0, rien ne change. XFM est gardé avec le filtre (atmosphères, MORPH, Undo, banque, patch) ; un GEN ne le change pas.

**La grille du Synthi** (SOURCE 5/5, Shift + Device depuis SOURCE 1) : les 64 pads = un quart de la matrice 16 × 16 (◄ ► = les quarts). Rangée = source, colonne = destination (nommée en bas). Tap sur un trou = broche blanche (Shift = verte) ; tap sur une broche = enlevée ; pad tenu + encodeur = blanche → rouge → verte ; Delete + pad = ce trou comme le patch ; Delete + Shift + pad = toute la grille. `PINS 14 +2 -1`. Les broches appartiennent au patch tourné. Une boucle est ramenée seule (garde anti-larsen).

**27 styles** (4 pages) : DEEP, FOREST, SHIMMER, DUB, DARK, DAWN, CHOIR, RISE ; PSYCHILL, AMBIENT, DOWNTMPO, GOA, FULL-ON, TRIBE, DARKPSY, HI-TECH ; TEKNO, HARDTEK, HRDTECHN, HARDCORE (lit sombre au tempo, moteurs de FRICHE), MENTAL, ACIDCORE, TECHNO, FREE ; HOUSE, **JAZZ** (lit de 7e / 9e, orgue, piano FM doux), **ORCHESTR** (cordes en divisi, chœur, montée lente). Avec FREEDOM (Shift + New tenu + encodeur 8, ou Select + encodeur 1 sur la page GEN), chaque colonne peut prendre tout moteur que les styles lui donnent. Un GEN peut poser un JUNO en insert d'une couche.

**Browse** (6 pages) : 1 = les 8 d'usine ; 2-5 = les 32 atmosphères A1-D8 ; 6 = pour la couche : `EMPTY`, les 4 sons de son moteur, `? DICE`, `? SOUND`. Browse règle le style (Aube → DAWN, Sousbois → FOREST, Ombre → DARK…). Une atmosphère chargée joue hors scène : tenir une scène 0,5 s pour la garder.

**Gestes propres**

| Geste                         | Effet                                                  |
| ----------------------------- | ------------------------------------------------------ |
| Shift + New tenu + rangée 2   | MUTATE : ALL, HARMONY, LAYERS, VOYAGE, MOTION, SPACE   |
| New / Delete + New            | Variation lente (sur MORPH) / retour                   |
| Shift + Accent tenu           | FILL, retour en 1,5 s                                  |
| Delete / Duplicate + scène    | Vider / copier une atmosphère                          |
| Shift + scène                 | Tout de suite, sans fondu                              |
| Scène tenue + encodeurs 1 / 2 | Son MORPH / son niveau                                 |
| Shift + Record                | CAPTURE : les mains rangées dans l'atmosphère qui joue |
| Stop, lecture arrêtée         | Vide l'espace                                          |

## Nouveau du 09/12 (lot 0812F)

- **MENTAL et ACIDCORE** : page 3 des styles, pads 5-6 : Rumble, Metal, Feedback, modulateurs rapides sur le TONE (le squelch), Synthi en trapèze (MENTAL), drive comme HARDCORE (ACIDCORE).
- **XPANDER, LFO FAST** : sa matrice, vue LFO, encodeur 7 = FAST (×20 en FREE, un quart de la division en TEMPO).
- **GEN dans une scène qui ne joue pas** : BRUME écrit cette atmosphère sans la lancer (cible, couches KEPT, accord de la scène) ; **pas de Voyage tiré**.
- **Duplicate + scène + autre scène** (Session) copie vraiment l'atmosphère. **PANIC** fait TAILS.
- **Sons FM** (lot 0812G) : Glass, Reed et Bell ont maintenant leur vraie FM (avant : la même sinusoïde) ; le son FM par défaut ne change pas. Seul le dernier quart d'INDEX / BRIGHT fait de la FM.

## Parcours d'essai

1. **État vide.** _Attendu :_ `EMPTY  Brws=ATMOS`, seules les toniques luisent.
2. **Une première note.** Bas de la colonne 1, puis quinte, puis colonne 2 rangée 3.
3. **Éteindre.** Retaper brièvement.
4. **Le souffle.** Strip en haut, en bas.
5. **Régler une couche.** Tone, Swell (`0.4s`…), `Space`, Move.
6. **Atmosphère d'usine.** Browse, `Aube` ; scène 1 tenue pour la garder.
7. **Générer.** SHIMMER, DARK.
8. **Varier.** New ×n, Delete + New.
9. **Une seule chose.** HARMONY, SPACE.
10. **Moteur.** Taurus ; Browse page 6, ses 4 sons.
11. **Espace infini.** +SPACE Decay 100 %, Shimmer 55 % ; Delete + Repeat.
12. **FREEZE.** Repeat, puis Repeat.
13. **Intonation juste.** `Tuning` partials. _Attendu :_ le 7e harmonique sonne bas.
14. **Grains.** Couche 5 `Source` L2.
15. **Bande.** Couche 8, Record.
16. **ABSORB.** Accent tenu + enc. 1 sur une machine qui joue.
17. **Modulateurs.** Clip rangée 6 pad 1, TONE, Rate, Depth.
18. **Voyage.** Trois atmosphères sur les pas 1-3, 4 mesures, Shift + Clip.
19. **Verrou de voyage.** Pas 2 tenu + Tone.
20. **FILL.**
21. **Insert de couche.** Add Effect.
22. **Tonalité.** Scales. _Attendu :_ les notes glissent.
23. **CAPTURE.** _Attendu :_ les mains gardées ; sans atmosphère : `CAPTURE: no atmosphere plays`.
24. **MUTATE au même niveau.**
25. **Keys invité** (vieux patch).
26. **Unités.** Swell en secondes ; Targets en lettres.
27. **Moteurs de FRICHE.** Rumble, Feedback.
28. **Style dur.** TEKNO.
29. **Le niveau tient.** 8 notes sur une couche.
30. **Main gardée pendant un fondu.**
31. **Vider Nebula.** Stop une 2e fois.
32. **Modulateurs réparés.** Couche 2 Shape.
33. **Nom des notes.** `L2 Solina: C5  min 10th`.
34. **KEYS.** _Attendu :_ `L2 Solina: C4  min 3rd`.
35. **Tanpura.**
36. **Binaural au casque.**
37. **Synthi.** Patch cran par cran.
38. **Xpander.** Six notes qui respirent.
39. **Lyra.** Hold.
40. **Chaos.** Lock 0.
41. **Grille du Synthi.** _Attendu :_ `SOURCE:MATRIX`, `PINS …`.
42. **Poser une broche.**
43. **Les quarts et le retour.** _Attendu :_ `MATRIX: the patch as written`.
44. **Une boucle volontaire.** _Attendu :_ le niveau est ramené ; dire si ça pompe.
45. **Matrice de l'Xpander.** RAMP 1 → CUTOFF +60 %. _Attendu :_ `Used 4/20`.
46. **32 atmosphères.** Browse pages 2-5. _Attendu :_ A1 à D8.
47. **CHROMATIC.** KEYS, Shift + Note. _Attendu :_ `KEYS CHROMATIC: lit = in key` ; encore = `KEYS IN KEY`.
48. **Gestes de scène.** Duplicate + scène, puis scène tenue + encodeur 1. _Attendu :_ copie ; MORPH de cette atmosphère.
49. **Verrous effacés.** Clip, Delete + pas 2 du Voyage. _Attendu :_ ses verrous partent.
50. **CHORDS.** SEQ 4/4 encodeur 8 avec CANOPÉE. _Attendu :_ les notes suivent ses accords.
51. **Couche coupée qui dort.** Mute tenu + bouton de couche. _Attendu :_ muette ; le processeur baisse (une couche en CUE reste éveillée).
52. **MENTAL.** ►►, pad 5. _Attendu :_ un lit qui grince au tempo (squelch du TONE).
53. **Xpander FAST.** Couche Xpander, matrice, LFO 1 FAST vers CUTOFF. _Attendu :_ un grain rapide sur six voix.
54. **GEN dans une autre scène.** A1 joue ; Session, A3 tenue + Shift + New. _Attendu :_ rien ne bouge ; A3 lancée = la nouvelle atmosphère, sans Voyage.
55. **PANIC.** Nebula (réverbe de 53 s), PANIC. _Attendu :_ silence ; Play ne ramène pas la queue.
56. **Grains au tempo.** Couche Grains, SOURCE dernière page, GrnSync 1/16. _Attendu :_ un grain à chaque double croche, swingué avec Core.
57. **Le pouls.** Note trois fois (GATE), FILL sur une couche. _Attendu :_ la nappe hachée en rythme.
58. **Filtre de couche.** FILTER 2/4 ou 3/5, Model LADDER, Reso haute, souffle. _Attendu :_ le nom du modèle ; la couche se ferme et s'ouvre avec le souffle.
59. **JAZZ.** Shift + New tenu, page 4, JAZZ. _Attendu :_ des accords de 7e / 9e en orgue et piano doux.

## Pièges

- En Clip et sur Device, la rangée du bas ouvre les onglets : In / Out pour la couche.
- Une atmosphère chargée par Browse ou User n'est gardée que si on tient une scène.
- GEN écrit un Voyage sans le mettre en marche (Shift + Clip).
- La prise vivante des grains, la boucle de bande et FREEZE tenu sont gardés en fichiers WAV à côté du patch (20/12) : à la réouverture la bande rejoue, FREEZE revient tenu, la prise des grains continue par-dessus. Mimeo n'est pas gardé : le code n'écrit que la prise des grains, la bande et FREEZE ; à la réouverture, Mimeo repart vide.
- Huit couches pleines chargent le processeur ; couper une couche la fait dormir.
- 10 niveaux d'Undo.
- `--` = un réglage que le moteur n'entend pas.
- Synthi n'occupe qu'une colonne ; sur sa grille, les broches rouges sonnent comme les blanches.

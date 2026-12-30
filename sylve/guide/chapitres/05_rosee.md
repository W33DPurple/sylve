# ROSÉE — huit voix qui jouent toutes seules

**Ce que c'est.** Huit voix « West Coast », une par colonne de pads, chacune menée par un **cerveau** qui décide quand elle frappe : gouttes, bulles, clochettes, bois, verre, toujours dans la gamme. Écho et réverbe communs. Une scène = un **climat**. **Dans tes genres** : la pluie de forest et de psychill, les gouttes dub, les clochettes ambient, les ratchets hi-tech.

**6 cerveaux** : STEPS (motif écrit, 32 étapes), UNCERT (motif qui dérive), RAIN (gouttes qui rebondissent), FIREFLY (flashs qui peuvent se synchroniser), CELLS (une ligne de cellules qui engendre la suivante : une phrase jamais tout à fait la même, toujours l'enfant de la précédente), PARROT (il ne joue rien de lui-même : il répète ce que joue une autre voix, ou ta main, plus tard et plus bas).

1. Sélectionnez une voix, puis ouvrez **SOURCE > SOUND**. Choisissez une ligne pour déclencher une frappe. Essayez STRUCK / BAMBOO puis WATER / RISE.
2. **Blend** règle séparément les niveaux de l’oscillateur, du corps frappé, de l’eau, du bruit, des grains et du son reçu. EXT attend un signal.
3. Écrivez des pas ou choisissez un climat. Le choix d’une autre ligne de SOURCE remet les autres niveaux à zéro. **Undo** restaure le mélange.

**Sources** (SOURCE > SOUND, encodeur 1, par familles ; Shift = la famille suivante ; Select = les huit voix) : 259, FM 2OP, FORMANT, 808, SINE, PPG, SUPERSAW, CZ, SYNC, NOISE, ADDITIVE, DRONES, DPO, BIA (SKIN / LIQUID / METAL), RING, EXT, CHAOS (ROSSLER / CHUA / LOGISTIC), ONDE (une table d'ONDE, reçue d'ATELIER), LYRA (paires en FM croisée ; SOURCE 2/7 : Delay enc. 4, Dist enc. 6, Hyper enc. 7, tout à gauche = `off`), RESONA (un résonateur frappé : Bright, Model par quarts MODAL / SYMPA / STRING / FM, Breath, Struct, Damping). Les noms des encodeurs suivent la source (`(Ratio) --` quand elle ne l'entend pas). `? SON` ne tire jamais EXT.

**EXT** : la voix fait sonner un son venu d'ailleurs dans son corps, accordé sur la note. `From` (SON enc. 4) : AUTO, IN (prise EXT), FORET, RACINE, CANOPEE, CHANT, BRUME, ORAGE, RECOLTE, VOX, SPORE, SLOT 1-16. SON : Excite, From, Mallet, Input, Dry.

**6 corps** : WOOD, METAL, GLASS, SKIN, WATER, STRING. Avec BodyKind, sept autres corps suivent la note. **9 sons de départ** : drop, bubble, blop, bip, bell, pluck, cricket, glitch, texture. **11 climats d'usine** : Morning dew, Cave, Tin roof, Night swamp, Greenhouse, Tropical, Under canopy, Bamboo, Min dots, Min wood, Min glass.

**Au départ** : une ROSÉE neuve est **vide et muette** (l'écran dit `EMPTY`) : Shift + New ou Browse la remplit. Les cerveaux ne tournent qu'avec Play.

## À la souris

Pour changer une seule voix, sélectionnez-la puis cliquez sur **ITS SOUND**. Essayez BELL ou PLUCK. La voix garde son jeu et ses pas.

- Ouvrez **CLIMATES** pour choisir un climat. Dans **VOICES**, cliquez sur une voix pour l’entendre. Glissez vers le haut pour monter son niveau, de côté pour la déplacer. Choisissez son moteur dans **SOURCE > SOUND** et son jeu sur la carte. Tirez le dessin du temps vers le haut pour resserrer les frappes.
- Dans **STEPS**, cliquez pour écrire un pas. La voix suit alors les pas. **LINE** montre leur hauteur. **CATCH** répète ce qui vient de jouer. **FREEZE ALL** garde la dernière mesure des huit voix. Cliquez à nouveau pour les libérer.
- Dans **AMP > ENVELOPE**, Attack, Hold et Decay règlent la porte. Sous **OVER THE WHOLE VOICE**, allongez Fade In pour adoucir toute la voix. Fall, Sustain et Release règlent la suite. **FILTER > GATE** garde les réglages de la porte.
- **FILTER > FILTER** propose ORIG et 26 modèles. Choisissez CLEAN 24, baissez Cutoff et montez Amount sous **FILTER ENVELOPE**. Le début de la note ressort. Réglez Attack, Decay, Sustain et Release indépendamment du volume.
- Dans **AMP > DRIVE + FOLD**, choisissez Type et Place pour chaque effet. PRE agit avant le filtre, POST après. Montez Drive ou Amount. **Into The Gate** agit sur la porte.
- **FX > INSERTS** traite cette voix. **WHOLE MACHINE** traite les huit ensemble. Pour chacun des deux inserts, choisissez Family, Effect, Place et Mix. **MOD** règle DAY + NIGHT et le LFO. Ouvrez **SEQ > BRAIN** pour régler le jeu de la voix.

**Les huit grands boutons**. De gauche à droite au départ, Density, Octave, Timbre, Decay, Body, Drop, To Its Echo, To Its Reverb.

Sur le Push, sélectionnez la voix. **Device** avance d’une page. **Shift + Device** revient en arrière. Voici les encodeurs de gauche à droite.

- **FILTER 3/4 ENVDRV** · F.Amt, F.Atk, F.Dec, F.Sus, F.Rel, Drive, DrvType, DrvPos.
- **FILTER 4/4 FOLD** · Fold, Symm, FoldEnv, FoldVel, FoldTyp, FoldPos.
- **AMP 4/4 VOLUME** · Attack, Decay, Sustain, Release. ITS OWN garde la fin d’origine. La porte reste sur FILTER 1 et AMP 1. Le titre complet de la page ENVDRV est ENV+DRV.

## Les boutons

**Note** : colonne = voix ; un appui la frappe, la rangée donne la hauteur ; pression = le cerveau joue plus (`Press to`) ; **Shift + pad** = geler la voix sur sa dernière mesure. Rangée du bas = choisir la voix (Shift = mute ; bouton tenu + scène 1-6 = son cerveau). Encodeurs : Density, Octave, Timbre, Decay, Body, Drop, Echo, Space de la voix (Shift + encodeur n = ce réglage de la voix n). Strip = ENERGY (dew, drizzle, rain, downpour, storm). In / Out = voix d'avant / d'après. **Record = CATCH** (les dernières mesures bouclent ; encore = relâche). **Octave = l'octave du clavier** (rangées 4-1 de Clip) sur toutes les pages ; **Shift + Octave = l'octave de la voix choisie** (15/12 ; avant, Octave hors Clip).

**Clip** : rangées 8-5 = 32 étapes de la voix ; rangées 4-1 = clavier ; pas tenu = NOTE, VEL, LENGTH, PROB, **COND**, —, RATCH, SLIDE. Une voix hors STEPS demande un 2e appui pour passer en STEPS.

**Track** : colonne = voix (mute, solo, niveau) ; encodeurs = niveaux (Shift = pans).

**Device** (le 1er appui ouvre +CLIMATE)

| Onglet / page                     | Encodeurs 1 à 8                                                                                                                      |
| --------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------ |
| SOURCE 1/7 BRAIN                | Brain, Density, puis les 6 réglages du cerveau                                                                                       |
| SOURCE 2/7 OSC                    | Octave, Tune, Osc, ModRat, ModIndx, ModDest, ModShape, Symmtry                                                                       |
| SOURCE 3/7 BODY                   | BodyType, B Decay, B Pos, B Tone, B Inharm, B Hard, B Noise, B Tune                                                                  |
| SOURCE 4/7 AIR                    | Rise, DropSz, Noise, NoisTon, NoiseDec, Grains, GrainRat, GrainSiz                                                                   |
| SOURCE 5/7 SOUND, 6/7 SOUND+          | Source, Octave, Timbre, ModRat, ModIndx, Symmtry, Order, Osc ; réglages de la source, Filter, Cutoff, Reso                           |
| SOURCE 7/7 KINDS+PLACE | DropKind, GateKind, GateAmt (Memory, Ring), BodyKind, Width, Scatter, Distance, Vary |
| FILTER 1/4                        | LPG Mode (BLOP / PLUCK / OPEN), Decay, Strike, Attack, Hold (Shift = Glide), Tails (Shift = Voices), Timbre, Order                   |
| FILTER 2/4                        | Model, Filter (OFF / LP / BP / HP), Cutoff, Reso, Fold, Symm, F.Env de la voix choisie |
| AMP 1/4 AMP ENV                   | Attack, Decay, Hold, Tails, LPG Mode, Strike, Level, Velocity                                                                        |
| AMP 2/4 MIX                       | Level, Pan, Velocity, Drive, Body, Drop, Source                                                                                      |
| AMP 3/4 DROP+NOISE ENV            | Drop, Rise, DropSz, Noise, NoiseDec, Body, B Decay                                                                                   |
| FX 1/9                            | Own Echo, Space, Duck, DuckRel, EchoRet, Rvb Ret, `REVERB`, `ECHO`                                                                  |
| FX 2/9 OWN ECHO, 3/9 OWN VERB     | Zone, EchoTim, EchoFbk, Color, Halo, Ec Ping, Sync, Ec Hold ; Program, RvDecay, Predelay, Rv Tone, Diffusn, Rvb Ret, Rv Bass, Ec>Rv     |
| FX 4/9, 5/9                       | INSERT, INSERT 2 (les huit voix)                                                                                                     |
| FX 6/9, 7/9                       | V INSERT, V INSERT 2 (la voix choisie)                                                                                               |
| FX 8/9 SENDS A-D                  | `REVERB`, `ECHO`, `GRAINS`, `SHIMMER`, Fold, Symm, F.Env de la voix                                                                   |
| FX 9/9 REVERB/ECHO/DUCK           | `REVERB`, `ECHO`, DuckSrc, `Depth`, Attack, Hold, `Release`, Curve                                                                   |
| MOD page 1                        | Press to, PrsAmt, Vel to, DayNite, Day Len, DayDpth, Link to, RackNrg                                                                |
| MOD, les suivantes                | CV IN, CV OUT, LFO (Device = LFO 2, LFO 3, ENV, ROUTES)                                                                              |
| SEQ 1/5                           | Length, Rate, Dir, Gate, Transp, Spread, Grid, Mod st                                                                                |
| SEQ 2/5 GEN                       | Style, Density, Grid, Sources, Space, Voices, **Target**, Mutate ; rangée 8 = KEEP par voix                                          |
| SEQ 3/5 CLIP, 4/5 STEP, 5/5 CHAIN | PAGE, LEN, REST, TIE, OCT, Written, GridRate ; l'étape tenue ; Next, Times                                                           |
| MACHINE 1/2, 2/2                  | Master, MORPH, Energy, RATE, Grid all, Catch, Link, AutoStor ; SETUP : Chords, New, DayNite, Day Len, DayDpth, Catch, FX Cut, InsMIX |
| +CLIMATE                           | Density, Octave, Timbre, Decay, Body, Drop, Grid, Space                                                                              |

Réglages des cerveaux : STEPS Length, Rate, Dir, Gate, Transp, Spread ; UNCERT Mutate, Bits, PitchSrc, Range, Fluct, Rate ; RAIN Drops, Gravity, Bounce, Leaves, Splash, Spread ; FIREFLY Rate, Coupling, Detune, Flies, Startle ; CELLS Rule (R30 sauvage, R54 tresses, R110 glisseurs, R150 dentelle), Width (cellules par ligne), Range, Flip, Rate ; PARROT Listen (LEFT, RIGHT, ALL, HAND), Delay (en unités : des 1/16 sur la grille), Transp, Times, Vary, Rate. GEN donne CELLS ou PARROT à une ou deux voix, deux climats sur cinq.

**+CLIMATE, les pads** : rangée 8 = 8 climats ; 7 = sons de départ ; 6 pad 1 = texture ; 5 pads 1-6 = cerveau, 7 = `? SON`, 8 = `? CLIMAT` ; 4-1 = clavier.

**22 styles** (3 pages) : MINIMAL, AMBIENT, DUB, TECHNO, PSY, FOREST, GLITCH, BELLS ; TEKNO, HRDTECHN, GOA, FULL-ON, DARKPSY, HI-TECH, PSYCHILL, DOWNTMPO ; TRIBE, HARDTEK, HARDCORE, MENTAL, ACIDCORE, FREE. Les durs posent un CLIP léger (un GEN doux l'enlève, pas celui mis à la main).

**GEN et le son.** Un GEN **du même style avec `Target` NOTES garde le son** : seuls les motifs changent. Le pad d'**un autre style**, ou `Target` SOUND / ALL, tire aussi les sources. Browse règle le style (Cave → DUB, Tin roof → GLITCH, Night swamp → DARKPSY, Greenhouse → PSYCHILL…).

**Velocity** (AMP, 70 % sur une voix neuve) dit combien compte la force d'une frappe, pour son niveau et pour l'ouverture de sa porte : à 70 %, une frappe douce (40) sort 11 à 15 dB sous la plus forte, quel que soit le LPG Mode. À 0, toutes les frappes se valent. Une ROSÉE enregistrée avant la 1.6 garde la porte seule (2 à 6 dB).

**MONO, LEGATO et Glide** (20/12). **Shift + encodeur 6 de FILTER (Tails)** = **Voices** de la voix choisie : POLY (comme avant, ses Tails), MONO (une seule frappe sonne, chaque note refrappe), LEGATO (une note qui arrive pendant la porte de la précédente ne refrappe pas : la frappe continue et change de hauteur ; toutes les sources et le corps suivent la nouvelle note). Hors POLY, la colonne Tails affiche MONO / LEGATO. **Shift + encodeur 5 (Hold)** = **Glide**, 0 à 500 ms (10 ms par cran) : en LEGATO la note liée glisse, en MONO la nouvelle frappe part de la note qui sonne encore ; 0 = saut net ; en POLY il ne fait rien (affiché entre parenthèses).

**Pli** (FX 8/9, encodeurs 5-7) : Fold, Symm, F.Env de la voix choisie, le même pli que CANOPÉE (épaissit sans monter le niveau) ; 0 = rien dans le chemin.

**SOURCE 7/7 KINDS+PLACE**. Tournez DropKind pour passer de BUBBLE à PLOP, GLUG, RILL ou LEAF. Montez Drop pour entendre la goutte. GateKind choisit 292, GLOW, BONGO ou VCA. Avec GLOW, Memory prolonge l’effet des frappes rapprochées. Avec BONGO, Ring fait sonner la note. VCA laisse les aigus passer.

**BodyKind** sur PLONK utilise les six BodyType. Essayez BOWL, HANDPAN, BELL, GONG, KALIMBA, CUP ou BAMBOO pour suivre la hauteur jouée. Width élargit la voix. Scatter déplace chaque coup autour de Pan. Distance atténue certains coups et les envoie davantage dans la réverbération.

**Filtre à modèle** : **FILTER 2/4**, encodeur 1 = Model de la voix (ou SOURCE 6/7 SOUND+, Shift + encodeur 6, comme avant) : ORIG (le filtre d'avant), puis LADDER, 303, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, HP 24, BANDPASS, BELGRAD, CLEAN 12, CLEAN 24, HP 12, BP 12, NOTCH, COMB+, COMB-, VOWEL, MORPH, SCREAM, SYNTHI, fondu en 15 ms. Il remplace le filtre de la voix ; la case Filter affiche son nom ; Cutoff et Reso (3-4 de FILTER 2/4) le pilotent. Verrou : étape tenue + l'encodeur ; cible MOD `3_MODEL`.

**Suivre les accords** (MACHINE 2/2 SETUP, encodeur 1 **Chords**) : OFF (comme avant), STRONG (les notes sur un temps tombent sur une note de l'accord que joue CANOPÉE ou un Push Chords), ALL (toutes les notes). Les gouttes restent dans la gamme, mais l'accord s'entend ; sans accord publié, rien ne change.

**ATELIER → ROSÉE**

Dans ATELIER, choisissez ROSÉE et une voix, puis appuyez sur **SEND**. Avec ALL, la voix sélectionnée reçoit le son. Retrouvez les envois dans **SOURCE > SOUND > ATELIER**. La banque de la machine conserve jusqu’à 16 sons. La première ouverture peut prendre un moment. Les anciennes sessions gardent leur oscillateur ONDE.

Les pas et les cerveaux de ROSÉE déclenchent le moteur d’ATELIER. Les huit commandes Sound M1 à M8 agissent selon les affectations du son reçu. Sur Push, utilisez Note. Les affectations LIVE personnelles ont priorité. Sur XL, utilisez Learn. Pour un seul pas, ouvrez ce pas et réglez la source, les macros ou FX Mix.

Les six effets de la voix jouent dans l’ordre **FX 1 à FX 6**, puis viennent les inserts de voix A et B et les départs. **FX MIX** dose les six premiers ensemble. Sur Push, dans V INSERT, l’encodeur 3 parcourt 1 à 6 puis A et B. V INSERT 2 ouvre les huit réglages de l’effet choisi. Les fichiers externes doivent rester accessibles après export.

**CHANT** : quand ROSÉE suit CHANT (FOLLOW) et que le GEN de CHANT tire sax, trompette ou vibraphone, la voix V1 prend un son proche (DRONES soufflé, BIA METAL), `CHANT > SAX on V1` ; une voix en KEEP ne bouge pas.

**La mesure du rack** (21/12) : CATCH compte des mesures de la mesure de Core (Record tenu + scène = 1 à 32 de ces mesures) ; Duplicate + Record écrit la première mesure dans les étapes, en doubles croches de la mesure (12 étapes en 3/4 et 6/8, 24 en 12/8). MORPH glisse sur des mesures de la mesure, et le BOUNCE dure des mesures entières. Les temps de la mesure sont marqués sur les pads des étapes.

**Browse** : page 1 = climats F1-F8 ; 2 = F9-F11 et `? DICE` ; 3 = les scènes ; 4-5 = sons de départ ; 6+ = corps Plonk. **User** = le climat qui joue ; il garde aussi, voix par voix, le filtre (FILTER, MODEL), VOICES, FOLD / SYMM / F.ENV et les réglages propres de la source.

**Gestes propres**

| Geste                                                 | Effet                                                   |
| ----------------------------------------------------- | ------------------------------------------------------- |
| Shift + New tenu + rangée 2                           | MUTATE : ALL, NOTES, RHYTHM, ACCENTS, FILL, SEED, SOUND |
| New / Delete + New                                    | MUTATE de la voix choisie / son retour                  |
| Record tenu + scène                                   | Longueur du CATCH (1-32 mesures)                        |
| Shift + Record / Duplicate + Record / Delete + Record | CATCH neuf / écrit dans les étapes / oublié             |
| Delete / Duplicate + bouton de voix                   | Effacer ses étapes / y copier la voix choisie           |
| Scène tenue + Shift + autre scène                     | Chaîne « ? » (réparée le 08/12)                         |

## Nouveau du 09/12 (lot 0812F)

- **SLIDE** (étape tenue + encodeur 8) : LOCK fait glisser jusqu'à l'étape suivante les verrous lus en continu (coupure et résonance du filtre de la voix, `REVERB` / `ECHO`) ; pas les réglages lus à la frappe, ni le type de filtre, ni les inserts. ON : la note qui sonne encore va à la hauteur de l'étape sans refrapper (d'un coup, ou en glissant avec Glide hors POLY) ; si rien ne sonne, l'étape frappe. Pas de glissé en mode RANDOM.
- **Fixed Length tenu + New = figer les dés** : ce que les conditions et probabilités ont décidé à la dernière passe est écrit dans les pas (`BAKE: N steps written` ; `BAKE: play it a pass first` ; `BAKE: no dice on this pass`). Une entrée d'Undo. Sur ROSÉE la probabilité compte aussi ; une étape muette est éteinte.
- **MENTAL et ACIDCORE** : page 3 des styles, pads 4-5. MENTAL : CZ, SYNC, RING, degrés 0-3-7-b2 ; ACIDCORE : CZ, NOISE, RING, rolls, le plus sec.
- **GEN dans une scène qui ne joue pas** (Session, scène tenue + Shift + New) : ROSÉE écrit ce climat sans le lancer, avec sa cible et ses voix KEPT, son ENERGY gardée.

## Nouveau du 15/12 (lot 1512, verrous)

- **Une condition par verrou** : étape tenue + **Fixed Length** + encodeur d'un réglage verrouillé = la condition de ce verrou (la liste de COND, le même compteur de passes de la séquence ; « - » = toujours). Fixed Length + VEL / RATCH (encodeurs des attributs) fait de la vélocité / du ratchet de l'étape un verrou à condition (l'étape revient à son défaut ; revenir à « - » le lui rend). Ligne 4 : la condition sous l'encodeur (« 1:2 », « x4 2:2 ») ; le pad clignote. BAKE (Fixed Length + New) fige les dés des verrous. Un réglage sans verrou : « no lock (turn first) ». Mode Steps seulement ; sauvé par l'étiquette « T » du patch.

## Parcours d'essai

Prérequis : Play en marche.

1. **État de départ.** _Attendu :_ `EMPTY`, rien ne joue ; Shift + New ou Browse met un climat.
2. **Climat d'usine.** Browse, F1 `Morning dew`. _Attendu :_ pluie, bulles, cloche, lucioles.
3. **La météo.** Strip `dew` puis `storm`.
4. **Autres climats.** `Tin roof`, `Min dots`.
5. **Générer.** Shift + New ; TECHNO, BELLS.
6. **Varier une voix.** New ×n, Delete + New.
7. **Régler une voix.** Density, Timbre, Decay, Body, Drop, Echo, Space.
8. **Tout d'un coup.** Select + encodeur 1.
9. **Changer de cerveau.** Voix tenue + scène 3, puis 4 ; FIREFLY `Coupling` 90 %. _Attendu :_ un même battement.
10. **Source.** SON 808, Octave -1, Order à fond. _Attendu :_ un boum grave.
11. **Le corps.** WOOD, METAL, GLASS, SKIN, `Body` haut.
12. **La porte.** BLOP, PLUCK, OPEN ; `Tails` 0.
13. **Grille.** +CLIMATE `Grid` 0 → 100 %.
14. **Étapes.** Voix en STEPS, PROB, RATCH, SLIDE.
15. **Verrou.** Étape tenue + FX 9/9 `REVERB` 80 %. _Attendu :_ cette étape seule dans la réverbe.
16. **Geler.** Shift + pad d'une voix.
17. **CATCH.** Record, puis Record.
18. **FILL.** Shift + Accent tenu.
19. **Dés.** `? SON`.
20. **Filtre de voix.** SOUND+ LP, Cutoff bas ; `Ec Hold`.
21. **Scènes.** Ranger, alterner (glisse sur 4 mesures), enchaîner.
22. **Console.** Track.
23. **Exporter le CATCH.** Duplicate + Record. _Attendu :_ `CATCH: written into Steps`.
24. **CAPTURE.** Shift + Record.
25. **MUTATE au même niveau.**
26. **Sens de lecture.** Double + bouton 2. _Attendu :_ le message renvoie à `Dir`.
27. **Résonateurs.** Shift + SON enc. 1 jusqu'à EXT, CANOPÉE en accords. _Attendu :_ les accords dans les corps.
28. **SPORE dans les résonateurs.** From = SPORE.
29. **Insert de voix.** V INSERT SCREAM sur la voix 3.
30. **Climat dur.** TRIBE. _Attendu :_ `STYLES 3/3 …`.
31. **BIA, RING.**
32. **Réglages après un GEN.** Timbre, ModIndx sur une voix 259.
33. **Climat et style.** `Cave`, Shift + New. _Attendu :_ `GEN style: DUB`.
34. **CLIP retiré.** TEKNO puis AMBIENT.
35. **Ec Hold et Stop.** _Attendu :_ l'écho s'éteint peu à peu.
36. **LYRA.** Shift jusqu'à LYRA, ModIndx. _Attendu :_ les paires grincent.
37. **CHAOS.** Timbre haut, CHUA.
38. **LYRA, Delay.** `off` → 60 %, puis `off` = le son d'avant exact.
39. **LYRA, Dist et Hyper.** _Attendu :_ plus mordant, pas plus fort ; FM hachée.
40. **GEN qui garde le son.** Climat en FOREST, Shift + New ×3. _Attendu :_ les motifs changent, les sources restent.
41. **Autre style = autre son.** Pad DUB. _Attendu :_ motifs et sources neufs.
42. **Conditions.** Étape tenue + COND 1:4. _Attendu :_ elle ne joue qu'une mesure sur quatre.
43. **Chaîne « ? ».** Scène 1 tenue + Shift + scène 2, scène 3 remplie. _Attendu :_ après 1, la 2 ou la 3.
44. **ROSÉE neuve.** Ajouter une ROSÉE, Play. _Attendu :_ `EMPTY`, silence ; Shift + New = un climat.
45. **SLIDE LOCK.** Étape 1 verrou Cutoff bas, étape 2 haut ; étape 1 tenue + encodeur 8 LOCK. _Attendu :_ le filtre glisse de l'une à l'autre.
46. **Figer les dés.** Étapes à PROB 50 %, une passe, Fixed Length tenu + New. _Attendu :_ `BAKE: N steps written` ; les étapes muettes sont éteintes.
47. **MENTAL.** ►►, pad 4, à 190 bpm. _Attendu :_ un climat dur, accentué, au niveau de HARDTEK.
48. **GEN dans une autre scène.** A1 joue ; Session, A3 tenue + Shift + New. _Attendu :_ rien ne change ; lancer A3 = le nouveau climat.
49. **LEGATO et Glide.** Voix 1 en STEPS, FILTER Shift + encodeur 6 sur LEGATO, Shift + encodeur 5 sur 120 ms. _Attendu :_ les notes liées glissent sans refrapper.
50. **Chords.** CANOPÉE en accords ; MACHINE 2/2 Chords ALL. _Attendu :_ les gouttes dessinent l'accord.
51. **Model.** SOUND+, Shift + encodeur 6 sur 303, Reso haute. _Attendu :_ la case Filter dit 303 ; une goutte qui couine.

## Pièges

- Les deux mutes (rangée du bas et Track) attendent la mesure.
- Record = CATCH, pas un enregistrement des pads ; Quantize met le Grid de la voix à 100 %, encore = le Grid d'avant, Shift = les huit voix.
- Shift + New sur le même style garde le son : pour changer de son, autre style ou `Target` SOUND.
- Une scène rangée à la main prend le nom de ce qui joue (7 lettres), suivi de `*`.
- EXT reste muette sans son extérieur.
- Delay, Dist, Hyper de LYRA ne se verrouillent pas et ne se modulent pas.
- Après un GEN, la petite correction de niveau (vers 12 s) se fait lentement (1,5 dB au plus, sur 8 s).
- WASP en Model coûte 15 à 20 % d'un cœur par voix : un ou deux à la fois.

# GRAINE — le sampler

**Ce que c'est.** Huit **slots**, un fichier chacun (WAV, AIFF, MP3, FLAC, OGG, M4A ; six minutes au plus). GRAINE trouve seule le tempo, les attaques et la tonalité du fichier. Chaque slot se joue aux pads, se règle, se séquence (1 à 128 pas) et se lance au bon moment, sur le tempo de Core. **Dans tes genres** : la boucle de break, la voix découpée, la nappe étirée, le resampling du rack.

Un slot joue dans un **MODE** (SOURCE 1/9, encodeur 1) :

- **ONE** : le fichier comme un son ; ses 16 points de départ sur les pads.
- **LOOP** : une boucle sur le tempo de Core ; ses 16 points de départ sautent dedans.
- **SLICES** : ses tranches sur les pads (CUT : ATTACKS, EQUAL, BEAT, HAND ; jusqu'à 64 tranches, Octave = tranches 33-64).
- **NOTES** : joué dans la gamme de Core, huit voix, GLIDE.

Le temps (SOURCE 1/9, encodeur 4) : FREE, REPITCH (la vitesse, comme un disque), BEATS (les attaques sur le tempo), TONES (la hauteur gardée, sans grain entendu sur une voix), TEXTURE (fenêtres longues qui errent : nappes, bruits).

**Au départ** : slots vides ; Shift + Browse ouvre les fichiers, ou dépose des fichiers à la souris : un sur un slot, plusieurs à partir de ce slot, ou un dossier (ses huit premiers sons, par nom). Un seul Undo reprend tout le dépôt. Un fichier que GRAINE ne peut pas lire dit pourquoi (`S3: damaged, or not music`) et le slot garde ce qu'il avait.

## À la souris

Cliquez sur **LOAD A FILE** dans une case vide ou sur le nom du fichier déjà chargé. Pour recevoir un son d’ATELIER, choisissez la ligne GRAINE et la case voulue à côté de **SEND** dans ATELIER. Le WAV arrive dans cette case.

- Dans **WAVE**, choisissez un des huit emplacements. Déposez un fichier sur la case voulue. Le triangle le joue. **YOUR SLOTS** regroupe les banques. Cliquez sur l’onde pour écouter à partir de ce point. Double-cliquez pour couper. Le clic droit choisit la partie.
- Au-dessus de l’onde, choisissez **ONE**, **LOOP**, **SLICES** ou **NOTES**. En dessous, **RECORD** règle la prise et **LOCK** protège le son pendant GEN et MUTATE. Dans **STEPS**, cliquez pour écrire une note, Ctrl + glisser pour copier un pas et Shift + molette pour changer de tranche. **NOTES** montre les hauteurs.
- Dans **AMP > ENVELOPE**, réglez Hold, Attack et Decay. Essayez une note tenue ou une boucle pour entendre Sustain et Release. Dans **FILTER**, choisissez GRAINE ou un des 26 filtres, dont LP 24. **How Far** ouvre le filtre en positif et le ferme en négatif. **How Fast** règle la chute. Attack, Sustain et Release complètent l’enveloppe.
- Dans **FILTER > DIRT + EQ**, choisissez le Type de Drive puis sa Place. ITS OWN garde le traitement d’origine, PRE passe avant le filtre, POST après. Dans **FILTER > FOLD**, choisissez Type et Place puis montez Amount. **FX > INSERTS** donne deux effets par emplacement avec Family, Effect et Mix.

**Les huit grands boutons**. De gauche à droite au départ, Tune, Start, End, Cutoff, Resonance, Attack, Decay, Slot Level.

## Les boutons

**Note** (rangée 8 en haut) :

| Pads                    | Rôle                                                                                             |
| ----------------------- | ------------------------------------------------------------------------------------------------ |
| Rangée 8                | Les huit slots : tap = jouer / lancer sur sa grille (LAUNCH : NOW, 1/16, BEAT, BAR, 2 ou 4 BARS) |
| Rangée 7                | Choisir un slot, sans le jouer                                                                   |
| Rangée 5                | Arrêter le slot (sur la même grille)                                                             |
| Rangées 1-2             | Les 16 points de départ ou tranches du slot choisi ; NOTES : rangées 1-4 = le clavier            |
| Shift + slot            | Le verrouiller (le GEN le saute)                                                                 |
| Delete + slot           | Le fichier s'en va                                                                               |
| Duplicate + slot + slot | Ses réglages copiés (pas son fichier)                                                            |

**PAD** (SOURCE 1/9, encodeur 2) : ONESHOT, GATE (tant que tenu), LOOP (boucle tant que tenu), TOGGLE (un tap lance la boucle, un tap l'arrête). **CHOKE** : les slots d'un groupe se coupent l'un l'autre. **FOLLOW** : après F.BARS mesures, AGAIN, NEXT, RANDOM ou STOP.

**Encodeurs** (Note) : TUNE, START, END, CUTOFF, RESO, HOLD, DECAY, LEVEL du slot choisi. In / Out ou ◄ ► = slot d'avant / d'après.

**Rangée du bas** (boutons sous l'écran) : bouton = choisir le slot (Shift + bouton aussi : il ne coupe plus) ; **Mute tenu + bouton** = couper le slot sur la mesure ; Solo tenu + bouton = solo ; **Shift + Mute + bouton** = coupe sèche, tout de suite (`S3 CUT dry`).

**Clip = le lanceur** : une colonne = un slot, une rangée = un pattern de la page (◄ ► : A, B, C, D). Tap = le slot prend ses réglages de ce pattern et part sur sa grille ; tap sur ce qui joue = arrêté. **Clip encore = STEPS** : rangées 8-5 = 32 pas de la piste du slot choisi (◄ ► = pages de 32, jusqu'à 128) ; rangée 4 = la piste ; rangée 3 = les mutes ; rangées 1-2 = les 16 points de départ (le stylo). Clip encore = retour au lanceur. **Track** = la console des slots.

**Un pas tenu** + encodeur : CUE, VEL, LENGTH, PROB, COND, **MICRO** (6), RATCH, **SLIDE** (8). MICRO : ±12/24 de pas, 1/24 par cran (Shift : 1/240). SLIDE : la hauteur glisse depuis la note d'avant du slot (60 ms au moins, dans tous les modes). **Pas tenu + un encodeur d'un onglet Device** = un verrou ; **six verrous par pas**, le septième remplace le plus ancien (`LOCKS 3/6`).

**Scènes** : les 32 patterns (A1-D8 : réglages des slots, séquence, slots qui jouent). Tap = sur la mesure ; Shift + tap = tout de suite ; tenir = ranger ; Delete + tap = vider ; Duplicate + tap = copier ; une tenue + une autre = chaîne. Une boucle que la scène neuve ne joue pas s'éteint en 1 s ; les coups joués sonnent jusqu'au bout.

## Record et resampling

- **Record** (horloge en marche) : les frappes aux pads s'écrivent dans la séquence du slot joué, sur le pas le plus proche, avec leur vélocité et leur décalage (MICRO). En 16 LEVELS, le niveau joué devient un verrou du pas (PITCH : la hauteur exacte). Record encore = fin. Une prise = un Undo. Les boucles (LOOP) et les lancements quantifiés ne s'écrivent pas.
- **Shift + Record = RESAMPLE**, à la mesure suivante (`RESAMPLE > S2: next bar`). Shift + Record encore avant le départ = il part quand le son arrive (`on the sound`). **Record seul l'arrête ou l'annule.**
- **Record tenu + scène** = BOUNCE ; **Record tenu + bouton du bas** = TAKE : ce que joue la machine de ce bouton est pris sans câble, à la mesure suivante (Shift : slots 9-16).
- Réglages du resampling : MACHINE, encodeurs 2-5 (source, destination, longueur, mute de la machine prise).

## Device

Onglets SOURCE (9 pages), FILTER (2), AMP (3), FX (4), MOD (5), SEQ (3), MACHINE, +SLICE.

| Onglet / page    | Encodeurs 1 à 8                                                                      |
| ---------------- | ------------------------------------------------------------------------------------ |
| SOURCE 1/9       | Mode, Pad, Launch, Tempo, Tune, Start, End, Reverse                                   |
| SOURCE 2/9       | Cut, Slices, Choke, Follow, F.Bars, Glide, Fine, Key (OFF / TO CORE)                 |
| SOURCE 3/9 GRAIN | On, G.Size, G.Dens, G.Spray, Pitch, Speed (0 = figé), G.Sprd, Mix                       |
| SOURCE 4/9       | Fenêtre, écart et sens des grains ; seuil des attaques ; 16 LEVELS ; couches ; rôle  |
| SOURCE 5/9 LOOP  | Sens (FORWARD / PINGPONG), départ, fondu de la boucle, mode des points               |
| SOURCE 6/9 VOICE | Voice (OFF, TRANSWAV, TAPE, CMI, LM-1, **SP1200**, **DISC**, **ELASTIC**), puis TRANSWAV : W.Pos, W.Scan, W.Smth, W.Even |
| SOURCE 7/9       | TAPE : T.Soft, T.Wow, T.Tone, T.Len ; CMI, LM-1, SP1200 : C.Rate, C.In, C.Filt, C.Track |
| SOURCE 8/9 DISC  | D.Move, D.Time, D.Span, D.Weight, D.Fader, D.Hand                                     |
| SOURCE 9/9 ELASTIC | E.Form, E.Time, E.Size, E.Flat, E.Track                                              |
| FILTER 1/2       | Cutoff, Reso, Env Amt (positif ou négatif), F.Decay, Low Cut, Drive, Crush, Vel>Flt |
| FILTER 2/2       | Type, Drv Type, Downsmp, Low, High, DrvPos, Fold, FoldTyp                                             |
| AMP 1/3          | Attack, Hold (sur le tempo), Decay, Level, Pan, Vel, `Sl REV`, `Sl ECHO`                  |
| AMP 2/3          | FDecay, EnvAmt (le filtre) ; P.Dec, P.Env (la hauteur) ; M.Att, M.Dec, M.Amt, M.To        |
| AMP 3/3          | **Sustain**, **Release**, **Vary**, F.Att, F.Sus, F.Rel |
| FX 1/4 ENVOIS    | Master, `REVERB`, `ECHO`, `GRAINS`, `SHIMMER`                                                                     |
| FX 2/4, 3/4      | INSERT, INSERT 2 du slot (Add Effect y mène)                                         |
| FX 4/4 SEND/DUCK | `REVERB`, `ECHO`, Duck, DuckRel                                                        |
| MOD (5 pages)    | ENERGY ; LFO (2) ; ENV (dont **P ENV**, encodeurs 7-8) ; CV IN ; CV OUT              |
| SEQ 1/3          | Séquence, longueur de piste, mute, **Pulses** ; fondu des scènes (Xfade, A, B) ; **Rotate** |
| SEQ 2/3 GEN      | Style, Density, Gen.File, —, —, **FREEDOM**, Target, Mutate                          |
| SEQ 3/3 CHAIN    | Next, Bars                                                                           |
| MACHINE          | Master, source, destination, longueur et mute du RESAMPLE                            |
| +SLICE           | Cut, Slices, Start, End, la tranche et son bord (coupe à la main)                    |

**FILTER 2/2, Type** : GRAINE (son passe-bas, par défaut), LP 12, HP 12, BP, LP 24, HP 24, MS-20, SEM, NOTCH, LADDER, 303, POLIVOKS, WASP, COMB, VOWEL, puis **JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, BANDPASS, BELGRAD**, puis SCREAM, SYNTHI, MORPH et COMB-. JUPITER à BELGRAD jouent en mono sur le slot (un slot panoramiqué reste à sa place, un fichier large se resserre). Verrouillables par pas.

**Voice SP1200** (SOURCE 6/9) : 12 bits à 26 kHz ; la hauteur se fait en sautant ou en répétant les échantillons rangés. Descends TUNE : le grain grossit. C.Track à droite = filtre fixe, à gauche = il se ferme avec le son (F.Decay dit en combien de temps). C.Rate plus bas = le disque échantillonné trop vite.

**Voice DISC** (SOURCE 6/9, réglages en 8/9) : le fichier comme un disque. Une frappe ou un pas = un geste calé sur le tempo : BABY, CHIRP, STAB, TEAR, FLARE, TRANSFRM, SCRIBBLE, TAPESTOP, BACKSPIN, START, DICE (tiré au sort). PAD sur GATE ou LOOP : le geste se répète tant que tu tiens. **Le ruban = ta main sur le disque** (rien d'autre à tenir ; Shift + ruban = ENERGY) ; D.Hand fait la même chose à l'encodeur. D.Fader coupe sur le tempo (1/9 à 1/32) ou aux changements de sens (TURNS). D.Weight = le poids du disque. D.Move se verrouille par pas : un geste différent à chaque pas.

**Voice ELASTIC** (SOURCE 6/9, réglages en 9/9) : la hauteur, le temps et les formants séparés, comme le V-Synth. Joue des notes : la voix garde sa taille. `E.Form` la rapetisse ou la grossit sans changer la note ; `E.Time` ralentit, arrête (0) ou recule ; `E.Flat` à droite = la mélodie du fichier sur une seule note, que tu joues ; `E.Size` à gauche = plus mordant, à droite = nuage ; `E.Track` = les formants suivent la note, comme une bande. Fait pour une voix ou un instrument seul ; un accord ou un bruit passe en grains.

**Sustain et Release** (AMP 3/3) : pour une note ou un pad tenu, et pour les boucles. DECAY descend jusqu'à `Sustain` et y reste ; relâché, le son s'éteint en `Release` (tout à gauche l'écran dit `DECAY` : le même temps que DECAY). À 100 % et `DECAY`, rien ne change. Une frappe jouée une fois descend toujours jusqu'au silence.

**Vary** (AMP 3/3) : pas deux frappes pareilles. Chacune est un peu plus haute ou plus basse (0,6 demi-ton au plus) et un peu plus faible (6 dB au plus), les faibles plus sombres. OFF par défaut ; GEN en met sur les percussions et les tranches, très peu sur un kick ou des notes, pas du tout sur une boucle.

**Vel>Flt** (FILTER 1/2, encodeur 8) : une frappe douce est plus sombre, pas seulement moins forte. 50 % sur un slot neuf ; au-dessus de la moitié de la vélocité, les aigus restent.

**P ENV** (MOD page 3 ENV, encodeurs 7-8) : une enveloppe de hauteur à chaque note, en lecture libre (pas sur les grains).

## Fichiers et banque

**Shift + Browse = FICHIERS** : encodeur 1 = le fichier, encodeur 2 = la famille ; **un bouton du bas = ce fichier dans ce slot** ; Browse = fermé. Les boutons de scène : **1 LIBRARY**, **2 BANK** (ton dossier : clic droit > Sample bank), **3 ATELIER** (le dernier rendu d'ATELIER ; ils sont en tête de LIBRARY, famille « ATELIER » ; relu à chaque ouverture), **4 PREVIEW**, **8 REREAD**. L'écran les numérote. Les pads continuent de jouer.

**User** = les huit slots rangés dans ta banque.

## Générer

New = MUTATE (sur la mesure) ; Shift + New = GEN ; New tenu + ◄ ► = pages des styles, New tenu + rangée 1 = ce style ; Delete + New = l'ancre. **FREEDOM** : SEQ 2/3 encodeur 6, ou Select + encodeur 1, ou Shift + New tenu + encodeur 8.

**Un GEN des sons garde l'équilibre des slots** : quand il ferme un filtre ou ajoute du DRIVE, il règle LEVEL pour que le slot reste aussi fort qu'avant, et il ne ferme jamais un filtre au point de faire disparaître le fichier. MUTATE fait pareil. Le kick, la basse et les boucles qui ont un kick restent au milieu.

**24 styles** (3 pages) : FOREST, PSY, PSYCHILL, DUB, TEKNO, AMBIENT, DOWNTMPO, BREAKS ; DARKPSY, FULL-ON, TECHNO, TRIBE, HARDTEK, HARDCORE, FREE, FUNK ; DNB, JAZZ, HOUSE, DISCO, SWING, CLASSIC, LATIN, AFRO. Les six derniers ont 5 ou 6 grilles chacun, tirées par la graine piste par piste ; SWING retarde le « et » des temps par le MICRO des pas.

**La mesure du rack** (21/12) : un GEN écrit une mesure de la mesure de Core (12 pas en 3/4 et 6/8, 24 en 12/8). Une piste garde son nombre de mesures : 32 pas écrits en 4/4 deviennent 24 en 3/4. Les grilles sont lues par rôle (temps, contretemps, croches de triolet) ; dans un temps pointé, les doubles croches entre les croches de triolet restent vides et le swing n'est pas ajouté (le temps swingue de lui-même). Une piste qui existe garde sa longueur : 16 pas contre un 3/4 tournent en travers des barres. Les temps de la mesure sont en gris dans STEPS.

**Gen.File** (SEQ 2/3, encodeur 3) : OFF, EMPTY (un fichier pour les slots vides), ALL (pour tous, sauf les verrouillés). Le GEN des fichiers connaît house, disco, gypsy, brass, orchestra, strings, piano, salsa, bossa, afro…

**Crossfader du rack** (Session, Shift + strip) : les slots glissent vers le pattern B.

## Parcours d'essai

Prérequis : Play.

1. **Un fichier.** Shift + Browse, encodeur 1, bouton du bas 1. _Attendu :_ le fichier dans le slot 1.
2. **Jouer.** Rangée 8, pad 1 ; rangées 1-2. _Attendu :_ le fichier, puis ses points de départ.
3. **Boucle.** SOURCE 1/9, Mode LOOP, Tempo BEATS. _Attendu :_ la boucle sur le tempo de Core.
4. **Tranches.** Mode SLICES, Cut ATTACKS. _Attendu :_ une frappe par pad.
5. **Notes.** Mode NOTES. _Attendu :_ le clavier dans la gamme, rangées 1-4.
6. **Lanceur.** Clip, tap dans une colonne. _Attendu :_ le slot part sur sa grille.
7. **Pas.** Clip encore (STEPS), allumer des pas.
8. **Record.** Record, jouer les pads 2 mesures, Record. _Attendu :_ les frappes écrites dans les pas ; Undo les retire.
9. **MICRO et SLIDE.** Pas tenu + encodeur 6, puis 8. _Attendu :_ le coup en retard ; la hauteur qui glisse depuis la note d'avant.
10. **Verrous.** Pas tenu + sept encodeurs de FILTER. _Attendu :_ `LOCKS 6/6`, le plus ancien remplacé.
11. **Filtre de FORÊT.** FILTER 2/2 Type JUPITER, Reso haute.
12. **Resampling.** Shift + Record. _Attendu :_ `RESAMPLE > S… next bar` ; Record l'arrête.
13. **ATELIER.** Un rendu dans ATELIER ; Shift + Browse, scène 3, bouton du bas. _Attendu :_ le rendu dans le slot.
14. **GEN.** Shift + New tenu, ►, SWING. _Attendu :_ le « et » des temps en retard.
15. **Coupe sèche.** Shift + Mute + bouton du bas. _Attendu :_ `S1 CUT dry`, tout de suite.
16. **Scène.** Une boucle dans A1, rien en A2 ; lancer A2. _Attendu :_ la boucle s'éteint en 1 s.
17. **Scratch.** SOURCE 6/9 Voice DISC, puis le ruban. _Attendu :_ le fichier avance et recule sous le doigt, muet quand le doigt ne bouge plus. Rangée 8 : un geste sur le tempo.
18. **SP1200.** Voice SP1200, TUNE -12. _Attendu :_ un grain métallique que OFF n'a pas.
19. **Voix élastique.** Une voix dans le slot, Voice ELASTIC, Mode NOTES, E.Flat à droite. _Attendu :_ elle chante la note jouée ; E.Form change sa taille sans changer la note.

## Pièges

- Le tempo d'un fichier : écrit dans son nom (`120BPM`), il est sûr. Sinon GRAINE écoute, puis vérifie que le fichier tient des mesures entières : une boucle coupée net sur 1, 2, 4, 8 ou 16 mesures a son tempo exact, même courte.
- Key TO CORE ne fait rien sur un fichier sans tonalité (un bruit, une boucle de batterie).
- Slot en DISC : le ruban tient le disque ; ENERGY passe sur Shift + ruban.
- Shift + bouton du bas choisit le slot, il ne le coupe plus : couper = Mute tenu + bouton.
- Record écrit la séquence ; le resampling est sur Shift + Record.
- Record n'écrit que si l'horloge tourne.
- Les huit derniers types de filtre resserrent un fichier stéréo.
- La source du resampling est sur MACHINE, encodeur 2.

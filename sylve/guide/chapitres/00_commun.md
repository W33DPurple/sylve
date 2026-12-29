# Ce qui est pareil partout

Une page de grammaire, puis le tableau de ce qui change d'une machine à l'autre. Chaque chapitre machine ne redit pas ce qui est ici.

**Vocabulaire.** _Rangée du haut_ = les 8 boutons sous l'écran (elle choisit la machine). _Rangée du bas_ = les 8 boutons au-dessus des pads. _Rangée 1_ des pads = celle du bas, _rangée 8_ = celle du haut. _Boutons de scène_ = les 8 à droite des pads. Les noms entre `crochets` sont ceux de l'écran.

## Brancher et entendre

- Rien à câbler : Sylve relie elle-même chaque machine à Core, et Core à la carte son (SETTINGS, première ligne).
- **Canaux fixes** sur un Core neuf : 1 FORÊT, 2 RACINE, 3 CANOPÉE, 4 CHANT, 5 ROSÉE, 6 BRUME, 7 ORAGE, 8 RÉCOLTE ; les autres prennent le canal d'une machine absente, sinon 9 à 16.
- **22 machines** : FORÊT, RACINE, CANOPÉE, CHANT, ROSÉE, BRUME, ORAGE, RÉCOLTE, ÉCORCE, SPORE, FRICHE, POLLEN, SOURCE, SENTIER, SÈVE, LIANE, ÉPINE, GRAINE, ATELIER, LISIÈRE, **LUCIOLE** (l'image, sans son) et **CONFLUENCE** (la table de DJ). SENTIER, SÈVE et LUCIOLE ne sonnent pas ; LIANE presque pas.
- ORAGE et ÉCORCE se placent seules sur le master. CHANT joue le synthé collé contre elle.
- **DIRECT n** (prise de Core) sort le canal n avant tout : plus de fader, envois, ORAGE, ÉCORCE, CEILING ni enregistrement du set.

### Les invités

Chords, Knobs, Turing, Keys, Steps, Chance, Grain et Keybed collés contre une machine (14 hôtes : toutes sauf SENTIER, ÉPINE, SÈVE et LUCIOLE) perdent leur bouton : bouton de la machine puis **Out / In** (ou **Shift + In / Out** sur une machine qui se sert d'In / Out) = l'invité suivant / précédent ; **Note** = retour. Turing et Steps nourrissent MOD 1-4 sans câble ; Keys joue sa machine ; Grain enregistre sa machine (New). Chance n'agit qu'avec un câble.

## Choisir la machine

| Geste                           | Effet                                                                  |
| ------------------------------- | ---------------------------------------------------------------------- |
| Bouton de la rangée du haut     | Cette machine prend le Push, sur la page où on l'avait laissée         |
| Haut / Bas                      | Machine précédente / suivante                                          |
| ◄ ► (sans page ouverte)         | Machines 1-8 / 9-16 (sauf une machine qui prend les flèches : LUCIOLE) |
| Mute / Solo + bouton de machine | Coupe / solo, sur la mesure (Shift = tout de suite)                    |
| Delete + bouton                 | Arrêt de la machine sur la mesure ; encore = elle reprend              |
| Shift + Solo + bouton           | CUE : la machine au casque                                             |
| Pan & Send tenu                 | ORAGE par-dessus n'importe quelle machine                              |

Couleurs : vert = au premier plan ; plein = elle sonne ; faible = muette ; rouge = coupée ; clignotant = attend la mesure. **En arrivant sur une machine**, la ligne 4 de l'écran montre 4 s ce que font ici Accent, Repeat, Octave, Record, Double, Quantize et Shift + encodeur (le tableau plus bas). Une touche de la rangée du bas, Shift ou Select l'efface.

## La grammaire

**Modes.** Note = jouer ; Clip = écrire (pas, sauf BRUME : le voyage, ORAGE : les transitions, RÉCOLTE : la capture) ; Track = la console de la machine ; Device = les réglages ; Browse = les sons ; User = la banque perso (enregistre au relâcher, si rien d'autre n'a été touché).

**Device.** Huit onglets sur la rangée du bas (SOURCE, FILTRE, AMPLI, FX, MOD, PAS, MACHINE, et un 8e propre). Device = le dernier onglet vu, puis la page suivante ; Shift + Device = la précédente ; bouton d'onglet = cet onglet, encore = page suivante ; **onglet tenu + bouton de scène n = page n** (au-delà de la 8e page d'un onglet : Device répété seulement). Note, Clip, Track ferment Device. Les pads restent ceux du mode d'avant.

**TEMP.** User tenu + encodeurs = tordre le son un moment ; User relâché, tout revient en 50 ms, rien n'est écrit.

**Browse.** Encodeur 1 = la liste ; boutons de scène = ses pages ; bouton de la rangée du bas = charger ce son ; Browse encore = fermer, et charger la ligne si tu as bougé dans la liste (ouvrir puis fermer sans rien tourner ne charge rien ; fermer en tenant Shift non plus). Note, Clip, Track ou Device ferment la liste sans rien charger. **Encodeur 8 = GENRE** (ALL, PSY, FOREST, DARK, GOA, PSYCHILL, AMBIENT, DUB, DOWNTMPO, TECHNO, MENTAL, CLUB : seulement ceux de la machine) ; la liste filtrée commence par `? DICE` (un son du genre au hasard) et le genre devient le style de GEN. User (liste ouverte) = usine / banque perso. **User** seul range sous `USER 01`… ; **Shift + User** = le nom. Un son pris dans Browse arrive au niveau des autres sons de la machine.

**INIT (partir de rien).** Delete tenu + Browse = le son édité à nu (toutes les machines à son : le son au premier plan, la piste, le pad, le slot, la voix, la couche ; ÉCORCE : la chaîne ; ORAGE : l'effet montré ; LUCIOLE : l'image ; CHANT : l'expression et les ornements) : moteur ou échantillon, niveau et notes gardés, le reste au neutre, ses liens MOD partis ; Undo rend tout. RACINE, SPORE : rangée 6 pad 7, FAM INIT, comme avant. ATELIER : aussi Delete + GEN (rangée du bas).

**Générer (New).**

| Geste                                     | Effet                                                                                           |
| ----------------------------------------- | ----------------------------------------------------------------------------------------------- |
| New                                       | MUTATE : une variation autour de l'ancre                                                        |
| Shift + New (relâché)                     | GEN dans le style choisi                                                                        |
| Shift + New tenu + pad de la rangée 1     | GEN dans ce style (◄ ► = page de styles)                                                        |
| Shift + New tenu + pad de la rangée 2     | MUTATE d'une sorte (pad 1 = ALL)                                                                |
| Delete + New                              | Retour à l'ancre (posée par le GEN), partout                                                    |
| Duplicate + New / Duplicate + Shift + New | PAGE MUTATE / PAGE DICE des 8 réglages affichés (ÉCORCE : non) ; Select + New ne fait plus rien |
| Undo / Shift + Undo                       | Défaire / refaire (16 niveaux ; 10 sur FORÊT, CANOPÉE, POLLEN, SOURCE, BRUME, FRICHE, LUCIOLE)                          |

- Play en marche : GEN et MUTATE **tombent sur la mesure**, New clignote ; Undo avant la mesure annule ce qui attend (`GEN cancelled`).
- La page GEN = Device > PAS, 2e page : `Style`, densité, `Target` (NOTES / SOUND / ALL), `Mutate`. Rangée 8 des pads de cette page = KEEP par élément.
- **Une machine vide** tire tout au premier GEN (notes et son). **Un autre style** (Shift + New tenu + pad d'un autre style) tire aussi le son sur RACINE, SPORE et ROSÉE. Le même style regénéré suit `Target` : avec NOTES, **le son ne bouge pas**. Un GEN ne touche pas à l'ENERGY, aux niveaux ni aux envois.
- Charger un son d'usine dans Browse règle aussi le style de GEN (`GEN style: TRIBE`).
- Exceptions : RÉCOLTE (New = capture), ORAGE (New = MUTATE de l'effet tenu, Shift + New = un favori), LIANE, SÈVE, LUCIOLE, ÉCORCE (New tenu + rangée 1, sans Shift).

**Les scènes d'une machine : 32 patterns.** Les boutons de scène montrent la page choisie sur Session (A1-A8 … D1-D8 ; Shift + Haut / Bas sur Session).

| Geste                               | Effet                                                                                               |
| ----------------------------------- | --------------------------------------------------------------------------------------------------- |
| Bouton de scène                     | Ce pattern sur la mesure ; Shift = tout de suite (sur celui qui joue : relance)                     |
| Tenir 0,5 s                         | Range ce qui joue (scène vide ou en cours)                                                          |
| Select / Delete / Duplicate + scène | Version rangée à la main / vider / copier ce qui joue                                               |
| Scène tenue + autre scène           | Chaîne ; + Shift = chaîne « ? » (une scène tirée au hasard ; sa LED clignote ambre avant d'arriver) |
| Scène tenue + encodeur 1 / 2        | Vers quelle scène / après combien de passages                                                       |
| Double tenu + scène                 | Vitesse : 1/4 TIME … NORMAL … QUAD (machines à pas)                                                 |
| Double tenu + bouton 1-4 du bas     | Sens : FORWARD, REVERSE, PENDULUM, RANDOM (machines à pas, ÉPINE, GRAINE, ATELIER, LISIÈRE compris ; LIANE aussi ; pas ROSÉE)                               |

**ALL SCENES (Shift tenu + Select tapé, ou le bouton ALL SCENES de l'écran ; le même geste l'éteint)** : allumé, Select clignote et un réglage de son tourné change dans toutes les scènes remplies de la machine, le même écart partout pour un bouton, la même valeur pour un choix ; un seul Undo rend toutes les scènes, Select + scène rappelle toujours la version rangée à la main (FORÊT, RACINE, SPORE, CANOPÉE, POLLEN, SOURCE, ROSÉE, BRUME, FRICHE, ORAGE, ÉPINE, ÉCORCE, LIANE, GRAINE ; les autres répondent `not on this machine`).

AUTO STORE (ON sur une machine neuve) range la scène qu'on quitte. **Le doigt gagne** : un encodeur touché garde sa valeur quand une scène arrive (`CUTOFF held: hand kept`, Push matériel seulement). Couleurs : vert = joue, vert clignotant = attend, jaune clignotant = suivante de la chaîne, ambre faible = remplie.

**Les pas** (FORÊT, RACINE, SPORE, CANOPÉE, CHANT, ROSÉE). Tap = poser, tap bref sur un pas plein = l'effacer, Shift + pas = note douce. **Pas tenu + encodeurs** = NOTE, VEL, LENGTH, PROB, COND, MICRO, RATCH, SLIDE ; **pas tenu + encodeur d'un onglet Device** = verrou (Delete + pas tenu + encodeur = retiré) ; **Accent + pas tenu** = accent du pas ; Fixed Length + pas = dernier pas ; Duplicate + pas + pas = copie ; pas tenu + pas plus loin = liaison (pas sur FORÊT). COND va de 1:2 à 8:8, FILL, FIRST… ; **pas tenu + Shift + encodeur 7** = forme du ratchet (`x4 BUILD`) ; **encodeur 8 SLIDE** = off / ON / LOCK / ON+LOCK (RACINE, SPORE ; FORÊT : off / LOCK) : LOCK fait glisser les verrous jusqu'au pas suivant. **Pas tenu + Fixed Length + encodeur d'un réglage verrouillé** = la condition de ce verrou (1:2, FILL, PRE…), sur les six machines à pas ; Fixed Length + VEL / RATCH = vélocité / ratchet du pas en verrou à condition (FORÊT : MICRO aussi).

**Moduler (Add Track = MOD).** MOD tenu + tourner = ce réglage suit le LFO ; MOD tenu + pad 1-8 de la rangée 8 puis tourner = autre source (LFO 2, LFO 3, enveloppe, vélocité, hasard, lien, LFO du rack, kick) ; MOD tenu + pad 1-4 de la rangée 7 = suiveurs AMP 1-4, pad 5 = enveloppe de hauteur P ENV ; MOD tenu + pad 1-8 de la rangée 6 = macros MAC 1-8 ; MOD tenu + un pad des rangées 1 à 5 (ou 6-8 de la rangée 7) = la pression, comme avant (seules les rangées 6-7 ont changé) ; MOD + Delete + tourner = retiré ; Shift + MOD = page LFO. `~` devant une valeur = modulée. Après l'onglet MOD : LFO 2, LFO 3, ENV, ROUTES, CURVE, ALL, MACRO, AMP, PITCH, SOUND, FOLLOW. Prises MOD 1-4 : MOD > CV IN, pad de la rangée 8 puis tourner le réglage.

**Moduler chaque note à part.** MOD tenu + pad 1-6 de la rangée 5 (enveloppe, LFO, vélocité, hauteur, pression, hasard de la note), tout lâcher, puis tourner le réglage dans les 30 s : chaque note tenue a la sienne. Pris par CANOPÉE (Vector, CS-80, Poly SEM, Eighties, Rarities, Scanned, Terrain, TX81Z) et ROSÉE ; ailleurs l'écran dit `not per note here`. Temps de l'enveloppe et du LFO : Device > MOD, puis Shift + Device (page NOTE).

**LIVE.** Doigt sur un encodeur de Note + Device, puis tourner un réglage = cet encodeur de Note le prend ; Delete + doigt = rendu.

**Select = l'aide.** Select tenu = la légende de la machine ; tenu seul 1 s = la carte des boutons sur les lignes 2-4, tant qu'il est tenu (un autre bouton, un pad ou un encodeur rend la légende).

**BOUNCE** (ex-FREEZE). **Select + Record tenu 1 s** : la machine enregistre sa boucle à la mesure suivante (16 mesures au plus), puis la rejoue sans calculer : même son, moins de processeur. `BNC WAIT`, `BOUNCE 2/4`, `BOUNCED`. Un appui court ne fait rien (`BOUNCE: hold Select+Record 1 s`) ; le même geste tenu 1 s la rend au direct (`BOUNCED: back live`). Refusé si une route vivante la module ou si FM From est allumé. Pas de BOUNCE sur RÉCOLTE, ORAGE, ÉCORCE, CHANT, SENTIER, SÈVE. Select + Record n'enregistre jamais. **FREEZE** ne veut plus dire que « le son tenu ».

**BAKE = Fixed Length tenu + New** (figer les dés) sur FORÊT, RACINE, SPORE, CHANT, CANOPÉE, POLLEN, SOURCE, ROSÉE, ÉPINE : ce que les dés ont décidé à la dernière passe (PROB, A:B, PRE, NEI) est écrit dans les pas ; un pas qui a joué devient « toujours », un pas muet est vidé. Une entrée d'Undo. `BAKE: N steps written`, `BAKE: play it a pass first`, `BAKE: no dice on this pass`.

**Enregistrer.** Record dans un pattern vide (FORÊT, RACINE, SPORE ; CANOPÉE) : ce qu'on joue devient des pas, la boucle s'allonge à 1, 2 ou 4 mesures. **Shift + Record = CAPTURE** : ce qu'on vient de jouer sans enregistrer devient le motif. **Automation** = arme l'enregistrement des encodeurs ; Delete + Automation = tout effacer ; **Fixed Length tenu + scène** = longueur de cette passe d'automation (1-32 mesures) : ce n'est pas la longueur d'une prise (sauf RÉCOLTE et ORAGE). Shift + Accent tenu = FILL de la machine.

## La mesure du rack (21/12)

**Le geste.** Tap Tempo tenu + encodeur TEMPO : 4/4, 3/4, 6/8, 12/8, 5/4, 7/8. L'écran la montre à côté du tempo (`>3/4` = elle attend la barre). Horloge en marche, elle change sur la barre suivante ; arrêtée, tout de suite. Une scène peut aussi porter sa mesure (Session, scène tenue + Scales, encodeur 6 METER ; voir Core). Aucun autre geste : chaque machine lit la mesure de Core.

**La règle.**

- Un **GEN** écrit une mesure de la mesure courante : 12 pas en 3/4 et 6/8, 24 en 12/8, 20 en 5/4, 14 en 7/8 ; 2 ou 4 mesures si le pattern en avait 2 ou 4. Le pas 1 retombe sur chaque barre.
- Un pattern qui existe **garde sa longueur** : 16 pas contre un 3/4 tournent en polymétrie. Refaire un GEN pour le caler. Un pattern vidé fait une mesure.
- Les grilles et les lignes écrites en 4/4 sont lues **par rôle** : chaque pas de la mesure prend le pas qui a le même rôle (temps fort, temps, contretemps, croche de triolet), pas celui du même numéro.
- En 4/4, rien ne change.

**Ce qu'on entend.**

- **3/4**, la valse : grosse caisse sur le 1, caisse claire sur le 2 et le 3 (en psy et techno, le kick sur les 3 temps) ; les basses gardent les temps 1, 2 et la levée de fin de mesure ; une walking marche sur 1, 2, 3 ; les accords changent à la barre.
- **6/8**, deux temps pointés : le kick sur chacun, les charleys en croches de triolet ; les basses roulantes roulent kick - basse - basse (`Density` dose les croches) ; AFRO et LATIN : la cloche africaine, sur deux mesures.
- **12/8**, quatre temps pointés : le shuffle, le blues lent, la cloche `x.x.xx.x.x.x`. Pas de swing ajouté dans un temps pointé (il swingue de lui-même).
- **5/4, 7/8** passent par la même lecture par rôle, sans figure écrite à la main. Le 7/8 du rack compte 2 + 2 + 3 ; ORIENT (FORÊT) garde son aksak 3 + 2 + 2.
- Suivent aussi la mesure : scènes, chaînes, transitions, sets, mutes, enregistrements, BOUNCE (des mesures entières), le numéro de mesure, le métronome (un clic par temps, plus aigu sur le 1), un Chords collé (un accord enregistré dure une mesure, se pose sur le temps).

**Ce qui reste en 4 temps** : les « 1 BAR » de STUTTER, HALF, TAPESTOP, SUBDROP d'ORAGE et les LFO « 1 BAR » (des rondes) ; le SEQ de SÈVE ; un WAV chargé dans RÉCOLTE ; un break posé tel quel dans FORÊT.

Le détail est dans chaque chapitre.

## Ce que Core prend avant la machine

- **Double** : un tap n'arrive qu'au relâché. **Shift + Double** = double les voies d'automation, sur toutes les machines.
- **Delete + un encodeur qui a une voie d'automation** efface la voie (pas le verrou ni le LIVE).
- **Double toucher d'un encodeur** (horloge arrêtée) = valeur par défaut.
- **Add Effect sur la page REVERB/ECHO/DUCK** = l'insert du canal de Core (Shift = INSERT 2). Ailleurs, Add Effect = l'insert de la piste, de la couche ou du son choisi.
- **La pression par note** demande l'option de Core « Poly aftertouch (sysex 01, unverified) » (menu, souris). Sans elle, le Push 1 envoie une seule pression pour toutes les notes tenues.

## Tableau des exceptions machine × bouton

| Machine                              | Accent              | Repeat tenu                      | Octave                                   | Record                               | Double / Quantize   | Shift + encodeur                                       | Strip / Shift + strip             |
| ------------------------------------ | ------------------- | -------------------------------- | ---------------------------------------- | ------------------------------------ | ------------------- | ------------------------------------------------------ | --------------------------------- |
| FORÊT                                | tout à fond         | roulement                        | —                                        | prise                                | x2 / grille         | Note, Clip : console (enc. n = piste n) ; ailleurs fin | ENERGY / —                        |
| RACINE, SPORE                        | tout accentué       | roulement                        | clavier                                  | prise                                | x2 / micro à 0      | fin ; Clip sans pas : octave                           | dose A<>B / bend                  |
| CANOPÉE, POLLEN, SOURCE              | —                   | roulement                        | clavier                                  | prise dans la séquence               | CAPTURE, boucle libre | fin ; Track : 2e jeu                                   | ENERGY ou MORPH / geste du moteur |
| CHANT                                | tout accentué       | roulement                        | clavier                                  | phrase / overdub                     | x2 / cale la phrase | fin ; Track 1-3 : octave                               | ENERGY / bend                     |
| ROSÉE                                | tout accentué       | roulement                        | octave de la voix                        | CATCH                                | x2 / Grid 100 %     | Note, Track : console des voix ; Source : toutes       | ENERGY / —                        |
| BRUME, FRICHE                        | ABSORB              | FREEZE (Delete + Repeat = TAILS) | octave de la couche (FRICHE GATE : page) | bande                                | —                   | Note : console des couches                             | ENERGY / —                        |
| ORAGE                                | tenu = tout à 100 % | roulement du tampon              | —                                        | slot de transition                   | pad XY / —          | fin                                                    | TENSION ou dose / crossfader      |
| RÉCOLTE                              | écoute des entrées  | STUTTER (Shift = SCRATCH)        | HALF / REV                               | capture / overdub                    | —                   | Note : console                                         | SWEEP / platine                   |
| ÉCORCE                               | —                   | —                                | —                                        | —                                    | —                   | fin                                                    | ENERGY / —                        |
| ATELIER, LISIÈRE                     | voir leur chapitre  | —                                | clavier                                  | prise                                | x2 / —              | fin                                                    | Snd M1 (LISIÈRE : Filter) / bend  |
| LIANE, ÉPINE, LUCIOLE, SÈVE, SENTIER | voir leur chapitre  |                                  |                                          |                                      |                     |                                                        |                                   |

**Delete + pad n'a pas le même sens partout** (vue Note) : FORÊT efface les **pas** de la piste, ÉPINE vide le **son** du pad, GRAINE retire le **fichier** du slot. Undo rend tout dans les trois cas.

**Shift + pad** : pas doux (Clip, partout), ornement (CHANT Note), gèle la voix (ROSÉE Note), verrouille l'effet (ORAGE), verrou du pad (ÉPINE). **Track** : console partout, sauf RACINE et SPORE (PATTERNS) et ÉCORCE (faders de 8 réglages).

## Envois et insert

- **Quatre bus pour tout le rack**, dans Core : A REVERB, B ECHO, C GRAINS, D SHIMMER (leur TYPE : Volume > Device > BUSES). À l'écran, les envois s'appellent **`REVERB`**, **`ECHO`**, **`GRAINS`**, **`SHIMMER`**.
- Dernière page de l'onglet FX : **REVERB/ECHO/DUCK** (`REVERB`, `ECHO`, Duck Src, `Depth`, Attack, Hold, `Release`, Curve) ; Device encore = **CORE BUSES** (TYPE et retour des 4 bus). BRUME, ROSÉE, CANOPÉE ont avant elle **FX SENDS A-D** (les 4 envois de l'élément choisi) ; FORÊT et RACINE envoient vers C et D dans DYN > SENDS.
- **Duck** a la même course sur toutes les machines : 25 % = -3 dB, 50 % = -8, 75 % = -15, 100 % = -24. Ce qu'il écoute et sa durée se règlent une fois pour tout le rack : chapitre Core, « Le duck ».
- FORÊT, CANOPÉE, ROSÉE, BRUME gardent leur écho et leur réverbe **propres** : `Own Echo`, `Own Rvb`.
- **Insert** (FX > INSERT) : encodeur 1 = l'effet (Shift = famille), 2 = MIX, 3 = PRE / POST (Shift + 3 = **slot B**, un 2e effet à la suite), 4-8 = ses réglages ; INSERT 2 = ses 8 réglages. Le slot B n'est ni verrouillable ni modulable ; le même effet en A et B partage ses réglages.
- **Couper un insert en live : MIX à 0.** Il ne coûte alors plus rien (sauf échos et réverbes, qui gardent leur traîne).

**Les 79 effets d'insert**, dans l'ordre de l'encodeur 1 :

| Famille                            | Effets                                                                                 |
| ---------------------------------- | -------------------------------------------------------------------------------------- |
| ModFX / Classic FX                 | VIBE, MEMORY / DIM 320, PHASE 90, DELAY 2, PHASER                                      |
| DriveFX / Space Echo               | 808, RAT, LP 101 / RE-201, ECHOREC, EP-3, DUB                                          |
| Filters                            | FILTER, DJ FILT, AUTO WAH, VOWEL, COMB, SMILE, MURF, SHERMAN                           |
| Rhythm FX                          | GATE, PUMP, REPEAT                                                                     |
| Lo-Fi & Color                      | CRUSH, FOLD, RING MOD, SHIFTER, VINYL, RADIO, BODE, BISCUIT                            |
| Chorus & Space / Reverbs           | JUNO CH, ENSEMBLE / EASEL SP, CONV REV, PLATE, 224, GATED, RAINMAKR, GRAMPIAN, SHIMMER |
| Dynamics                           | COMP, EQ, LIMIT, API 550B, LA-2A, 2254, PULTEC, 1176, 670                              |
| Downtempo / Voice / Rotary         | BOUNCE, REVERSE, GROWL / VOCODER / LESLIE                                              |
| Sound Design / Motion / Pitch      | MB DRIVE, SPECTRAL, KEY RES, GRAINS, PANHARM / TREMOLO, FLANGER, ADT / PITCH           |
| Mix Tools / Tape & Amp             | TRANSNT, MULTIBND, WIDTH / TAPE, AMP                                                   |
| Sync Delays / Fuzz & Gate / Glitch | SYNC DLY, GRAINDLY / FUZZ, HARDGATE / SHUFFLE, GLITCH                                  |
| Clip & Shape / Scream & Larsen     | CLIP / SCREAM, LARSEN                                                                  |

Repères : LARSEN = un vrai larsen accordé sur la gamme ; PULTEC = LO BOOST et LO ATTEN ensemble à 60 Hz ; 1176 RATIO ALL = le son qui crache ; DUB = écho au tempo avec filtre dans la boucle ; PANHARM = le son refait en 1 à 33 sinus ; CLIP a TIGHT (coupe le grave avant la saturation). PHASE 90, WAH, VOWEL et RADIO gardent le grave.

**Drives durs** (FORÊT AMPLI enc. 8 `Type` ; RACINE / SPORE AMPLI enc. 8 `DrvType` ; insert CLIP) : SOFT (la douce, défaut), HARD, RECTIFY (octave), DIGITAL, SHAPER (repli métallique), FUZZ, FOLD, TUBE, STACK. Sur RACINE et SPORE, `HARD>F` … `STACK>F` saturent **avant** le filtre ; sur ACID, MOOG, SH-101 et TAURUS, c'est dans la voix : la 303 qui crie dans son filtre (`SOFT>F` = `F>SOFT`, l'écran le dit).

## Sommeil et processeur

- Sur Session, en haut à droite : `CPU 74% SPORE` dès 70 % (la machine la plus lourde : à geler d'abord). Dès 90 %, dit sur toute page.
- BRUME coupée (Mute, Solo d'une autre, fader en bas) dort : elle ne calcule plus, ses vu-mètres tombent ; elle repart comme elle était. Shift + Solo + son bouton (CUE) la garde éveillée. ÉCORCE dort quand le rack se tait.
- Un insert à MIX 0 ne coûte rien ; un BOUNCE allège une machine entière.

## Parcours d'essai

Prérequis : un rack qui joue (FORÊT, RACINE, CANOPÉE au moins), Play en marche.

1. **Canaux fixes.** Core neuf, Volume. _Attendu :_ canal 1 = FORÊT, 2 = RACINE, 3 = CANOPÉE, quel que soit l'ordre du rack.
2. **Fader à la souris.** Glisser la barre du canal 2 sur le panneau de Core, puis double clic. _Attendu :_ RACINE baisse puis revient ; le VU suit.
3. **LOUD.** Master tenu + encodeur Master sur -14 ; puis Shift + Master pendant la partie forte. _Attendu :_ 8 s d'écoute, `LOUD MATCH: … trim +x dB`, le rack monte sans écrêter.
4. **WIDTH.** Volume > Device > EQ 1/2, encodeur 6 (WIDTH) sur un canal : 200 %, puis MONO. _Attendu :_ le canal s'élargit, puis se resserre au centre.
5. **PAGE MUTATE.** FORÊT, page FILTRE : Duplicate + New. _Attendu :_ `PAGE MUTATE: n, on the bar`, les filtres bougent un peu, pas le niveau. Duplicate + Shift + New puis Undo avant la mesure : `PAGE DICE cancelled`.
6. **Undo qui annule.** Shift + New, puis Undo avant la mesure. _Attendu :_ rien ne tombe ; le geste d'avant n'est pas défait.
7. **Le doigt gagne.** Garder le doigt sur l'encodeur 1 en Note et lancer une autre scène. _Attendu :_ `… held: hand kept`.
8. **CAPTURE.** RACINE, Record éteint : jouer 2 mesures, puis Shift + Record. _Attendu :_ `CAPTURE: n notes written`, la ligne boucle ; Undo l'enlève.
9. **Sens de lecture.** CANOPÉE en séquence : Double tenu + bouton 2 du bas. _Attendu :_ `DIRECTION: REVERSE`. Bouton 1 : FORWARD.
10. **Chaîne « ? ».** Session : scène 1 tenue + Shift + scène 2. _Attendu :_ `?>` à l'écran ; la scène tirée clignote ambre pendant la dernière passe.
11. **ARRANGE.** Session, Record ; lancer scènes 1, 2, 3 ; Record ; Record encore. _Attendu :_ `ARRANGE: 3 scenes, n bars`, puis le rejeu ; taper une scène : `the hand took over`.
12. **Invité.** Coller un Keys (vieux patch) à droite de CANOPÉE. _Attendu :_ pas de bouton ; CANOPÉE puis Shift + Out = Keys ; Note = retour.
13. **32 patterns.** Session, Shift + Bas (page B) ; FORÊT, Shift + New, tenir la scène 1. _Attendu :_ `B1` ; Shift + Haut : A1 rejoue l'ancien motif.
14. **BOUNCE.** CANOPÉE qui joue : Select + Record tenu 1 s. _Attendu :_ `BNC WAIT`, `BOUNCE 2/4`, `BOUNCED`, même son ; un appui court : `BOUNCE: hold Select+Record 1 s`, rien ne se passe.
15. **Pages de styles.** RACINE : Shift + New tenu, ►, pad 1 de la rangée 1. _Attendu :_ `STYLES 2/6 …`, une ligne FULL-ON ; au Shift + New suivant, retour page 1.
16. **CORE BUSES.** FORÊT, Device jusqu'à REVERB/ECHO/DUCK, puis Device. _Attendu :_ `FX:CORE BUSES`, les 4 types et leurs retours.
17. **SENDS dans Volume.** Volume, ►. _Attendu :_ `SENDS 2/4  A REVERB  B ECHO` ; un `+` derrière les machines dont les pistes envoient déjà.
18. **SLOT B.** Piste de FORÊT, Add Effect : encodeur 1 = CLIP, Shift + encodeur 3, encodeur 1 = SCREAM. _Attendu :_ `A:CLIP` / `B:SCREAM`, la piste sature puis hurle.
19. **GEN suit Browse.** FORÊT, Browse, charger TRIBE, puis Shift + New. _Attendu :_ `GEN style: TRIBE`, un motif tribe ; avec `Target` = NOTES, le kit reste.
20. **Insert sans clic.** Sur une nappe tenue, page INSERT, encodeur 1 cran par cran. _Attendu :_ chaque effet arrive en fondu.
21. **LOUD sans CEILING.** Après un MATCH qui monte : Volume > Device > MASTER 2/3, éteindre CEILING, puis le rallumer. _Attendu :_ `held at 0: CEILING off`, puis `back: CEILING on`, sans trou.
22. **Carte des boutons.** Passer de FORÊT à BRUME. _Attendu :_ la ligne 4 montre 4 s `ACC=ABSORB REP=FREEZE …` ; Shift l'efface. Puis Select tenu seul 1 s : les 3 lignes de la carte, tant qu'il est tenu.
23. **Genre dans Browse.** RACINE, Browse, encodeur 8 sur MENTAL. _Attendu :_ seulement les sons du genre, `? DICE` en 1re case ; Shift + New ensuite = un GEN mental.
24. **Un autre style tire le son.** RACINE qui joue, `Target` = NOTES : Shift + New tenu + pad ACID. _Attendu :_ `… +SND`, la ligne et une 303 arrivent ensemble.
25. **Verrou qui glisse.** RACINE, pas tenu + encodeur 8 sur LOCK, puis un verrou de Cutoff sur ce pas. _Attendu :_ le filtre glisse jusqu'au pas suivant au lieu de sauter.
26. **Ratchet en forme.** Pas tenu + Shift + encodeur 7. _Attendu :_ `x4 BUILD` ; le roulement monte dans le pas.
27. **BAKE.** FORÊT qui joue : Fixed Length tenu + New. _Attendu :_ `BAKE: N steps written` : les pas à probabilité deviennent fixes.
28. **MIX 0.** Un insert RAT sur une piste : MIX à 0. _Attendu :_ le son sec exact ; la charge `CPU` de Session baisse un peu.

## Pièges communs

- Play en marche : un appui bref sur Play ou Stop n'arrête pas. Tenir 0,5 s (ou Shift).
- Presque tout tombe sur la mesure quand Play tourne. Shift = tout de suite.
- Par-dessus Session, Volume ou Scales, la plupart des boutons ne vont plus à la machine (`X: on the machine (Note = back to it)`) : Note.
- Modulations, prises MOD et LIVE sont sauvés avec le patch, pas dans les scènes ni la banque.
- Un GEN avec `Target` = NOTES ne change pas le son : c'est voulu. Pour un son neuf : `Target` SOUND ou ALL, ou le pad d'un autre style.
- Pression « par note » : rien sans l'option Poly aftertouch de Core.
- Si un geste ne correspond pas à ce que dit ce guide, l'écran du Push a raison.

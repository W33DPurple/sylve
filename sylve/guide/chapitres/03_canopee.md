# CANOPÉE — les accords et les nappes

**Ce que c'est.** 83 instruments dans la liste `Engine`, joués par 41 moteurs polyphoniques, un ou deux sons à la fois (SON 1, SON 2), en accords, au clavier, en arpège ou en séquence de 128 pas au plus. Elle publie ses accords (CHANT, RACINE, SPORE, BRUME les suivent). **Dans tes genres** : nappes psychill et ambient, stabs tekno et hard, accords full-on. POLLEN et SOURCE sont le même module avec un autre moteur au premier plan.

**Choisir l'instrument** (SOURCE, encodeur 3 `Engine`) : **tourner = l'instrument suivant**, **Shift + tourner = la famille suivante**. Chaque instrument est à son nom, dans la famille de son son :

- **ANALOG** : Juno-106, Prophet5, Jupiter8, Polysix, PS-3100, MonoPoly, Poly SEM, CS-80, CROSS PW, MEMORY, VOX HUM, TRIDENT
- **VIRTUAL** : Virus B, JP-8000, NordLd 2, Hoover, GRUNGE
- **FM PD** : DX7, CZ-101, TX81Z, FORMANT, HYBRID, FM DAC
- **WAVES** : PPG Wave, Vector, Additive, Terrain, Onde, Grains, Scanned, LINEAR, WAVE SEQ, PARTIALS
- **CHIPS** : Chiptune, TRACKER, RASP, BUZZER, WAVE RAM, 1 BIT, GENDY, CHAIN
- **KEYS** : Tine EP, Wurli EP, Organ, Piano, Farfisa, Mallet, NOVA, ONDIO, HOUSE
- **TOYS** : VAL TONE, ADD 8BIT, STYLO, OPTI, OMNI
- **STRINGS** : Solina, Bowed, Pluck, BANJO, ENSEMBLE
- **WINDS** : Winds, Drones, DUDUK, SHAKU, BANSURI, NEY, ZURNA
- **WORLD** : SITAR, OUD, KOTO, ERHU, KORA, GUZHENG, PIPA, SHAMISEN, SANTUR, BOUZOUKI, MANDOLIN, SAZ
- **VOICES** : Choir, VP-330, Speak, Harmo

Il charge au lâcher, avec un premier son audible ; un appui d'**Undo** rend l'ancien, réglages compris. La souris a la même liste (nom du moteur, au-dessus du son). `Model` reste sur la page du moteur : le tourner change aussi le nom affiché. Chaque instrument arrive au niveau des autres, ses notes tenues aussi.

**Un réglage sans effet le dit.** Tourne un encodeur dont le réglage ne change rien au son que tu as (la vitesse d'un LFO dont la profondeur est à 0, Decay quand Sustain est au maximum, un réglage que cet instrument n'a pas) : l'écran donne la raison, `Decay: no effect, …`, `Vib Rate: no effect, …`.

**Les 41 moteurs**, un par un : Juno-106, Prophet5, Jupiter8, PPG Wave, DX7, Polysix, Solina, Virus B, JP-8000, CZ-101, PS-3100, MonoPoly, NordLd 2 ; Tine EP, Wurli EP, Organ, Choir ; Chiptune, Hoover, Bowed, Winds, Piano, Pluck, Mallet, Drones ; Vector, Additive, Poly SEM, CS-80 ; Grains, VP-330, Speak, Harmo (ceux de POLLEN et SOURCE) ; Terrain ; Onde (tables d'onde, matrice de modulation) ; TX81Z (FM à quatre opérateurs, huit ondes) ; Farfisa (orgue à transistors : une tirette par registre ; `Booster` les remplace, `Knee` ou la pression l'ouvre, `Sour` désaccorde les douze oscillateurs) ; Rarities (dix instruments par `Model`, les quatre derniers plus bas, dont la page suit : FORMANT, voix et voyelles en FM du FS1R ; CROSS PW, largeurs croisées et filtre à quatre modes du Synthex ; NOVA, Novachord à lampes ; ONDIO, Ondioline et Clavioline ; VAL TONE, VL-1 ; ADD 8BIT, tirettes du SK-1 ; `Motion` anime le timbre de chacun, la pression ouvre le filtre et le vibrato) ; Scanned (une corde de masses et de ressorts bouge lentement et sa forme est lue comme onde : `Hammer` et `Place` sa forme, `Tension` sa vitesse, `Stir` ou la pression la remuent, `Hit` la vélocité) ; Eighties (sept instruments par `Model`, les deux derniers plus bas, dont la page suit : LINEAR, D-50, une attaque frappée devant un corps de synthé, `Ring` pour le métal ; HOUSE, orgue et piano du M1, `Org>Pno`, `Lo-Fi` ; HYBRID, SY99, un son échantillonné qui module une FM, `Depth` ; MEMORY, Memorymoog, `V>` : le troisième oscillateur module sa propre voix ; WAVE SEQ, Wavestation, une suite d'ondes au tempo, `Seq` la choisit, `Rate`, `X-Fade`) ; Digital (huit puces et programmes par `Model`, dont la page suit : FM DAC, la YM2612 de la Mega Drive, `DAC` son convertisseur qui grésille quand la note meurt ; TRACKER, la Paula de l'Amiga, échantillons 8 bits lus sans lissage, `Start`, `Loop`, `Arp` et `Retrig` au tempo ; RASP, la POKEY d'Atari, des registres à décalage pour onde, `HiPass` ; BUZZER, l'enveloppe de la YM2149 jouée comme une onde, `Sync` ; WAVE RAM, 32 valeurs réécrites pendant qu'elles jouent, `Morph`, `Write` ; 1 BIT, le haut-parleur du ZX Spectrum, `Width` ; GENDY, la synthèse stochastique de Xenakis, `Lock` à 0 laisse la hauteur errer ; CHAIN, l'onde pliée du VAST de Kurzweil, `Algo`, `Drive` ; `Motion` et `Env>Tone` poussent le réglage principal de chacun). `Engine` charge au lâcher.

**Instruments joués ajoutés le 25/12** (dans les moteurs existants ; Browse les donne tout prêts) :

- **Bowed**, `Body` : GLASS (verres frottés), SAW (scie musicale), WATERPH (waterphone), DAXO (daxophone, `Position` déplace sa bouche), INTONA (bruiteur de Russolo : `Speed` = la manivelle, `Rosin` = les crans). `Style` PIZZ les tape.
- **Drones**, `Model` : HARMNICA (harmonica : au-delà d'un tiers de la pression, la note tenue descend, deux demi-tons au plus ; `Mouth` + `Motion` = les mains), ST ORGAN (orgue de Barbarie, `Pump` = le vent instable).
- **Pluck**, `Instrum` : DULCIMER et CIMBALOM ; note tenue et pressée = roulement des marteaux (`Bend` à 0 = coupé).
- **Mallet**, `Instrum` : LOG (log drum) : `Hardness` = la chute de hauteur, `Buzz` = la saturation.
- **Wurli EP**, `Type` : WURLI, PIANET, GUITARET.
- **Choir**, `Type` : TALKBOX (la pression ouvre la bouche), CHOPS (une syllabe par note, choisie par `Vowel` ; `Motion` passe aux suivantes et hache, `MotRate` = la vitesse).

**Ajoutés le 25/12, claviers et cordes du monde** (chacun a son nom dans `Engine`) :

- **VOX HUM** (Polymoog, le son Vox Humana) : deux couches qui vibrent chacune de leur côté (`Waver`), puis trois résonances communes à toutes les notes (`Low`, `Mid`, `High`, `Shift` les déplace).
- **ENSEMBLE** : les machines à cordes qui ne sont pas la Solina. `Type` OMNI (trois lignes libres), LOGAN (nasal, creux), RS (quatre lignes, large et clair) ; `Cello`, `Viola`, `Violin` = les registres.
- **TRIDENT** : cuivres à un seul filtre pour tout l'accord. `Trigger` SINGLE = une note ajoutée ne relance pas l'attaque, MULTI = elle la relance ; `Flange` est le sien.
- **STYLO** (Stylophone) : `Slide` traverse les plaques une à une depuis la note d'avant, `Scratch` = le contact du stylet, `Wah`.
- **OPTI** (Optigan) : un disque optique usé, sans attaque. Tout revient à chaque tour (`Turn`) ; `Leak` = les notes voisines qui fuient, `Dust`, `Wow`, `Splice` = la collure.
- **OMNI** (Omnichord) : tiens un accord sur les pads, un doigt frotte la plaque et ses notes sonnent du grave à l'aigu sur quatre octaves. `Finger` = sa vitesse, `Sweep` AGAIN = il recommence. `Chord` MAJ, MIN, 7TH : une touche = l'accord.
- **ERHU** : la peau et le vibrato large ; `ACCENT` = la note prise par en dessous.
- **NEY** (souffle, vibrato de tête) et **ZURNA** (anche forte ; `ORNAMENT` = le trille).
- **KORA, GUZHENG, PIPA, SHAMISEN, SANTUR, BOUZOUKI, MANDOLIN, SAZ** : `Ornament` est le geste de chacun (plaque qui frise, note pressée, roulement, plectre sur la peau). Note tenue et **pressée** = roulement ou trémolo sur PIPA, SANTUR, BOUZOUKI, MANDOLIN.

**Ajoutés le 26/12** :

- **GRUNGE** (le principe de l'Evolver) : une scie et deux ondes numériques (`Wave`, `Digital`, qui se modulent par `FM` et `Ring`), et une boucle accordée de la sortie vers le filtre. `Feedbk` = de la corde au larsen, `Fb Tune` = sa note par rapport à la tienne, `Fold` = il se replie au lieu de saturer.
- **PARTIALS** (le principe de la Synergy) : dix harmoniques qui ont chacun leur enveloppe de hauteur. `Scatter` = d'où ils partent, `Fall` = le temps pour tomber en place, `Stagger` = l'un après l'autre, `Wander` = ils restent libres, `Phase` = le dernier module les autres.

**COMBINE** : 1 SON (SON 2 préparé, muet), ENSEMBLE (les deux sur chaque note), MORPH (la strip glisse de 1 à 2), SPLIT (SON 2 sous le point), VELSPLIT (SON 2 sur les notes douces).

**Au départ** : vide et muette (`EMPTY Brws=SOUND`). Shift + New, Browse, ou SOURCE encodeur 3 `Engine`.

## À la souris

- Cliquez sur le nom du son 1 ou 2. Dans **SOURCE**, choisissez le moteur puis ouvrez ses réglages. **MORE OF IT** donne les réglages supplémentaires. **TWO SOUNDS** permet de superposer les sons ou de les répartir sur le clavier. **SETUP > SOUND** sert à les copier ou à les échanger.
- Dans **CHORDS**, cliquez sur **WRITE** puis jouez un des sept accords. Choisissez TYPE, INVERT et SPREAD pour régler la richesse, le renversement et l’écartement. Un clic sur un pas écrit le dernier accord, un autre l’efface. Glissez de côté pour le prolonger. La molette change l’accord. Dans **LINE**, cliquez sur une place vide pour poser l’accord à cette hauteur ou sur une note pour la retirer. **MELODY** et **DUO** donnent deux autres vues.
- Dans **AMP > ENVELOPE**, réglez **Follows** sur ENVELOPE si ce choix apparaît. Essayez le moteur ONDE pour trouver LP 24 dans ses propres filtres.
- Dans **AMP > ENVELOPE**, Attack, Decay, Sustain et Release règlent le volume. Allongez Release pour laisser résonner les notes. Dans **FILTER > SECOND FILTER, ANY MODEL**, choisissez un des 26 modèles ou OFF. Essayez CLEAN 24, baissez Cutoff et montez Amount sous **SECOND FILTER ENVELOPE**. Réglez son Attack, Decay, Sustain et Release pour ouvrir le filtre sans changer la durée des notes.
- Dans **AMP > DRIVE + FOLD**, choisissez Type et Place pour chaque effet. PRE agit avant le filtre, POST après. Montez Drive, puis Amount dans FOLD. Velocity accentue le pli sur les notes fortes. **FX > INSERTS** donne deux effets. Réglez Family, Effect, Place et Mix pour chacun. **MOD** règle les mouvements et **SEQ** la séquence.

**Les huit grands boutons**. De gauche à droite au départ, Cutoff, Resonance, Filter Envelope, Attack, Release, un réglage du moteur, Chorus Amount, Reverb Amount.

## Les boutons

**Note** : disposition `Chords` (rangées 5-8 = accords de la gamme par degré : triades, ouverts, septièmes, neuvièmes ; rangées 1-4 = clavier), `Keys`, `1Finger`. Rangée du bas : 1 LATCH, 2 LAYOUT, 3 VOICING, 4 FLAVOUR, 5 V.LEAD, 6 ARP, 7 SEQ (part / s'arrête sur la mesure, clignote en attendant ; encore = annulé), 8 FILL. Encodeurs : Cutoff, Reso, Env Amt, Attack, Decay, Sustain, Release, LFO Rate du son édité (sur Terrain aussi : Orbit, Size… sont sur `+TERR`). Strip : MORPH, ouverture (1 SON) ou balance ; Shift + strip = le geste du moteur (bend ; Vector : le point ; CS-80 : le ruban ; Terrain : le centre). In / Out = SON 1 / SON 2 ; Shift + In / Out = copie. **Shift + Delete = ALL OFF**.

**Record écrit la séquence** (20/12), en Note comme en Clip : horloge en marche, **Record**, jouer aux pads, **Record** encore. Les notes vont dans les pas de la ligne éditée, au pas le plus proche, avec MICRO, vélocité, durée (gate du pas, TIE pour une note tenue) ; un accord tombe sur un seul pas. Ligne vide = une prise de 1, 2 ou 4 mesures (Fixed Length + Record : longueur libre) ; ligne pleine = ajout par-dessus. La séquence se met à jouer seule. Retoucher : Clip, puis pas tenu + encodeurs comme un pas écrit à la main. **Undo** ramène la ligne d'avant la prise. Son en VOICES MONO ou LEGATO : une note jouée pendant que la précédente est tenue écrit un **slide** sur le pas de la note tenue (comme une 303) ; jeu détaché ou POLY : pas de slide. En CH+MEL, MELODY éditée, un accord de la prise va sur la ligne CHORDS ; plus de 6 notes sur un pas : l'écran dit combien sont perdues. **Shift + Record** en Note = CAPTURE (la boucle libre de ce qui vient d'être joué, comme avant). Horloge arrêtée, en Clip : saisie pas à pas.

**Clip** : rangées 8-5 = 32 pas par page, **4 pages = 128 pas** ; rangées 1-4 = clavier (le « stylo », note ou accord) ; encodeurs sans pas tenu = notes de la rangée (Shift = octave) ; ◄ ► = page, ou séquence de SON 1 / mélodie de SON 1 (S1 Line CH+MEL) / ligne de SON 2 ; Record arrêté = saisie pas à pas. Ici Record, Double, Quantize sont ceux de CANOPÉE.

**Track** : colonnes 1-2 = SON 1 / SON 2 (mute, solo, niveau) ; 3-6 = leurs envois ; colonne 8 rangée 1 = séquence on / off. Encodeurs : Level S1, Level S2, Balance, Pan S1, Pan S2, Oct S1, Oct S2, Fine S2 ; **Shift = le 2e jeu** (réverbe, écho, chorus de chaque son).

**Device**

| Onglet / page                      | Encodeurs 1 à 8                                                                                                        |
| ---------------------------------- | ---------------------------------------------------------------------------------------------------------------------- |
| SOURCE                             | Combine, Son, Engine, Sound, On, Octave, Semi, Detune                                                                  |
| FILTER / AMP                     | Cutoff, Reso, Env Amt / Attack, Decay, Sustain, Release, Level, InsDose, Pan, Fine                                     |
| AMP 2/n et suivantes               | Les enveloppes du moteur, une par page : AMP ENV, FILTER ENV, PITCH ENV, MOD ENV (CZ-101 : `Env` choisit laquelle des six ; DX7 : `Op` choisit l'opérateur) |
| FILTER, dernière page LAYER FILTER | Model (OFF, puis les 26 de LADDER à SYNTHI), Cutoff, Reso, KeyTrk, Env                                        |
| FX 1/6                             | Chorus, ChoMode, `Own Echo`, EchoTim, Feedback, `Own Rvb`, Decay, Duck                                                 |
| FX 2/6, 3/6                        | INSERT, INSERT 2                                                                                                       |
| FX 4/6 OWN ECHO+RVB                | Ec HiCut, EcLoCut, Ec Ping, —, Rv Pre, Rv Damp                                                                         |
| FX 5/6 SENDS A-D                   | `REVERB`, `ECHO`, `GRAINS`, `SHIMMER` du son édité                                                                      |
| FX 6/6 REVERB/ECHO/DUCK            | `REVERB`, `ECHO`, DuckSrc, `Depth`, Attack, Hold, `Release`, Curve                                                     |
| MOD (3 pages)                      | LFO Rate, molette, Press >, ModRate, ModShape, ModSync ; CV IN ; CV OUT                                                |
| SEQ 1                              | Length, Step, Gate, Play (`on>bar`), Lines (1 LINE / +BASS / +ARP / +MELO), S2 Len, S1 Line (CHORDS / MELODY / CH+MEL) |
| SEQ 2 GEN                          | Style, Density, Snd Src, Keep, Natives, Engines, Target, Mutate (`ALL 29`)                                             |
| SEQ 3 ARP                          | Arp, Mode, Rate, Gate, Octaves, Latch, Arp<Lnk (Shift = le motif de 8 pas), Strum                                      |
| SEQ 4 CLIP, 5 STEP, 6 CHAIN        | LINE, LEN, REST, TIE, OCT ; le pas tenu ; Next, Times                                                                  |
| MACHINE 1/3                        | Combine, Split, VelSplit, Balance, SonMorph, MORPH, RATE, Level                                                        |
| MACHINE 2/3                        | AutoStor, Latch, Layout, Voicing, Flavour, V.Lead, RackNrg, Energy                                                     |
| + (`+JUNO`, `+DX7`…)               | Toutes les pages du moteur (au-delà de 8 pages : Device répété)                                                        |

**Les moteurs à connaître.** **CS-80** : deux canaux par voix, pages LAYERS+, II ENV, RING+TREM, SUB OSC ; une 9e note attend une voix libre. **Vector** : MOTION fait tourner la croix. **Additive** : SPEC ENV. **Poly SEM** : MODE LP > NOTCH > HP, BP. **Terrain** : Orbit (ELLIPSE, LISSAJOU, CHAOS), Size, Terrain (SINES … HYPER), Rotate, Warp, Fold. **Winds** : DUDUK, SHAKU (Shift + strip vers le bas = le meri), BANSURI ; **Drones** : HURDY (le chien) ; **Mallet** : MBIRA. La pression par note (CS-80, Vector, Poly SEM, Terrain, Duduk…) demande l'option Poly aftertouch de Core.

**31 styles** (4 pages de 8 ; la rangée 3 montre la page suivante) : 1 PSYCHILL, FOREST, DUB, AMBIENT, TRANCE, GOA, DOWNTMPO, PROG ; 2 TRIBE, TEKNO, HARDTEK, HRDTECHN, HARDCORE, FULL-ON, DARKPSY, HI-TECH ; 3 MENTAL, ACIDCORE, TECHNO, FREE, HOUSE, FUNK, DISCO, JAZZ ; 4 SWING, LOFI, CLASSIC, WORLD, AFRO, DNB, BREAKS. Les styles durs posent un CLIP dans un insert libre ; sur les pads de moteurs mono le GEN pose un chorus (FX 1/6 le montre : tourne-le et le GEN suivant le laisse). Vector, Additive, Poly SEM, CS-80 inventent un son neuf pour le rôle du style. **Un style ne garantit pas un moteur** : AMBIENT peut tirer presque tout (9 fois sur 10 autre chose que des cordes).

**Le GEN des accords** (20/12). Une ligne que GEN écrit pour la première fois fait au moins 2 mesures, 4 dans les styles lents (DUB, AMBIENT, PSYCHILL, DOWNTMPO) ; **la longueur que tu as réglée à la main est gardée**. GEN ne redonne jamais un des quatre derniers rythmes. **WORLD** tire un instrument du monde trois fois sur quatre (famille WORLD, NEY, BANSURI, DUDUK, ZURNA, Drones), **AFRO** la kora, la mbira et les lames de bois d'abord. Chaque style tire parmi 12 à 17 progressions (2, 4 ou 8 accords, une ligne de 32 à 128 pas) et 8 figures de frappe (tenus, syncopés, stabs, accords arpégés) : deux GEN d'un même style se ressemblent peu, et une ligne déjà écrite ne bouge pas. JAZZ : substituts tritoniques, quintes en cascade, turnaround, blues ; CLASSIC : cadences, Pachelbel, marche de quintes, cadence andalouse, choral, basse d'Alberti. **JAZZ, HOUSE, FUNK, CLASSIC tirent un sous-genre** (BEBOP, BALLAD, BOSSA, MODAL, BLUES ; DEEP, CHICAGO, GARAGE ; JB, SOUL, JAZZFUNK ; BAROQUE, ROMANTIC, MINIMAL) et prennent accords, figures, basse et mélodie dans ce seul sous-genre ; l'écran le dit : `GEN JAZZ BOSSA > chords`. **Accords trop larges pour le moteur** (MonoPoly 4 voix, Prophet-5 5, Juno 6…) : le GEN et MUTATE réduisent l'accord eux-mêmes (ils lâchent la quinte, puis la fondamentale, gardent la tierce, la 7e et l'extension du haut). Une ligne LOWER en **+BASS** tire une des 8 basses du style (fondamentale tenue, octaves, quinte, marche vers l'accord suivant, pédale, contretemps) ; **MELODY** (S1 Line, ou +MELO) écrit de vraies phrases, 6 par style, qui finissent posées sur une note de l'accord ; **+ARP** tire un arpège avec silences, ratchets et un sens. Avec `Target` **NOTES**, Shift + New ne touche jamais au son, même dans un autre style ; pour un son neuf avec le style : `Target` ALL. Un son tiré reste : il n'est plus re-tiré 2 s après ; s'il reste un peu bas, l'écran dit `GEN: -3 LU (crests)`.

**Motif de l'arpège** (SEQ 3 ARP, Shift + encodeur 7) : 8 pas (`x` une note, `.` un silence, `2` / `3` un ratchet). Sept formes puis « dés » : tiré au hasard, et retiré à chaque GEN. Sans Shift, l'encodeur 7 reste Arp<Lnk.

**Filtre de couche** (FILTER, dernière page LAYER FILTER) : un filtre à modèle après la somme des voix du moteur, avant l'insert (paraphonique, pas un par voix). Model OFF = rien dans le chemin ; les 26 modèles se fondent en 15 ms (`S1 FILTER: LADDER`). KeyTrk suit la dernière note de la couche ; Env = le niveau de la couche ouvre ou ferme le filtre. Il marche avec tous les moteurs ; sur un moteur sans filtre (DX7, CZ-101, Solina), quand Model n'est pas OFF, Cutoff et Reso de la page commune (et une MOD posée dessus) font bouger ce filtre. Gardé dans le son, verrouillable ; GEN peut aussi régler son enveloppe.

**Onde.** Table ANALOG : l'écran de Pos dit la forme (SINE, TRI, SAW, SQUARE, PULSE, `SIN>TRI` entre deux) et l'encodeur s'arrête sur chaque forme pure. Un son neuf part d'une scie pure. Page **FILT DRIVE** (dernière de l'onglet FILTER) : encodeur 1 DrvTyp1, 2 DrvTyp2 (SOFT>F, F>SOFT, HARD>F, F>HARD, RECT, DIGI, SHAPE, FUZZ, FOLD, TUBE, STACK ; `>F` avant le filtre, `F>` après) ; Drive redevient un pourcentage, Shift + Drive le réglage fin. **SEND d'ATELIER** transfère le son vers **SOUND 1** ou **SOUND 2**, choisi à côté de SEND. Avec ALL, le son édité passe sur ONDE ; `ONDE: LEAD PSY from ATELIER` ; Undo ramène le son d'avant. Une table USER ou DRAWN d'ATELIER part avec lui (une table par machine, gardée dans le patch).

**CHANT à côté.** Quand le GEN de CHANT tire un instrument (JAZZ, FUNK, LO-FI), le son de CANOPÉE qui joue sa mélodie devient sax ténor ou trompette (Winds) ou vibraphone (Mallet), au niveau du son qu'il remplace : `CHANT > SAX on S1` ; Undo revient au son d'avant. Seulement au GEN de CHANT, une fois. SEQ 2 GEN, Keep sur SOUND garde ton son.

**Accords.** CANOPÉE publie la vraie fondamentale de l'accord (plus la note la plus grave) ; le bII est juste en mineur. **Changer la tonalité de la scène transpose les lignes** ; rappeler une scène la ramène dans la tonalité courante.

**La mesure du rack** (21/12) : GEN, MUTATE, les lignes +BASS / +ARP / +MELO et LOWER écrivent dans la mesure de Core (une mesure de 12 pas en 3/4 et 6/8, 24 en 12/8 ; moitié moins pour les styles lents en croches). La ligne est dessinée en 4/4 puis posée par rôle : un accord tenu sur la mesure tient sur la mesure ; un changement sur le temps 3 d'une mesure 4/4 tombe sur le 3e temps d'une valse ; un arpège roule en croches de triolet en 6/8 et 12/8. Les accords changent à la barre. Une séquence vidée fait une mesure. Une séquence qui existe garde sa longueur (16 pas contre 3/4 = polymétrie) ; quand la mesure change en jouant, elle repart du pas 1 sur cette barre. À un RATE autre que NORMAL, CANOPÉE se recale sur la barre de la mesure. En 4/4, rien ne change.

**Browse** : rangées 8-7 = 10 catégories (PAD, STRINGS, LEAD, BASS, KEYS, PLUCK, BELL, BRASS, TEXTURE, FX) ; rangées 6-5 = les machines ; encodeur 2 = catégorie, 3 = machine, 8 = genre ; rangées 1-4 = écouter ; `? DICE` en tête de chaque page. Charger règle le `Style` de GEN (sauf BASS et FX). Shift au chargement = `WITH ALL`. Les moteurs récents (Speak, VP-330, CS-80, Additive) et les basses DX7 / PS-3100 arrivent maintenant au niveau des autres.

**Gestes propres** : Shift + New tenu + rangée 2 = MUTATE ALL, CHORDS, RHYTHM, FILL, VOICING ; doigt sur Split (MACHINE 1 enc. 2) + une touche = point de split ; pas tenu + touches = l'accord dans le pas ; Accent + pas tenu = accent du pas ; Repeat tenu = roulement des notes (Repeat + scène = cadence).

## Nouveau du 09/12 (lot 0812F)

- **SLIDE** : pas tenu + encodeur 8 = off / ON / LOCK / ON+LOCK ; **LOCK = les verrous du pas glissent jusqu'à ceux du pas suivant** (ou vers la valeur du réglage), les réglages à crans ne glissent pas.
- **Conditions** : FILL, !FILL, PRE, !PRE après les 38 d'avant (les numéros d'avant ne bougent pas).
- **Fixed Length tenu + New = figer les dés** : ce que les conditions et probabilités ont décidé à la dernière passe est écrit dans les pas (`BAKE: N steps written` ; `BAKE: play it a pass first` ; `BAKE: no dice on this pass`). Une entrée d'Undo.
- **MENTAL et ACIDCORE** : page 3 des styles (►►), pads 1-2. MENTAL = stab mineur serré sur le 3/16, bII et bVII ; ACIDCORE = un accord par demi-mesure frappé sur chaque croche. Moteurs POLYSIX, JP-8000, VIRUS, HOOVER, CLIP, sans chorus. Valent aussi pour POLLEN et SOURCE.
- Duplicate + scène + autre scène : CANOPÉE ne copie que la carte (comme avant).

## Nouveau du 15/12 (lot 1512, verrous)

- **Une condition par verrou** : pas tenu + **Fixed Length** + encodeur d'un réglage verrouillé = la condition de ce verrou (la liste de COND, le même compteur de passes ; « - » = toujours). Fixed Length + VEL / RATCH (encodeurs des attributs) fait de la vélocité / du ratchet du pas un verrou à condition (le pas revient à son défaut ; revenir à « - » le lui rend). Ligne 4 : la condition sous l'encodeur (« 1:2 », « x4 2:2 ») ; le pad clignote. BAKE (Fixed Length + New) fige les dés des verrous. Un réglage sans verrou : « no lock (turn first) ». Les conditions sont sauvées à part (« lockCond ») : un patch d'avant se recharge tel quel.

## Parcours d'essai

Prérequis : Play en marche. FORÊT avec un kick pour l'étape 14.

1. **État vide.** _Attendu :_ `EMPTY Brws=SOUND`, pads muets.
2. **Générer.** Shift + New. _Attendu :_ `GEN … > chords + S1 sound`, une suite d'accords avec un son tiré.
3. **Styles.** Pads TRANCE (5), AMBIENT (4). _Attendu :_ TRANCE = un lead ; AMBIENT = une nappe, pas forcément des cordes.
4. **Varier.** New ×n, Delete + New. _Attendu :_ variations sur la mesure, puis l'original.
5. **Garder le son.** SEQ 2 Keep SOUND, Shift + New. _Attendu :_ nouveaux accords, même son ; Keep CHORDS : l'inverse.
6. **Sculpter.** Cutoff, Reso, Attack, Release.
7. **Jouer les accords.** SEQ arrêté ; rangées 5, 7, 8 ; VOICING.
8. **Charger un son.** Browse PAD, `Forest Dawn`, monter la strip. _Attendu :_ DX7 vers PPG vitreux.
9. **Deux sons.** Combine ENSEMBLE, Out, autre Engine. _Attendu :_ superposés, la strip fait la balance.
10. **Split.** SPLIT, doigt sur MACHINE 1 enc. 2 + un do. _Attendu :_ SON 2 dessous.
11. **VELSPLIT.** _Attendu :_ doux = SON 2, fort = SON 1.
12. **Arpège.** SEQ 3 Arp on, UpDown, 1/16, 2 oct, Latch. _Attendu :_ l'arpège continue.
13. **Effets.** FX 1 `Own Echo` 40 %, 3/16, 55 %, `Own Rvb` 20 %. _Attendu :_ écho en croche pointée.
14. **Pompe sur le kick.** FX 6/6 DuckSrc KICK, `Depth` 70 %. _Attendu :_ la nappe se creuse au kick.
15. **Insert.** FX 2/6 PHASE 90, MIX.
16. **Pas.** Clip, un accord puis un pas vide ; PROB, RATCH ; verrou de Cutoff.
17. **Deux lignes.** SEQ 1 Lines +BASS. _Attendu :_ SON 2 joue une basse des accords.
    17b. **Accords + mélodie sur SON 1 (15/12).** SEQ 1/6 encodeur 7 S1 Line = CH+MEL, Shift + New ; Clip, ► . _Attendu :_ un seul son joue les accords tenus et une mélodie piquée au-dessus ; ► montre « CLIP: S1's melody », Shift + New y redessine la mélodie seule, les accords restent.
18. **Pages du moteur.** `+JUNO`, Device. _Attendu :_ les vrais réglages.
19. **FILL.** Bouton 8 tenu. _Attendu :_ frappes doublées, arpège plus rapide.
20. **Scènes.** Ranger trois scènes, alterner. _Attendu :_ glisse sur MORPH.
21. **Modulation.** MOD tenu + Cutoff. _Attendu :_ `~`, oscille sur une mesure.
22. **ALL OFF.** Shift + Delete. _Attendu :_ silence immédiat.
23. **Sens de lecture.** Double tenu + bouton 2, puis 4. _Attendu :_ à l'envers, puis ordre tiré.
24. **CAPTURE.** SEQ arrêté, jouer, Shift + Record. _Attendu :_ `CAPTURE: loop …`.
25. **PAGE DICE.** `+JUNO`, Duplicate + Shift + New. _Attendu :_ timbre neuf au même niveau.
26. **Keybed en couche** (vieux patch avec un Keybed). _Attendu :_ chaque note doublée par ses samples.
27. **Styles durs.** ►, TEKNO, puis HARDCORE. _Attendu :_ stab en 3/16 ; un CLIP dans l'insert.
28. **CS-80.** Presser un pad (Poly aftertouch allumé). _Attendu :_ cette note s'éclaircit et vibre ; Shift + strip = ruban.
29. **Vector.** Motion CIRCLE. _Attendu :_ le timbre tourne seul.
30. **SEQ sur la mesure.** Bouton 7. _Attendu :_ s'arrête sur la mesure ; encore avant = annulé.
31. **Envois C et D.** FX 5/6 `GRAINS` 50 %. _Attendu :_ le son part dans les grains du bus C.
32. **Play qui attend.** SEQ 1 `Play` un cran. _Attendu :_ `off>bar`.
33. **Gate après un GEN.** `Gate` 30 → 100 %. _Attendu :_ courts puis tenus.
34. **Moteurs au même niveau.** Changer d'`Engine` sur un accord. _Attendu :_ le volume se recale.
35. **Browse règle GEN.** Charger un BELL. _Attendu :_ `Style` passe sur DOWNTMPO.
36. **CS-80, la pression.** Vangelis Pad, presser un pad. _Attendu :_ seule cette note bouge (avec Poly aftertouch).
37. **CS-80, pages neuves.** RING+TREM Ring 50 %, Tremolo CHORUS.
38. **Terrain.** Size, Rotate. _Attendu :_ rond à riche, balayage.
39. **Shakuhachi.** Shift + strip vers le bas. _Attendu :_ le meri.
40. **Vielle.** Petits coups de pression. _Attendu :_ le chien « crrr ».
41. **Virus, Forest Squelch.** Doubles croches. _Attendu :_ le passe-bande saute à chaque note.
42. **GOA.** Plusieurs GEN. _Attendu :_ parfois Terrain ou un duduk.
43. **Tonalité de scène.** Scène tenue + Scales sur Session, autre tonique ; relancer la scène. _Attendu :_ les lignes transposées au plus court, sans saut d'octave.
44. **ALL 29.** SEQ 2 GEN, encodeur `Engines`. _Attendu :_ `ALL 29`.
45. **Chorus du GEN.** GEN PSYCHILL `Target` SOUND sur un Prophet-5. _Attendu :_ FX 1/6 montre un chorus posé.
46. **Conditions 1:5 à 8:8.** Pas tenu + COND. _Attendu :_ la liste va jusqu'à 8:8.
47. **Boucle libre.** Note, SEQ arrêté, jouer, Shift + Record. _Attendu :_ une boucle de notes de Core (pas des pas de Clip).
48. **SLIDE LOCK.** Pas 1 verrou Cutoff bas, pas 2 verrou haut ; pas 1 tenu + encodeur 8 LOCK. _Attendu :_ le filtre glisse du pas 1 au pas 2 ; entend-on un escalier ?
49. **Condition FILL.** Pas tenu + COND FILL, puis Shift + Accent tenu. _Attendu :_ le pas ne joue que pendant le FILL.
50. **Figer les dés.** Pas à 50 %, une passe, Fixed Length tenu + New. _Attendu :_ `BAKE: N steps written` ; la passe entendue devient fixe.
51. **MENTAL.** Shift + New tenu, ►►, pad 1, à 190 bpm. _Attendu :_ stabs serrés en 3/16, au niveau de HARDTEK.
52. **Sous-genre.** Shift + New tenu, page 3, pad JAZZ, trois fois. _Attendu :_ `GEN JAZZ BOSSA > chords`, puis un autre sous-genre ; les accords changent de couleur.
53. **Record en Note.** Ligne vide, horloge en marche : Record, jouer 4 accords, Record. _Attendu :_ la séquence les rejoue seule ; Clip montre les pas ; Undo efface la prise.
54. **Slide écrit.** Son en VOICES LEGATO ; Record, jouer lié deux notes, Record. _Attendu :_ à la relecture, la première glisse vers la seconde.
55. **Motif d'arpège.** SEQ 3 Arp on, Shift + encodeur 7. _Attendu :_ le motif écrit en `x`, `.`, `2`, `3` ; on entend les silences et les notes doublées.
56. **Filtre de couche sur un DX7.** FILTER, dernière page, Model LADDER, puis Cutoff de la page commune. _Attendu :_ `S1 FILTER: LADDER` ; le DX7 se ferme.

## Pièges

- `Engine` sur le moteur déjà en place n'allume pas le son : un autre moteur, ou Browse.
- En MORPH, SON 2 prend effets, octave et niveau de SON 1 ; `Lines` est refusé.
- Un accord plus large que le moteur, joué à la main, perd des notes (MonoPoly 4, Prophet5 5) ; le GEN et MUTATE, eux, réduisent l'accord avant.
- Solina : pas de filtre (`--`), sauf le filtre de couche (LAYER FILTER, Model autre que OFF).
- CZ-101 et DX7 n'ont pas de filtre non plus, mais la page commune y tient leur équivalent. CZ-101 : Cutoff et Env Amt = l'ouverture et le mouvement de la DCW, Attack à Release = l'enveloppe de volume (DCA) à huit pas ; Reso reste `--`, et Release aussi quand le son n'a pas de pas SUS. DX7 : Cutoff = le niveau des modulateurs (la brillance), Reso = le feedback, Attack à Release = les porteuses ; Env Amt reste `--`.
- Moteurs à qui il manque un temps de l'enveloppe de volume : CANOPÉE l'ajoute, sur AMP et sur la page AMP ENV derrière. Attack et Sustain sur Tine EP, Wurli EP, Piano, Pluck et Mallet ; Attack et Release sur Organ ; Decay et Sustain sur Drones, Solina et Speak ; Sustain sur Farfisa ; Decay sur Winds. À l'ouverture d'un son, ils ne font rien : Attack 0, Sustain 100 %, Release 0. Sustain est le niveau où la note retombe, dans le temps de Decay, celui du moteur quand il en a un : à 100 %, Decay n'ajoute rien. Sur Winds, Decay fait partir chaque souffle plus fort que Sustain (son souffle), puis y retomber ; avec Sustain à fond, il ne fait rien. La Solina a une seule enveloppe pour toutes ses touches, comme son Crescendo. GEN et MUTATE ne touchent jamais à ce qui est ajouté.
- La pression « par note » est la même pour toutes les notes sans l'option Poly aftertouch.
- Record écrit dans la séquence, en Note aussi (20/12) ; la boucle libre est sur Shift + Record.
- Les plucks du JP-8000 tirés avec Natives peuvent sortir muets ; GEN retire un son muet au bout de 3 s.
- 10 niveaux d'Undo.

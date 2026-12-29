# RACINE — la basse

**Ce que c'est.** Une basse monophonique en deux étages : un **SUB** (sinus sous la coupure X-Over) et un **CORPS** (le moteur d'une « famille »). Deux sons, **A et B**, dosés par la strip. Séquenceur de 128 pas au plus, 55 styles de GEN en 7 pages, pads de jeu sur la ligne et le son ; elle suit les accords de CANOPÉE. **Dans tes genres** : la basse roulante psy et forest, l'acide (ACID = une 303), la techno ; SPORE est sa jumelle « lead » au même moteur.

**61 familles du corps** : SUB 808, ACID, MOOG, REESE, FM, TAURUS, PLONK, MANGROVE, SAW, SQUARE, TRI, SYNC, SUPERSAW, PPG, SINE, BASIC ; CZ PD, EASEL, X-MOD, MS-20, SEM, ODYSSEY, PRO-ONE, SH-101, MONOPOLY, 2600, BASIMIL, SUBHARM, DPO, NEURO, BASS GTR ; VIRUS, WASP, KICKBASS ; PULSAR, POLIVOKS, KOBOL, XPANDER, MORSING ; ONDE (le moteur d'ATELIER ; un son neuf part sur les formes pures d'ANALOG) ; SYRINX (la basse qui parle : `Wire`, `Peak Gap`), TX81Z (FM à quatre opérateurs, huit ondes), SID (la puce du C64), OSCAR (deux filtres écartés : `Separat`) ; DEVIL (la 303 poussée : `Overdrv`, `Muffler`, `HiReso`), MONOMACH (`Model` : onze machines), MOTHER32, SUB 37 (`MultiDrv`, `Slope`), MBRUTE (`Brute` hurle après les trois quarts) ; MACRO (Plaits, dix modèles sur `Model`), LOQUEL (VOSIM, sommation, phase : `Algo`), MANIS (scies et modes repliés, écrasés : `Bash`), CURSUS (un spectre qu'on déplace en bloc : Center, Width) ; TRAVELER (Korg 700S : `HiPass` suit Cutoff et ne laisse qu'une bande, `Bend` glisse dans la note, ondes CHORUS I et II au bout de Wave), CS-30 (deux filtres côte à côte : `Route`, `Gap`, et `Env 2` qui ferme l'un pendant que l'autre s'ouvre) ; BUZZER (l'enveloppe de la puce YM2149 jouée comme une onde : `Gate`, `Sync`, `Square` l'intervalle du carré), FM DAC (la YM2612 : `Index`, et `DAC`, le grain qui monte quand la note meurt), RASP (la POKEY : `Shape`, `Cycle`, `HiPass`), CHAIN (l'onde pliée du VAST : `Algo`, `Drive`, `Env>Drv`), 1 BIT (un fil levé ou baissé : `Width`, `Mode`) ; TB-303 (une 303 refaite d'après son circuit, à côté d'ACID qui ne change pas : `Model` REAL est la machine, LONG tient ses notes et prend un Decay jusqu'à 12 s, DEEP ouvre plus bas et garde le grave, WILD est poussée dans une pédale et ses accents s'empilent) ; TAURUS fait aussi le Minitaur (`Minitaur`). **26 filtres** : 303, LADDER, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, HP 24, BANDPASS, BELGRAD, SCREAM, SYNTHI, LP 12, LP 24, HP 12, BP 12, NOTCH, COMB+, COMB-, VOWEL, MORPH (ACID, MOOG, TAURUS, SH-101 gardent leur filtre, SYRINX, SID, OSCAR, TRAVELER, CS-30 et TB-303 aussi ; XPANDER a ses 15 modes).

**Au départ** : vide, les pads jouent MANGROVE ; `EMPTY Brws=PATCH` / `Shift+New=GEN`.

## À la souris

- Ouvrez **SOUNDS** ou cliquez sur le nom du son A ou B. Déplacez le curseur entre les deux. **SOURCE > TWO SOUNDS** règle leur mélange. Dans **SETUP > SOUND**, copiez ou échangez les sons. Vous pouvez charger une onde WAV pour ONDE.
- **STEPS** montre les pas, **LINE** la hauteur des notes et **DUO** deux séquences. Cliquez pour écrire ou effacer une note. La molette suit la gamme. Choisissez **SLIDE** ou **TIE** à gauche puis cliquez sur le pas. Un clic droit ouvre ses réglages.
- Dans **FILTER**, si **Goes Through** est proposé, choisissez LIST pour entendre les 26 filtres. Comparez LP 12 et LP 24 à la même coupure. Tirez la courbe de côté pour régler Cutoff, vers le haut pour la résonance. Sous **ENVELOPE**, montez Amount et raccourcissez Decay pour éclaircir le début de la note. **Its Stages** sur FULL donne accès à Attack, Decay et Sustain.
- **AMP > ENVELOPE** règle le volume. Allongez Attack pour adoucir le début et Release pour prolonger la fin. **To Volume** règle l’effet de la vélocité.
- Dans **AMP > DRIVE + FOLD**, choisissez Type et Place pour DRIVE et pour FOLD. PRE agit avant le filtre, POST après. Montez Drive, puis Amount dans FOLD. Symmetry change le timbre. Dans **FX > INSERTS**, choisissez Family, Effect, Place et Mix pour chacun des deux inserts. **MOD** règle le mouvement et **SEQ** les notes, GEN et l’arpège.

**Les huit grands boutons**. De gauche à droite au départ, Cutoff, Resonance, Filter Envelope, Filter Decay, Accent Force, Drive, Sub, Glide.

## Les boutons

**Note** : 64 pads = clavier dans la gamme (frapper fort = accent ; pression = `Press To`). Rangée du bas : 1 LATCH, 2 FILL (tenu), 3 SEQ, 4 TRANSP, 5 DUO (B a sa ligne), 6 ANCHOR, 7 LEGATO, 8 ROLL. Encodeurs : Cutoff, Reso, Env Amt, `F Decay`, Accent, Drive, Sub Lvl, Glide du son édité. Strip = dose A↔B (elle reste ; reprise douce) ; Shift + strip = bend ; **pas tenu + strip = verrou de bend** (voir plus bas). **Record** (horloge en marche) écrit dans le motif, avec la vélocité du pad et la durée d'une note courte. In / Out = éditer A / B ; Shift + In / Out = copier B→A / A→B (avec un invité collé : les invités). Repeat tenu = ROLL (Shift en lâchant = il reste).

**Clip** : rangées 8-5 = 32 pas par page (◄ ► = page, jusqu'à 128 pas) (rouge grave, ambre octave de la tonique, jaune au-dessus) ; rangées 4-1 = clavier de la note ; encodeurs sans pas tenu = la note des 8 pas de la rangée (Shift = octave) ; Record arrêté = saisie pas à pas (Delete = silence, Duplicate = liaison).

**Track = PATTERNS** : colonnes 1-4 = transposer la ligne ; colonnes 5-8 : rangées 8-7 = styles (◄ ► = 7 pages ; tap = ligne neuve ; Duplicate + pad = MUTATE vers ce style), rangée 6 = ÉNERGIE (ROOT, LIGHT, FULL, BUSY), rangée 5 = boucles tenues (1/4 … 1/32), rangée 4 = HALF, DOUBLE, REVERSE, HOLES (Shift = verrouillé), rangée 3 = 4 variations rangées, rangées 2-1 = les patterns (Delete / Duplicate + pad = vider / copier). Rangée du bas : STOP, COPY, T-LATCH, SYNC, SEQ.

**Device**

| Onglet / page           | Encodeurs 1 à 8                                                                                            |
| ----------------------- | ---------------------------------------------------------------------------------------------------------- |
| SOURCE 1/8              | Family, Tone 1, Tone 2, Octave, Tune, Snap, PhaseRst, Glide                                                |
| SOURCE 2/8 SUB          | Sub Wave, Sub Oct, SubGlide, Sub Lvl, X-Over, Body Lvl, Level, Output (RAW / SAFE)                         |
| SOURCE 3/8 SUB+         | Shape, Sub -2, SubDrive, SubPtch, P.Time, Click, Sub Atk, Sub Dec                                         |
| SOURCE 4/8 NATIVE       | 1-6 propres à la famille ; 7 Layer (MORPH / STACK) ; 8 Sub Key (NOTE / ROOT)                               |
| SOURCE 5/8 FM           | FM From, FM Amt, FM Tone, `RATIO`, `NORM`, `F.FM`, `P.ENV`, `P.TIME`                                       |
| SOURCE 6/8 TABLE        | NEURO : TableSrc (FACTORY, USER 1-8), File, Cycle                                                          |
| SOURCE 7/8 MATRIX       | XPANDER : la matrice complète                                                                              |
| SOURCE 8/8 X-MOD        | X-Mod (OFF / AM / RING / SYNC), X Amt, X Ratio                                                             |
| FILTER 1/2              | Filter, Cutoff, Reso, Env Amt, `F Decay`, Key Trk, F Attack, F Sustn                                       |
| FILTER 2/2 FOLD         | Le pli (Fold, Symm, Place, Fld Env, Fld Vel, FoldType), puis Envelope et OwnFilt ; MUTATE n'y touche jamais                                    |
| AMP 1/4                 | Attack, A Decay, Sustain, Release, Vel>Acc, Accent, Drive, `DrvType` (courbe et place)                     |
| AMP 2/4 à 4/4           | FILTER ENV (F Attack, Decay, F Sustain, Env Amt, `Vel>Vol`) ; PITCH+SUB ENV (P.ENV, P.TIME, hauteur et volume du sub) ; MOD ENV (les enveloppes de la famille, si elle en a) |
| FX 1/5                  | OwnEcho, EchoTim, EchoFbk, Glue, Duck, DuckRel (7-8 vides)                                     |
| FX 2/5, 3/5             | INSERT, INSERT 2                                                                                           |
| FX 4/5 DYN              | GLUE ou duck ; vue SENDS : les 4 envois (`GRAINS`, `SHIMMER` compris)                                       |
| FX 5/5 REVERB/ECHO/DUCK | `REVERB`, `ECHO`, duck ; Device = CORE BUSES                                                               |
| MOD page 1              | Rate, Sync, Wave, Dest, Depth, Retrig, Press, Press To                                                     |
| MOD CV IN/OUT           | CV IN, CV OUT                                                                                              |
| MOD LFO+                | Fade, Phase, Invert, One, Dest 2, Depth 2, `FAST` (le LFO ×4 : jusqu'à la FM audio)                        |
| SEQ 1/7                 | Length, Gate, Roll, Roll Fig, Transp, Kick (AVOID / WITH), Follow, Fill                                    |
| SEQ 2/7 GEN             | Style, Density, Accents, Slides, Range, Swing, Target, Mutate ; rangée 8 = KEEP SOUND A / B / LINE         |
| SEQ 3/7 ENV             | L'enveloppe de chacun des 8 pas (-100 court … +100 long)                                                   |
| SEQ 4/7 CHAIN           | DUO, Next, Times, B Len, `Chords` (OFF / ROOT / TONES / PEDAL / STYLE), From, Heard, Chain (NOTES / SCENE) |
| SEQ 5/7 CLIP, 6/7 STEP  | PAGE, LEN, REST, TIE, OCT ; les attributs du pas tenu                                                      |
| SEQ 7/7 ARP             | Arp, Mode (Up, Down, UpDown, Random, Played), Rate (1/4 à 1/32T), Gate, Octaves (1-3), Hold, Pattern       |
| MACHINE                 | Master, A<>B, Morph, Rate, Priority, Legato, AutoStor, RackNRG                                             |
| +SOUND                  | Cutoff, Reso, Env Amt, `F Decay`, Accent, Drive, Sub Lvl, Glide                                            |

**+SOUND, les pads** : rangée 8 = WOBBLE tenu (1/2 … 1/32, la pression = profondeur) ; rangée 7 = coups tenus SUB ONLY, BODY ONLY, OPEN, CLOSE, DRIVE, OCT +, GLIDE, ECHO (Shift = verrouillé) ; rangée 6 = filtres (7 FAM INIT, 8 PH RESET ; Shift = 8 de plus ; Select tenu = ces noms à l'écran ; FAM INIT écrit `FAM INIT A: …`) ; rangée 5 = A↔B en 8 crans ; rangées 4-1 = clavier. Ici New / Shift + New = le son seul, **tout de suite**.

**FM** (SOURCE 5/8) : le corps (jamais le SUB) modulé par le son d'une autre machine (FM From : FORET, CANOPEE… VOX IN), sans câble. FM Amt = profondeur, FM Tone = passe-bas du modulant, **RATIO** et **NORM** = rapport et niveau gardé, **F.FM** = la FM dans le filtre (303, LADDER), **P.ENV / P.TIME** = chute de hauteur à l'attaque. Tous verrouillables par pas. SUB 808, TAURUS, PLONK, BASIMIL, BASS GTR : `no FM`. FM From allumé = pas de FREEZE.

**XPANDER, SOURCE 7/8** : encodeur 1 View (MATRIX, LFO, ENV, RAMP), 2 la case / le LFO / l'enveloppe / la rampe ; MATRIX : 3 Source, 4 Dest, 5 Amount ; LFO : Shape, Rate, Delay, Sync (FREE, KEY, TEMPO, TMP+KEY) ; ENV : Delay, Attack, Decay, Sustain, Release. GEN SOUND en tire une.

**NEURO, tes wavetables** : WAV dans Documents/PushRack/Wavetables (ou les 12 tables d'usine, Growl, Acid Sweep…), SOURCE 6/8.

**X-MOD** (SOURCE 8/8) : le corps (oscillateur 1) croisé avec un 2e oscillateur calé sur la note. **AM** : le corps tremble au rapport (x1/4 = trémolo rapide ; x2 = bandes latérales) ; **RING** : à 100 % la fondamentale disparaît (métal, cloche ; x1 / x2 / x3 restent dans la gamme) ; **SYNC** : une scie synchronisée, rapport x1 à x8 continu, à tourner pendant que ça joue (le hurlement des basses psy). Pas tenu + encodeur = verrou ; MOD, LIVE et automation sur X Amt et X Ratio. Pas pour ACID, MOOG, SH-101, TAURUS ni ONDE (l'écran le dit). Le GEN en tire rarement (≈ 5 % des sons, psy / techno / mental, dosé léger).

**ARP** (SEQ 7/7) : Arp allumé, les touches tenues en Note jouent l'arpège sur l'horloge et le swing de Core (horloge arrêtée : il tourne seul au tempo de Core). Record armé enregistre les touches, pas les notes de l'arpège.

**Verrou de bend** : pas tenu + strip (sans Shift) = la position du doigt donne la valeur, en demi-tons entiers sur la plage. Tant que le pas est tenu, la page **BEND** est à l'écran : encodeur 1 BEND (±12 ; Shift = 1/8 de demi-ton), 2 RANGE (±2 à ±12, la course du doigt), 3 SHAPE (FIXED tenu sur le pas, GLIDE de la note vers la valeur, RETURN de la valeur vers la note), 4 TIME (1/16 à 1 pas). Pas tenu + Fixed Length + encodeur 1-4 = sa condition ; pas tenu + Delete + strip ou encodeur = verrou enlevé. La note du pas monte ou descend, le pas suivant revient à sa note.

**SEND d'ATELIER** : choisissez A ou B à côté de SEND. Ce son passe en famille ONDE. Avec ALL, la cible est le son ONDE ou, à défaut, le son édité. Le transfert est partiel. La basse garde son filtre, son enveloppe, son glide et son niveau ; TONE 1 / 2 reviennent au milieu.

**55 styles** (Shift + New tenu, ◄ ►) : 1 ROLLING, ACID, OFFBEAT, DUB, FUNK, TECHNO, REESE, TRAP ; 2 FULL-ON, GOA, DARKPSY, FOREST, HI-TECH, PSYCHILL, DOWNTMPO, AMBIENT ; 3 TEKNO, HARDTEK, TRIBACID, HARDTECH, HARDCORE, KICKBASS, HARDSTYL, EBM ; 4 MINIMAL, HOUSE, GARAGE, ELECTRO, SYNTH, DISCO, WALKING, GALLOP ; 5 DNB, BREAKS, DUBSTEP, RUMBLE, FREE, DRILL, PHONK, REGGAE ; 6 AMAPIANO, AFROHOUSE, GQOM, BOUNCE, UKFUNKY, BAILE, JERSEY, KWAITO ; 7 **MENTAL**, **ACIDCORE** (la 303 imposée, drive avant le filtre), **BOOMBAP**, **SWING** (walking sur les quatre temps), **TRANCE**, **CLASSIC** (basse continue, pédale ou basse d'Alberti), **LATIN** (tumbao : la fondamentale de la mesure suivante jouée en avance sur le 4). Chaque style tire une figure parmi huit, et la deuxième moitié de la dernière mesure d'une phrase en joue une autre : deux GEN du même style ne se ressemblent plus. **WALKING et SWING** : approches chromatiques sur le temps 2 et dans le triolet avant le temps, saut d'octave en triolet, notes mortes sur le « et » swingué, 2-feel une ligne sur trois ; les approches visent l'accord suivant de CANOPÉE. **SWING + Kick WITH** (SEQ 1/7, encodeur 6) = electro swing : une note sur chaque kick, le « et » swingué à l'octave. Shift + New qui ne tire qu'une ligne recale le niveau (même cible que le GEN du son, la basse sous le kick). GEN ACID donne une 303 trois fois sur quatre. TEKNO joue son 3/16, HARDTECH gronde sous le kick, FOREST a des trous et des triples croches. Le GEN d'une ligne sur le kick règle seul le duck (FX 4/5, SC Depth 0,8). GEN écrit en gammes de cinq notes quand le style le veut.

**`Vel>Vol`** (AMP 2/4 FILTER ENV, encodeur 5 ; **AMP > ENVELOPE > To Volume** à la souris) : ce que la force de la note fait à son niveau. 0 % = rien (les sessions d'avant la 1.6, et ACID, DEVIL, TB-303, dont l'accent suffit) ; **35 %** sur un son neuf : une note fantôme à −5,6 dB, un accent à +2,2 dB, une note ordinaire ne bouge pas. Sur SINE, TRI, FM, MANGROVE, EASEL, PPG, PULSAR et FM DAC la force ouvre aussi le timbre (`Tone 1` ou `Tone 2`) ; sur BUZZER, le filtre. Se verrouille par pas comme les autres.

**La longueur d'une ligne neuve** : dans un pattern vide, Shift + New écrit **deux mesures**, quatre en DUB, REESE, WALKING, AMBIENT, PSYCHILL et DOWNTMPO. Une longueur choisie à la main avant est gardée ; une ligne écrite garde la sienne ; la ligne B d'un DUO prend celle de A. Quatre GEN de suite ne donnent jamais le même rythme quand le style en a d'autres, et un MUTATE de 40 % ou plus déplace au moins une attaque de la ligne de départ (deux MUTATE de suite peuvent tomber sur le même rythme).

**Sur de petites enceintes** : un GEN dont la basse n'a presque rien au-dessus de 200 Hz se corrige pendant ses premières secondes, par petits pas : `Sub Lvl` descend au profit du corps, Cutoff et Drive s'ouvrent, et `Tone 1` ou `Tone 2` sur les sources sans harmoniques (SINE, TRI, FM…). Le niveau et le grave restent. Pas en DUB, REGGAE et AMAPIANO, qui sont faits de sub. Toucher un de ces réglages arrête l'aide.

**La mesure du rack** (21/12) : un GEN écrit dans la mesure de Core (12 pas par mesure en 3/4 et 6/8, 24 en 12/8), en gardant le nombre de mesures de la ligne. La ligne est dessinée en 4/4 puis posée par rôle : **3/4** garde les temps 1, 2 et la levée de fin de mesure ; une walking marche sur 1, 2, 3. **6/8, 12/8** : les styles roulants (ROLLING, ACID, TECHNO, GALLOP, RUMBLE, FULL-ON, DARKPSY, HI-TECH, GOA, FOREST, TRIBACID, MENTAL, ACIDCORE) roulent kick - basse - basse sur les croches de triolet ; `Density` règle combien de croches jouent, et la basse évite le kick si Kick = AVOID. La ligne B d'un DUO ne roule pas. MUTATE garde la ligne dans la mesure. Une ligne qui existe garde sa longueur ; quand la mesure change en jouant, la ligne repart du pas 1 sur cette barre. Un pattern vidé fait une mesure. Les temps de la mesure sont marqués sur les pads.

**Le nom de la note d'un pas** (pas tenu, colonnes, touche allumée) compte le demi-ton d'approche que le GEN écrit dans les lignes qui marchent (21/12) : l'écran nomme la note qu'on entend, plus sa voisine de la gamme.

**Browse** : 13 pages ; boutons de scène 1-8 = SUB, ANALOG, ACID / PSY, DIGITAL, HEAVY, PLUCK / POP, WAVES / FILTERS, MONOSYNTHS ; Shift + scène 1-5 = DRUM BASS, MORE / PSY, HARD / CLUB, puis Morsing et les `? DICE` (pages 12-13). `Acid Sqk` = MENTAL, `Acid Sq` = ACIDCORE. Charger = le son ; Shift au chargement = le son et sa ligne. **User** = les deux sons et le pattern.

**Gestes propres**

| Geste                                   | Effet                                                 |
| --------------------------------------- | ----------------------------------------------------- |
| Shift + New tenu + rangée 2             | MUTATE : ALL, NOTES, RHYTHM, ACC/SLIDE, FILL, OCTAVES |
| Shift + New tenu + pad d'un autre style | La ligne **et** le son (`GEN DARKPSY>P2 +SND Undo`)                 |
| Accent / Accent + pas tenu              | Tout accentué / accent du pas                         |
| Delete + Accent                         | Tous les accents du pattern enlevés (Undo)            |
| Quantize                                | Micro-décalages à zéro                                |
| Pas tenu + encodeur 8 SLIDE             | off / ON / LOCK / ON+LOCK                             |
| Pas tenu + Shift + encodeur 7           | Forme du ratchet                                      |
| Fixed Length tenu + New                 | Figer les dés (BAKE, `BAKE: N steps written`)         |
| Scène tenue + Shift + scène             | Chaîne « ? » entre patterns (`CHAIN A2 x1 ?> A1`)     |

## Nouveau du 09/12 (lot 0812F)

- **GEN SOUND tire la FM selon le genre** : RATIO, F.FM, P.ENV / P.TIME, chacun son dé. Chances (RATIO / F.FM / P.ENV) : chill 3 / 6 / 4 %, club 10 / 20 / 12 %, psy 25 / 35 / 25 %, MENTAL 35 / 60 / 45 %. P.ENV jusqu'à 16 demi-tons, P.TIME 35 ms au plus. MUTATE ne bouge que ce qui est allumé. Un vieux patch ne change pas.
- **XPANDER, LFO FAST** : page MATRIX, vue LFO, **encodeur 7 = FAST** : FREE ×20 (0,4 à 205 Hz), TEMPO = un quart de la division (1/16 → 1/64). Recettes : LFO 1 SINE FAST vers CUTOFF à 60-200 Hz (grain) ; RANDOM FAST TEMPO 1/64 (S&H liquide).
- Dans **MOD > LFO**, vérifiez Rate. Sur le Push, FAST affiche par exemple `400Hz` ou `1/64`.
- **GEN dans une autre scène** (Session, scène tenue + Shift + New) : RACINE écrit la ligne de cette scène en évitant le kick de FORÊT **de cette scène**. Avec la cible du rack NOTES, le son ne change pas.

## Nouveau du 15/12 (lot 1512, verrous)

- **Une condition par verrou** : pas tenu + **Fixed Length** + encodeur d'un réglage verrouillé = la condition de ce verrou (la liste de COND, le même compteur de passes ; « - » = toujours). Fixed Length + VEL / RATCH (encodeurs des attributs) fait de la vélocité / du ratchet du pas un verrou à condition (le pas revient à son défaut ; revenir à « - » le lui rend). Ligne 4 : la condition sous l'encodeur (« 1:2 », « x4 2:2 ») ; le pad clignote. BAKE (Fixed Length + New) fige les dés des verrous. Un réglage sans verrou : « no lock (turn first) ». (Depuis le 14/12 ; rappel.)

## Parcours d'essai

Prérequis : Play en marche ; FORÊT avec un kick pour les étapes 4 et 16.

1. **État vide.** _Attendu :_ `EMPTY…`, les pads jouent MANGROVE.
2. **Générer.** Shift + New plusieurs fois. _Attendu :_ une ligne différente à chaque fois, dans la gamme ; SEQ l'arrête.
3. **Styles.** Track, pad ACID, ► (page clubs) DISCO, DUBSTEP, ◄ FREE. _Attendu :_ slides et accents ; croches à l'octave ; le pad courant blanc.
4. **Avec ou contre le kick.** SEQ 1/7 `Kick` AVOID puis WITH, Shift + New. _Attendu :_ pas de note sur les kicks, puis dessus.
5. **Varier.** New ×3, puis Delete + New. _Attendu :_ retour exact.
6. **Choisir un son.** SOURCE 1/8 ACID, +SOUND FAM INIT, FILTER Cutoff 3.5, Reso 7.5, Env Amt 6.5. _Attendu :_ couinement de 303.
7. **Le SUB.** SOURCE 2/8 `Sub Lvl`, puis `X-Over`. _Attendu :_ le grave pur monte ; le corps s'amincit.
8. **SUB+ 808.** SUB 808, `SubPtch` +12, `Sub Dec` 60 %. _Attendu :_ un boom qui chute.
9. **Deux sons.** Out, REESE, FAM INIT, glisser la strip. _Attendu :_ fondu A↔B, `A70 B30`.
10. **STACK.** SOURCE 4/8 encodeur 7 STACK. _Attendu :_ les deux corps ensemble.
11. **Sub fixe.** Encodeur 8 ROOT. _Attendu :_ le grave reste sur la tonique.
12. **Réglages propres.** MOOG, SOURCE 4/8 encodeurs 1-6. _Attendu :_ formes des 3 oscillateurs, bruit.
13. **Filtres.** LADDER, MS-20, POLIVOKS, FORMANT. _Attendu :_ un caractère chacun.
14. **Jeu.** LEGATO, une touche sur l'autre = glissé ; Repeat = rafale.
15. **LFO.** MOD (page 1) Sync, 1/8, CUTOFF, 85 %, Retrig NOTE. _Attendu :_ wobble à la croche.
16. **Duck et écho.** FX 1/5 `SC Depth` vers 7 ; `Echo Snd`. _Attendu :_ la basse baisse au kick ; échos du corps seul.
17. **Insert.** Add Effect, encodeur 1, encodeur 2.
18. **Pas.** PROB, RATCH, SLIDE ; verrou de Cutoff ; SEQ 3/7 ENV -100 / +100.
19. **Énergie.** Track rangée 6 ROOT, LIGHT, BUSY, FULL. _Attendu :_ la ligne dépouillée … chargée.
20. **Boucles.** Rangée 5 1/4, 1/16, 1/32 ; rangée 4 HALF, DOUBLE, REVERSE, HOLES.
21. **Variations gardées.** Rangée 3 pad 1, New, pad 2 ; alterner. _Attendu :_ sur la mesure.
22. **Wobble.** +SOUND rangée 8, pad 1/8 tenu, presser. _Attendu :_ plus profond avec la pression.
23. **Coups de main.** Rangée 7, chacun ; Shift + ECHO puis tap.
24. **Dés du son.** +SOUND : Shift + New, New ×2, Undo. _Attendu :_ son neuf, la ligne ne change pas.
25. **DUO.** Bouton 5, écrire une ligne pour B. _Attendu :_ deux lignes ; la strip fait la balance.
26. **Suivre les accords.** SEQ 4/7 `Chords` ROOT avec CANOPÉE. _Attendu :_ la ligne suit l'accord ; encodeur 7 l'affiche.
27. **Scènes.** Ranger la 1 ; scène 2 autre son ; Morph 2 bar. _Attendu :_ le son glisse sur 2 mesures.
28. **Browse.** HEAVY, `Wobble`, Shift au chargement. _Attendu :_ son et ligne.
29. **CAPTURE.** Record éteint, SEQ arrêté, jouer, Shift + Record. _Attendu :_ `CAPTURE: n notes written`.
30. **Sens de lecture.** Double tenu + bouton 3. _Attendu :_ `DIRECTION: PENDULUM`.
31. **Chaîne « ? ».** 1→2, puis 2 tenue + Shift + 3. _Attendu :_ après 2, au hasard 1 ou 3.
32. **Turing invité.** MOD CV IN, pad 1, Cutoff. _Attendu :_ le filtre suit le Turing ; un câble reprend la main.
33. **Pages de styles.** ► ×2, pad 1 (TEKNO). _Attendu :_ `STYLES 3/7 …`, drive STACK.
34. **VIRUS.** Punch, Detune. _Attendu :_ attaque qui claque, plus épaisse.
35. **KICKBASS.** Tone 2 (Rumble). _Attendu :_ kick accordé, grondement entre les notes.
36. **Drive dur.** ACID, AMP Drive 70 %, `DrvType` cran par cran. _Attendu :_ `HARD>F` crie dans le filtre de la 303 (au niveau de SOFT), `F>HARD` crache après ; `SOFT>F` = `F>SOFT`.
37. **Son et style.** Browse HARD / CLUB, TEKNO, Shift + New. _Attendu :_ `GEN style: TEKNO`.
38. **FAMILY au même volume.** Changer de famille, attendre 2 s. _Attendu :_ le volume se recale.
39. **Sans claquer.** Filtre et DUO en jouant. _Attendu :_ aucun claquement.
40. **Chain.** SEQ 4/7 Chain SCENE. _Attendu :_ le son change avec le pattern.
41. **PULSAR.** Env>Fmt, Env Amt. _Attendu :_ chaque note « parle ».
42. **XPANDER.** Mode LP 4 → BP 2 → HP. _Attendu :_ le grave part (le SUB le rend).
43. **POLIVOKS et KOBOL.** _Attendu :_ POLIVOKS gronde ; KOBOL change à chaque note.
44. **MORSING.** Tone 1 en jouant. _Attendu :_ « oo » vers « ee ».
45. **FM par FORÊT.** FM From FORET, Amt 30 %, Tone bas. _Attendu :_ la basse grésille au rythme ; `BOUNCE: no, FM From is on`.
46. **Ta wavetable.** USER 1, File. _Attendu :_ `U1 …`.
47. **Matrice XPANDER.** Case 1 LFO 1 → CUTOFF +50 %, LFO TEMPO 1/4. _Attendu :_ le filtre pulse à la noire.
48. **XPANDER, GEN SOUND.** _Attendu :_ basses qui bougent, même volume.
49. **Basse qui grogne sur le kick.** FM From FORET, `RATIO` 2, Amt 30 %, Tone vers 150 Hz. _Attendu :_ seul le kick ouvre le grognement.
50. **Zap de basse.** `P.ENV` +24 à +36, `P.TIME` 20-60 ms. _Attendu :_ un « pew » à chaque note.
51. **Acide hurlante.** ACID, `F.FM` 40-80 %, Reso haute. _Attendu :_ plus sale et plus fort (+3 dB de crête mesurés).
52. **S&H liquide.** LFO S&H, Sync 1/8, LFO+ `FAST`. _Attendu :_ le filtre saute au 1/32.
53. **PEDAL.** SEQ 4/7 `Chords` PEDAL avec CANOPÉE. _Attendu :_ `PEDAL: root held, now Bb` ; la tonique tient sous les accords.
54. **MENTAL.** Page 7, MENTAL, à 190 bpm. _Attendu :_ une 303 qui court entre les kicks, drive avant le filtre.
55. **GEN ACID.** Shift + New tenu + pad ACID quatre fois. _Attendu :_ une 303 au moins trois fois.
56. **XPANDER FAST.** Family XPANDER, MATRIX, LFO 1 → CUTOFF, vue LFO encodeur 7 FAST, Rate en haut. _Attendu :_ `205 Hz` ; un grain sur le filtre (un carré FAST peut grésiller).
57. **FM tirée par le genre.** GEN SOUND en MENTAL ×4, puis en PSYCHILL ×4. _Attendu :_ souvent RATIO, F.FM ou P.ENV allumés en MENTAL, presque jamais en PSYCHILL ; l'attaque est-elle trop « zap » ?
58. **Kick de la scène.** FORÊT : un autre kick en A3. A1 joue ; Session, A3 tenue + Shift + New, `Kick` AVOID. Lancer A3. _Attendu :_ la basse évite le kick de A3.
59. **Verrou de bend.** Clip, pas 5 tenu, doigt en haut de la strip. _Attendu :_ page BEND ; à la relecture, la note du pas 5 monte, le pas 6 revient.
60. **X-MOD SYNC.** SOURCE 8/8, X-Mod SYNC, tourner X Ratio en jouant. _Attendu :_ le hurlement qui balaye.
61. **Arpège.** SEQ 7/7 Arp on, UpDown, 1/16 ; tenir trois touches en Note. _Attendu :_ l'arpège sur l'horloge de Core.
62. **LATIN.** Page 7, LATIN. _Attendu :_ la fondamentale suivante anticipée sur le 4.

## Pièges

- Browse = le son seul ; Shift au chargement pour la ligne.
- Delete + New ramène la ligne, pas un son tiré par GEN SOUND : Undo pour le son.
- Sur ACID, MOOG, TAURUS, SH-101, `Filter` ne fait rien.
- En `Output` SAFE, le sub ne passe ni dans l'insert ni dans les envois.
- FM : au-dessus d'environ 71 % d'Amt le son se replie et devient inharmonique ; à petite dose il reste juste.
- Un vieux patch en `HARD>F` sur ACID, MOOG, SH-101, TAURUS sonne autrement depuis le 08/12 (c'est la correction).
- Un vieux patch à SUB 0 a plus de grave sous 60 Hz depuis le 08/12.
- Une scène qui apporte son son : la note qui sonne garde l'ancien son jusqu'au bout de sa release ; le son de la scène s'entend dès sa première note. Couper sec : Shift + Mute + bouton du haut.

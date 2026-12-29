# ÉPINE — les FX du psy sur 64 pads

**Ce que c'est.** Les sons courts et piquants du psy : zaps, lasers, gouttes d'acide, bulles, chutes, montées, impacts, arrêts de bande, babil d'extraterrestre, sirènes, voix hachées, et les vrais moteurs des autres machines. **64 pads = 64 sons** : une rangée = un **rôle**, chaque pad sa famille (sa couleur), la hauteur monte vers la droite. Tout est **généré**. Un pad peut jouer deux sources (couche B) ou une prise d'une autre machine. Séquence de 16 pas (jusqu'à 24 dans la mesure du rack), espace au tempo, 32 patterns, FREEZE, MOD, LIVE, envois A-D. **Dans tes genres** : la ponctuation du full-on et du darkpsy, le babil forest, les gouttes du psychill.

**64 familles** : les 13 d'ÉPINE (ZAP, LASER, ACID, BUBBLE, DROP, RISE, FALL, IMPACT, TAPESTOP, ALIEN, SIREN, GLITCH, VOX) ; 43 empruntées (303, PULSAR, DX FM, FM HOT, VIRUS, WASP, CHAOS, BYTEBEAT, THEREMIN, SYNTHI, RING, MANGROVE, PLONK, EASEL, X-MOD, CZ, NEURO, 808 BOOM ; DPO, BIA, SCREAM, DIVEBOMB, FORMANT, METAL ; SIMMONS, DFAM, SYNCUSS, BLIP, CHIRP, GONG, TAIKO, MORSING ; NOISEFX ; DUBSIREN ; BINAURAL, TANPURA, THUNDER, RAIN, FIRE, BIRDS ; MBIRA, BELLS, GAMELAN) ; SAMPLE ; puis (20/12) sept familles acoustiques : **CLAPS** (clap, snap, shaker, tambourin), **CONGA** (conga, bongo, timbale, cajon), **CLAVE** (clave, wood-block, cloche 808, agogo), **STAB** (cuivres, orchestra hit, cordes, accord house), **BRUSH** (balai frotté, balai tapé, rimshot, cross-stick), **SOFT CYM** (ride, crash doux, cymbale inversée, triangle), **VINYL** (craquements, scratch, spin back, surface de 78 tours). Pour elles, **SHAPE (SOURCE 2/4) choisit le genre** en quatre quarts. La couche B les prend aussi.

**Brancher** : Core la prend sur un canal libre. Prises OUT L / R, TRIG, TRIG IN, MOD / CV. Huit sons à la fois. **Au départ** : vide, `EMPTY  Brws=STYLES` / `Shift+New=GEN`.

## Les boutons

**Note** : tap = le son (fort = plus clair) ; pression = ouvre le son (Press) ; Shift + tap = verrou (GEN, MUTATE, DICE le sautent) ; Delete + tap = vider ; Duplicate + tap + tap = copier. **Pad tenu + Record = SAMPLE** ; **Record seul = REC** de la séquence. Encodeurs : PITCH, SWEEP, LENGTH, SPACE, DRIVE, TONE, SPREAD, LEVEL du dernier pad. Strip = ENERGY. Scènes = 32 patterns. Quant (PAS) : OFF, 1/16, 1/8, 1/4, BAR. L'écran : famille, `R3 C5` (`*` = verrouillé).

**Clip** : une rangée = la ligne de cette rangée, 8 pas par page (◄ ► = la page : 1-8, 9-16… jusqu'à 57-64 ; **Shift + ◄ ►** = la page suit la lecture, une flèche seule la fige). Tap = le dernier pad de la rangée y joue ; tap sur plein = effacé ; Shift + tap = doux ; pas tenu + encodeur 1 / 2 = quel pad / force, **4 = PROB**, 5 = COND, **6 = MICRO**, **7 = RATCH** (x1 à x8), comme FORÊT. Pas tenu sans page Device ouverte : l'écran montre les attributs du pas (Pad, Vel, PROB, COND, MICRO, RATCH).

**MICRO** (21/12) : pas tenu + **encodeur 6** = le coup part en avance ou en retard, 1/24 de pas par cran (Shift = 1/240), un demi-pas au plus de chaque côté. C'est l'unité de GRAINE.

**Verrous** (21/12) : pas tenu avec une page Device du son ouverte (SOURCE, AMPLI…) + un de ses encodeurs = ce réglage verrouillé sur ce pas, pour le pad qu'il joue (`step 5 LOCK …`). Six verrous au plus par pas ; le 7e remplace le plus ancien. 192 pas verrouillés au plus par séquence (`LOCKS: 192 steps locked`). L'écran montre `--` sous un réglage non verrouillé. Le pas verrouillé prend la teinte des verrous ; effacer le pas efface ses verrous et son MICRO. Avant le 21/12, ce geste montrait les attributs du pas : ils se lisent maintenant sans page ouverte.

**Longueur 1 à 64 pas** (21/12) : en Clip, **Fixed Length + ◄ ►** = LEN − / + d'un pas, **Shift** en plus = de 16 (comme FORÊT, ORAGE, RÉCOLTE). L'écran dit `LEN 48  p 2/6` (` F` : la page suit). Les pas au-delà de la longueur sont gardés tant que le patch n'est pas sauvé : raccourcir puis rallonger les retrouve. **Double** = la séquence recopiée à la suite (16 → 32 → 64), avec ses verrous, MICRO, PROB, RATCH et conditions, pour l'allonger puis la varier à la main. **GEN** (Shift + New) sur une séquence de 32 ou 64 pas écrit 2 ou 4 mesures : la 2e et la 4e répondent à la 1re (un coup déplacé, un coup doux ajouté), la dernière finit sur un fill (roulement montant, ratchet ou break sur le dernier temps). **Sur une séquence vide, GEN prend deux mesures (32 pas), quatre dans les styles lents (DUB, PSYCHILL, AMBIENT, DOWNTMPO)** ; une longueur choisie avant est respectée, et une séquence déjà écrite garde la sienne. Le rythme d'un des quatre derniers GEN ne revient pas. Le panneau montre les 16 pas de la page.

**La mesure du rack** : un GEN écrit des mesures de la mesure de Core (12 pas chacune en 3/4 et 6/8, 24 en 12/8, 16 en 4/4) ; une séquence vide où l'on enregistre prend aussi une mesure. Une séquence qui existe garde sa longueur : 16 pas contre un 3/4 tournent en travers des barres. Les temps de la mesure sont en gris sur les pads ; les pas au-delà de la longueur restent éteints.

**Device** (SOURCE, AMPLI, FX, MOD, PAS, MACHINE, +GLOBAL ; FILTRE éteint)

| Onglet / page             | Encodeurs 1 à 8                                                                       |
| ------------------------- | ------------------------------------------------------------------------------------- |
| SOURCE 1/4                | Les huit de Note                                                                      |
| SOURCE 2/4                | Family, SHAPE, RATE, CURVE, RESO, FM, NOISE, CRUSH (renommés selon le moteur)         |
| SOURCE 3/4                | PAN, Lock, **Model** (le filtre à modèle du pad), —, **Burst, Gap, Climb, Accel**     |
| SOURCE 4/4 LAYER B        | B Family (OFF…), B Mix, B Delay, B Trans, B Length, B Tone, B Sweep, B Drive          |
| AMP                       | Length, Choke, Vel>Ton, Press, Curve, Sweep, ENV du filtre, Level                     |
| FX 1/2 ESPACE, 2/2 ENVOIS | Size, Decay, Damp, Width, OwnEcho, EchoTim, EchoFbk ; `REVERB`, `ECHO`, `GRAINS`, `SHIMMER` |
| MOD (3 pages)             | Energy, Nrg>Seq, Nrg>Spc ; CV IN ; CV OUT                                             |
| PAS 1/3                   | Seq, Quant, Rec, Mutes, **Pulses**, **Rotate** (la rangée du pad), —, AutoStor         |
| PAS 2/3 GEN               | Style, —, —, —, —, LIBERTÉ, Target (SOUNDS / SEQ / ALL), Mutate                       |
| PAS 3/3 CHAIN             | Next, Bars                                                                            |
| MACHINE                   | Master, Source, Smp Len                                                               |
| +GLOBAL                   | Décalage des 8 réglages sur les 64 pads (ce que MOD et LIVE bougent le mieux)         |

**Model** (SOURCE 3/4, encodeur 3) : ORIG = le filtre d'avant ; puis les 19 modèles (LADDER, 303, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, HP 24, BANDPASS, BELGRAD, CLEAN 12, CLEAN 24, HP 12, BP 12), posé après le son du pad et sa couche B, fondu en 15 ms. TONE devient sa coupure (60 Hz à 0, 2,2 kHz à 60 %, tout ouvert à 100 %), RESO sa résonance. WASP coûte 15 à 20 % d'un cœur par pad.

**BURST** (25/12, SOURCE 3/4, encodeurs 5-8) : le pad frappe plusieurs fois d'un seul coup. **Burst** = 1 à 16 frappes, **Gap** = l'écart (au tempo), **Climb** = la hauteur qui monte ou descend à chaque frappe, **Accel** = la rafale qui se resserre ou s'étire. 1 = comme avant. GEN et New en donnent à quelques pads ; gardé avec le pad.

**Noms de SOURCE 2/4** : sources de RACINE / SPORE = `Tone 1`, `F.Decay`, `Tone 2`, `Env Amt` ; cris = `Scream`, `CryRate`, `Feedbk` ; tambours = `Ctrl 1`, `X 1`, `Ctrl 2`, `X 2`, `X 3` ; lames = `Hardnes`, `Positn`, `Spread`, `Click`, `Buzz` ; nature = `Density`, `Size`, `Gust` ; **TANPURA** = `Jawari`, `Rate`, `Symp`, `Drift` ; **BINAURAL** = `Beat`, `Pulse`, `Harm` ; SAMPLE = `Start`, `Slices`, `Reverse`.

**Échantillonner** : MACHINE enc. 2 Source (`AUTO` = la dernière machine jouée, `A:RACINE`, ou une des 13), enc. 3 Smp Len (1 à 8 s) ; **pad tenu + Record** = `SAMPLE RACINE > pad 12` (`silent?` si rien). Start, Slices (au tempo), Reverse, PITCH ; un pad SAMPLE à LENGTH 100 % joue sa prise entière. Huit prises au plus. **GEN, MUTATE et DICE laissent les pads SAMPLE.** **Les prises sont rangées dans le patch lui-même** (son dossier de stockage, dans le .vcv) : copier le .vcv suffit.

**Générer** : New tenu + rangée 1 = style, 30 styles en 4 pages (◄ ►) : 1 PSY, FOREST, DARKPSY, PSYCHILL, DUB, TEKNO, FULL-ON, GOA ; 2 HI-TECH, AMBIENT, DOWNTMPO, INDUS, MENTAL, ACIDCORE, TECHNO, TRIBE ; 3 HARDCORE, PROG, FREE, FUNK, DNB, JAZZ, HOUSE, DISCO ; 4 SWING, CLASSIC, LATIN, AFRO, BREAKS, TRANCE. Les familles acoustiques sortent dans FUNK, JAZZ, SWING, HOUSE, DISCO, CLASSIC, LATIN, AFRO (VINYL et BRUSH dans DOWNTMPO, VINYL et CLAPS dans DNB), jamais dans les styles psy / techno ; HOUSE, DISCO, SWING, CLASSIC, LATIN, AFRO ont quatre grilles de séquence chacun ; Shift + New = GEN ; New = MUTATE ; pad tenu + New = MUTATE du pad ; pad tenu + Shift + New = DICE du pad ; Delete + New = l'ancre. Rôles des rangées : IMPACTS (toujours rangée 1), LASERS, SQUELCH, BUBBLES, VOICES, RISE/FALL, PERCS, TEXTURES. GEN pose des couches B sur un à deux pads sur cinq. **Browse** = les 12 styles (un GEN), puis les patterns.

## Nouveau du 09/12 (lot 0812F)

- **Conditions** (vue Clip) : **pas tenu + encodeur 5 = COND**, la liste de FORÊT (A:B 1:2 … 8:8, FILL, PRE, NEI, 1ST, LAST ; NEI = la rangée du dessus). FILL = Shift + Accent tenus, ou le FILL du rack. Un pas conditionnel pulse.
- **Fixed Length tenu + New = figer les dés** : ce que les conditions et probabilités ont décidé à la dernière passe est écrit dans les pas (`BAKE: N steps written` ; `BAKE: play it a pass first` ; `BAKE: no dice on this pass`). Une entrée d'Undo.
- **MENTAL et ACIDCORE** : page 2 des styles (►), pads 5-6 : 303 et ACID en tête, sirènes, métal, bruit, IMPACT, courts et secs.
- **GEN dans une scène qui ne joue pas** : ÉPINE écrit sons et / ou séquence de cette scène (cible du rack), pads SAMPLE gardés. **Duplicate + scène + autre scène** copie vraiment. **PANIC** vide son ESPACE.
- Pas de SLIDE sur ÉPINE. Les verrous de pas existent depuis le 21/12 (voir Clip).

**Crossfader du rack** (Session, Shift + strip ; XL MACROS fader 8) : ÉPINE glisse vers sa scène B ; ses 64 sons changent à mi-course.

## Parcours d'essai

Prérequis : Play.

1. **Vide.** _Attendu :_ `EMPTY  Brws=STYLES`.
2. **GEN.** PSY. _Attendu :_ des couleurs différentes dans une rangée.
3. **Jouer.** Doux, fort, pression.
4. **Régler un pad.**
5. **Verrou et DICE.**
6. **Séquence.**
7. **Quant 1/8.**
8. **ENERGY.**
9. **Styles.** INDUS, AMBIENT.
10. **Espace long.**
11. **Moteurs empruntés.** 303, TAIKO, RAIN. _Attendu :_ `Tone 1`, `Ctrl 1`, `Density`.
12. **Variété.** Shift + New ×3.
13. **Couche B.** SIREN, 60 %, 150 ms, +7.
14. **Couches posées par GEN.**
15. **Échantillonner.** _Attendu :_ `SAMPLE RACINE > pad …`.
16. **Jouer la prise.** Slices ¼, Start, Reverse, PITCH +12.
17. **La prise garde son son.** Shift + New, sauver, rouvrir. _Attendu :_ le pad SAMPLE intact et la même prise (rangée dans le patch).
18. **MUTATE épargne SAMPLE.** New ×3. _Attendu :_ le pad SAMPLE ne bouge pas.
19. **TANPURA.** Family TANPURA. _Attendu :_ `Jawari`, `Rate`, `Symp`, `Drift`.
20. **Record seul.** Record. _Attendu :_ REC de la séquence, `pad+Record=SAMPLE`.
21. **COND.** Clip, pas tenu + encodeur 5 sur 1:4. _Attendu :_ le pas pulse et ne joue qu'une mesure sur quatre.
22. **FILL.** Un pas en FILL, puis Shift + Accent tenus. _Attendu :_ il ne joue que pendant le FILL.
23. **Figer les dés.** Deux pas en 1:2, une passe, Fixed Length tenu + New. _Attendu :_ `BAKE: N steps written`.
24. **MENTAL.** New tenu, ►, pad 5. _Attendu :_ 303, sirènes, métal ; assez différent de TEKNO ?
25. **JAZZ.** New tenu, ►►, pad JAZZ. _Attendu :_ des balais (BRUSH), une ride douce, des congas ; pas de zap.
26. **SHAPE d'une famille acoustique.** Pad CLAPS, SOURCE 2/4 SHAPE de 0 à 100 %. _Attendu :_ clap, snap, shaker, tambourin, un par quart.
27. **PROB et RATCH.** Clip, pas tenu + encodeur 4 à 50 %, encodeur 7 à x3. _Attendu :_ le pas joue une fois sur deux, en trois coups.
28. **Prise de 8 s.** MACHINE Smp Len 8 s, pad tenu + Record, LENGTH 100 %. _Attendu :_ la prise entière.

## Pièges

- Une ÉPINE neuve est muette : un GEN d'abord.
- Niveaux réglés aux crêtes : BIRDS et THUNDER semblent plus forts.
- Couleurs proches pour des familles voisines sur le Push 1.
- Le filtre de chaque son est dans SOURCE 2/4 (RESO) et Note (TONE) ; avec un Model, TONE devient sa coupure.
- Record seul = REC ; tenir un pad avant Record pour échantillonner.
- Familles lourdes (THUNDER, WASP, MANGROVE, EASEL, RAIN, SCREAM) : plus de processeur.
- La couche B ne se module pas et ne se verrouille pas.

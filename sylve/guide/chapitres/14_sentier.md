# SENTIER — le mode morceau

**Ce que c'est.** Jouer un morceau entier sans tenir les boutons de scène : SENTIER enchaîne les scènes du rack (A1 … D8) avec leurs durées, répétitions et transitions d'ORAGE ; tu restes libre de sauter, tenir ou boucler. Pas de son : il demande les scènes à Core. **Dans tes genres** : le morceau psy de 7 minutes avec son long breakdown, la marée psychill, le set tekno qui enchaîne.

**Le morceau** = une suite de **sections** : une scène, 1 à 64 mesures, x1 à x16, une entrée (`NONE`, CUT, BUILD, `BREAKDWN`, FADE sur 1-16 mesures, avec ou sans courbe d'ENERGY). Fin : STOP, LOOP ou NEXT. TEMPO propre ou RACK. 32 morceaux.

## À la souris

- Dans **SONG**, glissez une scène de **SCENES** sur la ligne du morceau. **+ SECTION** ajoute huit mesures à la fin. Sélectionnez une section puis cliquez sur une scène pour changer ce qu’elle joue.
- Tirez le bord de la section ou tournez la molette pour changer sa durée. Glissez le bloc pour le déplacer. Double-cliquez pour y aller à la prochaine mesure. Dans **SECTION**, réglez l’entrée et la sortie.
- Cliquez sur **PLAY THE SONG**. **HOLD** maintient la section. **PREVIOUS** et **NEXT** changent de section. **FROM THE TOP** reprend au début. **LOOP IT** répète le morceau. **RECORD** garde les changements de scène pendant le jeu. Dans **SET**, cliquez sur un des 32 morceaux pour le voir. Double-cliquez pour le lancer après la section en cours.

**Les huit grands boutons**. De gauche à droite au départ, Scene, Bars, Repeats, Coming In, Over, Takes Out, Drum Fill, Chance.

## Les boutons

**Note** : 64 pads = sections (couleur = page de la scène ; celle qui joue pulse, la suivante clignote, l'éditée est claire ; le pad après la dernière en ajoute une). Tap = y aller à la mesure (ou par sa transition si elle tient dans la section qui joue ; une section déjà demandée est remplacée) ; Shift + tap = tout de suite ; **Select + section ou section tenue 0,4 s = l'éditer sans y aller**. Section tenue + encodeurs : 1 SCENE, 2 BARS (par sauts), 3 REPEAT, 4 TRANSIT, 5 OVER, 6 CURVE, 7 END, 8 TEMPO. Delete + pad / Duplicate + pad + pad. Boutons de scène = les 8 morceaux de la page (Octave = pages A-D ; tap pendant un autre = après la section en cours ; Delete / Duplicate).

Rangée du bas : PLAY (encore = HOLD ; **Shift = PLAY SEL**, depuis la section éditée), < SEC / SEC > (sur le morceau qui joue ; **à l'arrêt : la section éditée**), LOOP, REC (**Record aussi** : les scènes lancées à la main s'ajoutent), INSERT, CLEAR (**Delete + CLEAR** ; seul, il ne vide plus), RESTART (**Shift = TOP NOW**).

**Device** : SECTION 1/3 (comme section tenue) ; SECTION 2/3 GEN (1 STYLE, 2 Scenes : ALL, A, B, C, D, A-B, C-D ; 3 LENGTH : PLAN, 10, 20, 30 MIN ; 4 Derive ; 5 Tempo : RACK / AUTO (le tempo du genre du rack) / STY (celui du style) ; 8 MUTATE) ; SECTION 3/3 VARY (1 Out : none, KICK, BASS, KICK+BAS ; 2 WHEN ; 3 FILL : off, LAST 1, 2, 4 ; 4 Scene ; 5 BARS ; 6 **JUMP**) ; SONG (End, Tempo, LENGTH, Section, lettre du nom, la lettre).

**Un set qui se renouvelle** (25/12) : SONG, `End` a deux fins de plus : **EVOLVE** (le set reboucle et ses sections sont mutées à chaque tour) et **FRESH** (un set neuf du même style à chaque tour). SONG, encodeur 8 = **Odds**, la chance (10 à 100 %) que la section choisie soit jouée quand le set y arrive ; sinon il passe à la suivante. Un JUMP qui revient au début ne renouvelle rien. GEN ne donne plus la même forme à chaque fois : deux GEN sur trois prennent un à trois détours (fausse descente, drop en deux vagues, break sauté ou doublé, air avant la montée, ouverture courte) ; l'intro reste au début, la sortie à la fin.

**JUMP** (VARY, encodeur 6) : à la fin de la section, retour à la section choisie (`S2: JUMP > S1 x2 at its end`) ; **Shift + encodeur 6** = combien de fois (x1 à x16), puis le morceau continue. C'est la boucle de l'Octatrack : sections 1 2 3 4, JUMP de la 3 vers la 1 x2 = 1 2 3 1 2 3 1 2 3 4.

**Générer.** **Shift + New = un morceau au tempo du rack** ; encodeur 2 (TEMPO) vers le haut = le tempo du style ; Delete sur TEMPO = RACK. New = MUTATE ; Delete + New = retour. 28 styles : TEKNO 175, HARDTEK 180, HARDCORE 190, PSY 138, FULL-ON 146, DARK 150, GOA 148, CHILL 100, AMBIENT 80, DUB 120, TRIBE 175, HRDTECHN 150, FOREST 155, HI-TECH 185, DOWNTMPO 95, PSYCHILL 105, TECHNO 130, MENTAL 170, ACIDCORE 180, CLASSIC, JAZZ, HOUSE, DNB, puis (20/12) **SWING** (forme club de l'electro swing, plus la forme JAZZ), **FUNK** (vamp et refrain, le break au milieu), **DISCO** (long groove, breakdown des cordes, pic doublé), HIPHOP 88 et IDM 120. Le style SWING ou FUNK du rack les trouve. Derive (GEN, encodeur 4) : le GEN fabrique aussi des scènes dérivées (`GEN … +2 scenes derived`) : INTRO et OUTRO sans RACINE, SPORE ni CHANT ; BREAK sans FORÊT, LIANE ni RACINE ; AMBI sans aucune des cinq ; les autres machines y jouent toutes. **Undo** du GEN rend aussi ces scènes : elles redeviennent vides dans chaque machine (l'Undo de la machine rend la sienne), même si le morceau a joué. VARY `Out` BASS coupe RACINE et SPORE. Si un rôle ne laisse aucune machine (BREAK d'un rack FORÊT + RACINE), la scène est un silence et l'écran le dit : `GEN … BREAK is SILENT`.

- Une scène nommée DROP, BREAK, INTRO, BUILD, OUTRO, PEAK, GROOVE ou AMBI (Session : scène tenue + User) joue cette partie ; les synonymes marchent (mots de 3 lettres ou moins en mot entier). Sans noms, BREAK et DROP trouvent quand même leur scène (la plus calme, la plus chaude).
- Un GEN sur PLAN dure au moins 4 minutes au tempo de son style : des passages de plus sur les grooves, les drops et les pics. LENGTH (GEN, encodeur 3) pour plus long.
- Une section ne reprend pas la scène de celle d'avant quand une autre scène va à son rôle ; sinon une montée lâche la basse sur ses 4 dernières mesures. Un BREAK dont la scène a le kick le coupe (VARY `Out`).
- MUTATE change toujours quelque chose, et ramène vers 16 à 32 mesures les sections très longues ou très courtes. GEN ne redonne aucun des quatre derniers morceaux.
- **La mesure du rack** (21/12) : les mesures des sections sont celles de la mesure de Core. LENGTH 10 / 20 / 30 MIN compte des mesures de la mesure (en 3/4, une mesure dure 3 temps : le GEN en écrit plus pour la même durée), et l'horloge du morceau à l'écran aussi.

**La main garde la priorité** : une scène lancée à la main met le morceau en HOLD (PLAY reprend). HOLD, CLEAR ou l'arrêt **reprennent la scène que SENTIER avait demandée** (`SENTIER: scene A3 taken back`). Pendant un morceau, ARRANGE est refusé (et inversement). Le morceau survit au rappel d'un set.

**Sur l’ancienne façade** : prises NEXT, RESET, HOLD ; sorties SECTION, BAR, END, POS, SCENE.

## Nouveau du 09/12 (lot 0812F)

- **Suit le style du rack** : quand tu choisis un style du rack sur Session, SENTIER prend son style le plus proche (`STYLE … (rack)`) et laisse le morceau en place (un chargement de patch ne compte pas).
- Record = REC (le bouton rouge allume REC de la rangée du bas).

## Parcours d'essai

Prérequis : quatre ou cinq scènes remplies (A1 … A5), une nommée DROP.

1. **GEN.** STYLE TEKNO, Shift + New. _Attendu :_ `GEN TEKNO … bars` au tempo du rack ; `GEN TEKNO +3 scenes derived` quand il manquait des scènes et qu'il les a écrites.
2. **Jouer.** PLAY. _Attendu :_ enchaînement ; un BUILD mène au drop.
3. **Sauter.** Tap ; Shift + tap.
4. **Éditer.** Section tenue, BARS 8, TRANSIT FADE.
5. **LOOP.**
6. **La main.** Scène lancée depuis Session. _Attendu :_ HOLD.
7. **REC.** Delete + CLEAR, REC, scènes à la main, REC.
8. **MUTATE.** New ; Delete + New.
9. **Nom.** SONG, encodeurs 5 et 6.
10. **Morceau suivant.** END sur NEXT.
11. **Tempo du style.** GEN HARDCORE, encodeur 2 vers le haut, PLAY. _Attendu :_ 190 ; Delete sur TEMPO = RACK.
12. **HOLD reprend la scène.** _Attendu :_ `SENTIER: scene … taken back`.
13. **Pas pendant un ARRANGE.** _Attendu :_ `ARRANGE plays (Session: Record)`.
14. **Éditer sans y aller.** Select + section 4. _Attendu :_ elle s'éclaire, rien ne saute.
15. **PLAY SEL.** Horloge arrêtée, section 3 éditée, Shift + PLAY. _Attendu :_ le morceau part de la 3.
16. **TOP NOW.** Shift + RESTART. _Attendu :_ le haut du morceau tout de suite.
17. **Synonymes.** Une scène nommée BRK, GEN. _Attendu :_ elle sert de breakdown.
18. **MENTAL.** STYLE MENTAL, Shift + New, encodeur 2 vers le haut. _Attendu :_ 170.
19. **Record.** Record au lieu de REC. _Attendu :_ même effet.
20. **Style du rack.** Session, GEN du rack PSYCHILL. _Attendu :_ SENTIER affiche son style proche `(rack)` ; le morceau n'est pas réécrit ; gênant en plein morceau ?
21. **JUMP.** Quatre sections ; la 3 éditée, VARY encodeur 6 sur S1, Shift + encodeur 6 sur x2. _Attendu :_ `S3: JUMP > S1 x2 at its end` ; on entend 1 2 3 1 2 3 1 2 3 4.
22. **FUNK.** STYLE FUNK, Shift + New. _Attendu :_ un vamp, un refrain, un break au milieu du morceau.

## Pièges

- Sans scènes remplies, rien à enchaîner.
- CLEAR seul ne vide pas : Delete + CLEAR.
- Le GEN ne change plus le tempo du rack, sauf si tu tournes TEMPO.
- Pas de banque User, de page LIVE, de FREEZE ni d'invités.
- Le crossfader du rack ne fait rien sur SENTIER (pas de son).

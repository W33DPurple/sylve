# SÈVE — la modulation du rack

**Ce que c'est.** Faire respirer tout le rack avec les mêmes mouvements : un LFO qui ouvre RACINE et ferme BRUME, une enveloppe à chaque mesure qui fait pomper trois machines, le kick qui pousse les nappes, une courbe dessinée. Seize sources, plusieurs cibles chacune. Pas de son ; un bouton de la rangée du haut. **Dans tes genres** : le roulis psy, la pompe tekno, la marée ambient, le strobe hardcore.

**Types de source** (une colonne chacune) : **LFO** (au tempo, 4 BAR … 1/16), **FREE** (en Hz), **ENV** (lancée par TRIG : un pad, une division, une scène qui atterrit, le kick, la prise), **RANDOM** (JUMP, SMOOTH), **FOLLOW** (l'enveloppe d'un son : IN, le kick, ou une machine), **SEQ** (8 pas ; Shift + pad = 1 à 8 pulsations dans le pas), **TURING** (LOCK / CHANCE, LENGTH, et STEPS à l'encodeur 8 : la valeur sur des marches), **CURVE** (dessinée), **WOGGLE** (des tensions au hasard qui se poursuivent), **FRIENDS** (des courbes liées entre elles), **DEJAVU** (un hasard qui se souvient), **MUSE** (un registre de 31 bits qui compose, réglé par huit curseurs), **SHIFT** (relit une autre source, `FROM`, de 1 à 8 divisions plus tard, `STAGE` : plusieurs font un canon), **GRID** (seize pas en carré, une horloge pour les colonnes, une pour les rangées), **SLOPE** (une autre source, ses montées et ses descentes à part). Pour toutes : DEPTH, OFFSET, SMOOTH ; sortie −1 à +1.

**TYPE** : l'encodeur 1 tourne de type en type ; **Shift + encodeur 1** saute de famille en famille (LFO, ENV, RANDOM, SEQ, FRIENDS, COMBO, CURVE).

**SLOPE** (26/12) : suit une autre source (PHASE = **FROM**) avec une montée (RATE = **RISE**) et une descente (SHAPE = **FALL**) séparées, de « at once » à 20 s pour toute la course. Encodeur 8 = **MODE** : SLOPE (la source ainsi ralentie : des coups de kick deviennent une vague qui monte), PEAK (garde les pointes, RISE devient **HOLD**), MOVE (seulement ce qui bouge, retour à 0 quand la source s'arrête), GATE (1 tant qu'elle monte).

**WOGGLE** : à chaque division de RATE une valeur est tirée, et une autre tension court après en rebondissant. SHAPE = **CHAOS** (0 lent et rond, 100 % nerveux), PHASE = **EGO** (100 % = des valeurs voisines, le mouvement reste dans un coin), encodeur 8 = **OUT** : WOGGLE (la poursuite), SMOOTH (lissée), STEPPED (par paliers), BURST (des salves, 0 ou 1), RING (deux battements qui se croisent, 0 ou 1). Un pad ou TRIG = une nouvelle valeur tout de suite. Une autre source qui la bouge (SEVE > SEVE, RATE) tire ses valeurs vers le haut ou vers le bas.

**FRIENDS** : des sources FRIENDS **côte à côte** forment une seule machine, jusqu'à six courbes. La première dure RATE ; la deuxième va 2 fois plus vite, la troisième 3 fois… Pour ajouter une courbe : passer la source suivante sur FRIENDS (son TYPE affiche `FRIEND 2`, `FRIEND 3`…). Les réglages sont **communs** : les tourner depuis n'importe laquelle les change pour toutes ; seuls DEPTH et OFFSET restent à chacune. PHASE = **INTONE** (0 : 1 à 6 fois plus vite ; au milieu : toutes ensemble ; à fond : 2 à 6 fois plus lentes), SHAPE = **CURVE** (sinus, exponentielle, droite, logarithme, carré), SMOOTH = **RAMP** (le sommet, du milieu jusqu'à une attaque sèche), encodeur 8 = **PLAY** : CYCLE (en boucle), un trait à chaque PAD, 1/4 … 8 BAR, SCENE, KICK ou TRIG IN (sourd tant qu'il n'est pas fini), HOLD (monte tant que c'est tenu), 3x ou 6x (une salve de traits à chaque 1/2, 1, 2, 4 BAR ou KICK). Un pad sur la troisième lance les trois premières. Pour deux machines séparées, laisser une autre source entre les deux.

**DEJAVU** : à chaque division de RATE une valeur, tirée au sort ou reprise d'une boucle. SHAPE = **DEJAVU** (0 : toujours du neuf ; vers 50 % : la boucle change de moins en moins, puis **LOCKED** ; au-delà : la même boucle, dans le désordre), PHASE = **EDGE** (à fond : seulement les deux extrêmes), encodeur 8 = **LOOP** : sa longueur (4 à 16) et son rythme (chaque pas ; COIN : un pas sur deux environ ; BURST : des salves ; LATE : en retard ; Shift = rythme suivant). Un pad, TRIG ou DICE = une autre boucle ; elle est gardée avec le patch.

**La mesure du rack** (21/12) : TRIG = 1 BAR à 8 BAR compte des mesures de la mesure de Core, depuis sa barre (en 3/4, 1 BAR relance tous les 3 temps) ; TRIG 1/4, 1/2 restent des divisions de l'horloge. Le SEQ de SÈVE (8 pas, longueur libre) et les LFO « 1 BAR » ne suivent pas la mesure : ils restent en 4 temps.

## À la souris

Sur la page d’une machine, ouvrez **MOD > LINKS + SÈVE**. Dans **BY SOURCE**, choisissez la source puis cliquez sur le bouton à relier. Tirez vers le haut ou le bas pour doser le mouvement. Cliquez de nouveau pour le retirer. Un clic droit sur le bouton ouvre **BY SETTING** et montre toutes ses sources.

- Cliquez sur **SÈVE** en haut de la fenêtre ou appuyez sur S. Dans **CURVE**, choisissez une des seize courbes et son type. **MAP** montre ce que chacune fait bouger.
- Cliquez sur **+ LINK A SETTING**. Choisissez la machine et le réglage au milieu. Un clic crée le lien, un autre le retire. Cliquez sur **DONE**. Glissez sur la dose du lien. Essayez un LFO sur Cutoff et écoutez le filtre s’ouvrir puis se fermer.
- Appuyez sur **L** puis choisissez **ALL LINKS**. Choisissez la source à gauche et le réglage sous **Where it goes** à droite. **What is linked** montre les liens. **Link on the knobs** permet de choisir sur les boutons de la machine.
- **DRAW IT** reprend la forme actuelle. Dessinez avec **FREEHAND** ou posez des points avec **POINTS**. **ERASER** efface. **DICE** varie la forme. **START** déclenche la courbe choisie quand elle le permet. **HOLD** arrête les seize courbes et **RESYNC** les relance ensemble.

## Les boutons

**Note** : pad du haut d'une colonne = choisir la source (les 7 dessous montrent ce qu'elle donne ; sur une ENV, ils la jouent). Encodeurs : 1 TYPE, 2 RATE, 3 SHAPE, 4 DEPTH, 5 OFFSET, 6 SMOOTH, 7 PHASE / TRIG / LENGTH, 8 HEARS (FOLLOW), **NOTES** (ENV), STEPS (TURING), SYNC (CURVE) ou **PACE** (LFO, RANDOM, SEQ : x1, x2, x4, /2, /4, /8 ; FREE : deux allures). **NOTES** (20/12) : les notes de la machine choisie (CHANT, RACINE…) relancent l'ENV, en plus de son TRIG. Delete + pad du haut = ses cibles retirées. In / Out = source d'avant / d'après (`SEVE 3: CURVE`). Boutons de scène = 32 scènes de SÈVE.

Rangée du bas : LEARN, TARGETS (encodeurs = profondeurs), SEQ (pads = 8 pas, ou la feuille de la CURVE), HOLD, SYNC, DICE, TRIG, AUTOST.

**Device** : SOURCE (comme en Note) ; SEQ/GEN 1/2 (STEP 1-8), 2/2 (1 STYLE, 6 FREEDOM (1 % par cran), 7 WHICH : ALL 8 / CHOSEN, 8 MUTATE) ; TARGETS.

**CURVE** : TYPE = CURVE, puis SEQ. Une colonne = un huitième de la courbe, une rangée = une valeur. Pad = le point de cette colonne à cette hauteur ; Shift + pad = END ; Delete + pad = point retiré ; ◄ ► = toute la courbe / une moitié. Encodeurs : POINT, POS, VALUE, SHAPE (LINE, FAST, SLOW, HOLD), GRID, RATE, PLAY (LOOP / ONCE>END), TRIG. New tenu + rangée 2 = formes de départ (PLUCK, BOUNCE, SWELL, STAIRS, GATE, WOBBLE, RANDOM, VARY ; rangée 3 pad 1 = LINE).

**LEARN** : pad du haut tenu + Device (ou LEARN) ; va sur une machine, **tourne** ses réglages : chacun devient une cible (profondeur = combien tu as tourné ; Delete + tourner = retirée) ; reviens sur SÈVE = fin. Sur les machines PushRack, la cible est une **route de MOD** (`~`, sans dérive). Sur une réplique : le réglage de sa page Device ; sur un autre module : ouvrez **+ LINK A SETTING** et choisissez son réglage.

**Générer** : New = MUTATE ; Shift + New = GEN ; New tenu + rangée 1 = ce caractère (3 pages) ; Delete + New = l'ancre. **New agit au lâcher** et, comme partout, sur la mesure. Page 1 : PSY ROLL, TEK PUMP, ACID WOB, DUBDRIFT, AMB TIDE, HCSTROBE, GLITCH, BREATH ; 2 : HI-TECH, GOA, FOREST, DARK, TRIBE, HARDTEK, HRDTECHN, DOWNTMPO ; 3 : PSYCHILL, MENTAL, ACIDCORE, FREE, **SWING** (pompe sur les triolets), **HOUSE** (pompe douce à la noire), **CLASSIC** (crescendo lent) ; HOUSE et CLASSIC ont chacun quatre cadres tirés par la graine. Genres du rack : FUNK prend HOUSE ; IDM, BREAKS, DNB prennent GLITCH. **Un GEN peut changer le type d'une source et efface une courbe dessinée** (Undo la rend ; WHICH = CHOSEN sur une autre source pour la protéger).

**GEN et les sources 1-8** (25/12) : environ deux sources sur cinq de celles qui le permettent prennent un cousin de leur type (hasard → DEJAVU, TURING, WOGGLE ; séquence → GRID, MUSE, TURING ou plus longue ; LFO lent → FRIENDS ou une autre onde). Les pompes et le style FREE restent comme tirés.

**Un GEN ne laisse plus de source immobile** : FOLLOW écoute une machine qui sonne en ce moment (le kick le plus souvent, une autre machine une fois sur trois ; sans rien à suivre, une onde lente prend sa place) ; une ENV part à l'horloge quand il n'y a pas de kick, jamais sur un pad ou un changement de scène ; COMBO et SHIFT lisent des sources qui bougent. Une source ne reprend pas ce qu'elle était dans l'un des quatre derniers GEN.

**Crossfader du rack** (Session, Shift + strip ; XL mode MACROS, fader 8) : SÈVE glisse vers sa scène B.

**Sur l’ancienne façade** : CV OUT 1-8 (±5 V), IN, TRIG, RESET. SÈVE retirée : ses routes retombent à 0 en une demi-seconde.

## Nouveau du 09/12 (lot 0812F)

- **MENTAL et ACIDCORE** : page 3 des caractères, pads 2-3 : SEQ et RANDOM en doubles, ENV sec sur la noire, montée ENV sur 8 et 4 mesures.
- **GEN dans une scène qui ne joue pas** : SÈVE écrit ses sources dans cette scène (toutes, ou celle choisie) ; ce qui joue ne bouge pas.

## Parcours d'essai

Prérequis : Play, RACINE et BRUME qui jouent.

1. **Un LFO.** Colonne 1, LFO, 1 BAR, DEPTH 80 %.
2. **LEARN sur RACINE.** Cutoff d'un quart de tour. _Attendu :_ `~`, le filtre suit.
3. **Deux machines.** Tone de BRUME dans l'autre sens.
4. **ENV sur la mesure.**
5. **FOLLOW du kick.**
6. **SEQ.**
7. **GEN.** New tenu + TEK PUMP, lâcher.
8. **HOLD et SYNC.**
9. **TARGETS.**
10. **Retirer.** Delete + pad du haut.
11. **Undo d'une cible.**
12. **PSYCHILL.**
13. **Dessiner une CURVE.** SWELL, deux points, LEARN Cutoff.
14. **CURVE une fois.** ONCE>END, TRIG 1 BAR.
15. **In / Out.**
16. **Pages de GEN.** _Attendu :_ `GEN 2/3: pad of row 1`.
17. **GEN sur une courbe.** CURVE dessinée sur la source 5, Shift + New. _Attendu :_ la source peut changer de type, la courbe disparaît ; Undo la rend.
18. **PACE.** LFO 1/4, encodeur 8 sur x4. _Attendu :_ quatre fois plus vite, toujours calé.
19. **WHICH.** WHICH = CHOSEN, source 1 choisie, Shift + New. _Attendu :_ seule la source 1 change.
20. **MENTAL.** New tenu, ►►, pad 2, lâcher. _Attendu :_ des doubles qui sautent, une montée sur 8 mesures.
21. **GEN dans une autre scène.** Session, scène tenue + Shift + New. _Attendu :_ SÈVE ne change pas ce qui joue ; la scène lancée a ses sources neuves.
22. **ENV sur les notes.** Source ENV, encodeur 8 NOTES sur RACINE, LEARN sur Cutoff de BRUME. _Attendu :_ BRUME s'ouvre à chaque note de RACINE.
23. **HOUSE.** New tenu, page 3, HOUSE, lâcher. _Attendu :_ une pompe douce à la noire.

24. **WOGGLE.** RATE 1/8, CHAOS 70 %, LEARN sur un Cutoff. _Attendu :_ un mouvement jamais pareil, calé sur les croches.
25. **FRIENDS.** Sources 1 à 4 sur FRIENDS, RATE 2 BAR, une cible chacune ; tourner INTONE. _Attendu :_ quatre mouvements qui se retrouvent toutes les 2 mesures, puis se rapprochent.
26. **Salves.** Une FRIENDS, RATE 1/16, PLAY 6x 1 BAR, LEARN sur un volume. _Attendu :_ six traits à chaque mesure, puis rien.
27. **DEJAVU.** RATE 1/8, LOOP 8, LEARN sur un Cutoff ; amener SHAPE à 50 %. _Attendu :_ le motif se fige et se répète ; au-delà, les mêmes valeurs dans un autre ordre.

## Pièges

- New agit au lâcher.
- Une machine modulée par SÈVE ne se gèle pas (FREEZE refusé avec la raison).
- Préférer le LEARN sur les machines PushRack (une route, sans dérive).
- GEN efface une courbe dessinée si sa source est tirée.
- Pas de banque User, de LIVE, ni de FREEZE.

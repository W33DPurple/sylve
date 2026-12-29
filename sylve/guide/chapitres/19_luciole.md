# LUCIOLE — l'image de la musique

**Ce que c'est.** Une machine d'images : un visuel plein écran qui suit la musique du rack (kick, basse, ENERGY, scènes), pour le stream ou la projection. Elle n'a pas de son. Elle a un bouton de la rangée du haut, des scènes visuelles, des GEN et des MUTATE comme les autres. Elle suit toujours l'ENERGY du rack.

## À la souris

- Dans **SCENES**, cliquez sur une des 25 images. Cliquez encore pour changer de variante. Un clic droit superpose une seconde scène. Tirez l’image vers le haut pour zoomer, de côté pour la tordre. La molette change de scène.
- Dans **WHAT THE MUSIC MOVES**, cliquez sur le nom d’une ligne pour choisir ce que l’image écoute. Cliquez sur une case pour établir le lien, puis glissez pour doser le mouvement. Maintenez **FLASH**, **INVERT** ou **FREEZE** pour un geste bref. Un clic droit le garde.
- Dans **PICTURES**, déposez un dossier, un PNG ou un JPG, ou cliquez sur une place vide. La session garde le chemin de 32 images au maximum. **MY IMAGES** permet de les retrouver. **IMAGE > TWO SCENES** mélange deux scènes. **COLOR** règle les couleurs. **MOTION > LOOP** et **LOOP MIX** réinjectent l’image précédente.
- Choisissez la sortie avec **SHOWN**. **COPY FOR OBS** copie l’adresse à coller dans une source Browser d’OBS. Dans **SETUP > SOUND**, **Copy It, See-Through** rend le noir transparent. Dans **ARRANGEMENT > Export**, la rubrique **A film** propose une vidéo MP4 avec le son et l’image à 60 images par seconde, en largeur ou en hauteur.

**Les huit grands boutons**. De gauche à droite au départ, Zoom, Speed, Warp, Detail, Hue, Feedback, Beat Sync, Reaction.

## Les boutons

**Note**. La rangée du bas ouvre SCENE, REACT, COLOR, LIGHT, MOD, MOTION, MACHINE et +IMAGE. Les destinations sont ZOOM, SPEED, WARP, HUE, BRIGHT, SYM, FEEDBACK et SHAKE.

| Geste                                   | Effet                                    |
| --------------------------------------- | ---------------------------------------- |
| ◄ ►                                     | Scène visuelle d'avant / d'après         |
| Rangée 8                                | La scène ; sur la scène allumée = sa variante suivante (4) |
| **Shift + rangée 8**                    | La scène **derrière** ce pad, encore = la suivante, continuez pour revenir à la première |
| Rangée 7, tenue                         | FLASH INVERT FREEZE ZOOM STROBE SHAKE NOIR MIROIR ; Shift = reste allumé |
| Rangée 6 ; **Shift + rangée 6**         | Les 8 palettes ; les 8 de derrière       |
| Rangée 5                                | La symétrie, 1 à 12                      |
| Rangées 1-4                             | Ce que quatre sources du son font bouger |
| New                                     | MUTATE de l'image                        |
| New tenu + rangée 1                     | GEN dans ce style ; New tenu + rangée 3 = les 8 autres styles |
| Delete + New                            | L'ancre                                  |
| Boutons de scène                        | Scènes visuelles (appui = sur la mesure) |
| Undo                                    | 10 niveaux                               |
| Track, Accent, Repeat, Quantize, Record | Rien                                     |

GEN et MUTATE tombent sur la mesure. GEN tire une scène, une palette, un relief et un mouvement du style ; **MUTATE garde la scène et la palette** et change le reste. **REACT** dit à quoi l'image réagit ; **MOD** a deux pages : 1/2 CV IN (encodeurs 1-4 = ce que bougent les prises MOD 1-4, 5-8 = combien ; rangée 8 pads 1-4 = LEARN, Delete + pad = effacé), 2/2 CV OUT (ce que donnent CV OUT 1-2). MOD (Add Track) tenu + encodeur = une route du LFO (un sinus d'une mesure) ; **Shift + MOD = la page CV IN** (LUCIOLE n'a pas de page LFO ; l'écran le dit : `Shift+MOD = CV IN`).

**+IMAGE 1/7**. Les rangées 1 à 4 choisissent une image. Appuyez à nouveau sur son pad pour lancer IMAGE. NextOn choisit ce qui fait avancer les images, ImgFade la durée du passage. ImgLoop, ImgWarp, ImgTint et ImgPal règlent ce que l’image apporte aux autres scènes.

**+IMAGE 2/7 et 3/7**. Montez Feedbck pour prolonger les traces. LpZoom et LpTurn agrandissent et tournent chaque retour. LpEcho reprend une image antérieure. LpMix règle le mélange. Sur les pages 4/7 à 7/7, maintenez un pad des quatre rangées du bas et tournez un encodeur pour doser la réaction au son.

**LIGHT 2/2 MIX**. Choisissez la scène B sur les quatre rangées du bas. Le dernier pad la coupe. Tournez A > B pour passer de l’une à l’autre. AB Mix choisit le mélange, AB Move ce qui fait bouger la transition.

## Les 24 scènes (25/12)

Aux 24 scènes s’ajoute **IMAGE**. Le premier pad de la rangée 8 porte quatre scènes, les autres trois. Shift tenu : l'écran écrit le nom de celle qui viendrait. Chacune a 4 variantes.

| Pad | Seul     | Shift    | Shift encore | Ce qu'on voit derrière                                                          |
| --- | -------- | -------- | ------------ | ------------------------------------------------------------------------------- |
| 1   | MANDEL   | BULBE    | KALEIDO puis IMAGE | des fractales en volume ; un kaléidoscope : feuilles, fleur, plumes, vitrail     |
| 2   | JULIA    | ATTRACT  | CHLADNI      | des attracteurs en points ; le sable d'une plaque qui vibre, sur la note jouée   |
| 3   | TUNNEL   | GROTTE   | GRILLE       | une grotte, cristaux, stalactites ; le sol rétro et son soleil                  |
| 4   | MYCELIUM | CHAMPIS  | CORAIL       | un champ de champignons ; une réaction-diffusion qui pousse                     |
| 5   | LUCIOLES | ETOILES  | CELLULE      | nébuleuse, saut, galaxie, constellation ; des cellules                          |
| 6   | SPECTRE  | SCOPE    | DUNES        | l'oscilloscope XY du son ; les dernières secondes du spectre en crêtes          |
| 7   | PLASMA   | ENCRE    | MOIRE        | de l'encre dans l'eau, poussée par les coups ; des trames qui se croisent       |
| 8   | FOUGERE  | SOUSBOIS | GLITCH       | une forêt dans la brume, la lune ; des pixels qui cassent                       |

LUCIOLES a quatre nuits, une par variante : la lune, une grosse lune basse, une aurore, un croissant sur un bois serré.

Chaque coup a son rôle : le **kick** pousse ou lance une onde, la **caisse** allume des lignes, le **charley** fait des étincelles, la **montée** resserre, le **drop** ouvre.

Sur **+IMAGE 1/7**, NextOn sur HAND attend votre geste. Essayez KICK, SNARE, DROP ou une durée de 1/2 BEAT à 4 BARS. **LIGHT 2/2** propose notamment MASK pour ne voir A que dans les zones claires de B, BEND pour déformer B avec A et COLOR pour associer la lumière de A aux couleurs de B. Dans AB Move, choisissez HAND pour le faire à la main ou BASS pour suivre le grave.

## LUMIERE et LINK

- **LIGHT** (onglet 4) : `Glow` = le halo, `Relief`, `TrlZoom` et `TrlTurn` = les traînées qui avancent et tournent, `Prism` = les couleurs qui se séparent, `Grain`, `Fade` et `Transit` = le temps et la façon de passer d'une scène à l'autre (FADE, MELT, ZOOM, IRIS, PIXEL, RANDOM).
- **LINK** (onglet MACHINE, 2/2) : `Follow` = une machine du rack. Ses frappes deviennent le kick de l'image et sa note choisit la couleur, plus la figure de CHLADNI ; `FolwAmt` = combien. Pour FORET, c'est son vrai kick. REACT a quatre sources de plus : MACHINE, NOTE, DROP, ENERGY.
- `RackScn` : quand le rack lance une scène où LUCIOLE n'a rien, OFF = rien, SCENE = une scène visuelle à elle, GEN = une image à elle. La même scène du rack redonne toujours la même. Un ancien set s'ouvre en OFF.
- `Screen` : WINDOW = l'image dans une fenêtre, SCREEN 2 = plein écran sur le second écran. Échap ou double-clic la ferme.
- **Rack en pause** : plus de battement. L'image continue de bouger doucement et ne réagit qu'au son qu'elle entend encore.
- `Quality` : AUTO baisse la finesse toute seule quand la carte graphique dépasse son temps ; FULL, HALF, LOW la fixent.

## Parcours d'essai

Prérequis : un rack qui joue, la fenêtre de LUCIOLE visible.

1. **Elle suit.** Laisser jouer. _Attendu :_ l'image pulse sur le kick.
2. **MUTATE.** New, attendre la mesure. _Attendu :_ l'image varie sur la mesure.
3. **GEN.** New tenu + pad 1 de la rangée 1. _Attendu :_ une image neuve.
4. **Ancre.** Delete + New. _Attendu :_ retour.
5. **Scènes.** ◄ ►. _Attendu :_ scène visuelle d'avant / d'après.
6. **REACT.** Onglet 2, changer la source. _Attendu :_ l'image réagit à autre chose (la basse plutôt que le kick).
7. **ENERGY.** Strip de Session vers le haut. _Attendu :_ l'image s'agite.
8. **Boutons morts.** Track, Repeat. _Attendu :_ rien.
9. **GEN dans une autre scène.** Session, une scène qui ne joue pas tenue + Shift + New. _Attendu :_ l'image ne change pas ; la scène lancée a sa nouvelle image.
10. **Crossfader.** Une scène B réglée ; Session, Shift + strip de bas en haut. _Attendu :_ l'image glisse vers B ; les réglages à crans changent à mi-course.

11. **Une scène de derrière.** Shift tenu : lire les noms à l'écran ; Shift + pad 8 de la rangée 8. _Attendu :_ SOUSBOIS arrive en fondu, le pad 8 bat.
12. **CHLADNI suit la basse.** Shift + pad 2 deux fois ; MACHINE 2/2, `Follow` RACINE. _Attendu :_ la figure change quand la note change.
13. **Le vrai kick.** `Follow` FORET. _Attendu :_ l'image frappe sur le kick de FORÊT, plus sur celui des autres machines.
14. **Second écran.** `Screen` SCREEN 2. _Attendu :_ l'image en plein écran, sans bouton ; Échap la ferme.

## Pièges

- La première venue d'une scène en volume peut prendre une demi-seconde : la carte la prépare, l'ancienne reste à l'écran.

- Width et le tiroir ne sont pas au Push.
- Shift + MOD ouvre CV IN, pas une page LFO comme sur les autres machines (vérifié dans le code : l'écran de LUCIOLE dit bien CV IN).
- **Nouveau du 09/12** : un GEN du rack dans une scène qui ne joue pas écrit aussi la scène de LUCIOLE ; Duplicate + scène + autre scène la copie vraiment.
- **Crossfader du rack** (20/12 ; Session, Shift + strip, ou XL MACROS fader 8) : l'image glisse vers sa scène B au lieu de couper sur la mesure.
- Rien n'a été regardé en stream : à juger.

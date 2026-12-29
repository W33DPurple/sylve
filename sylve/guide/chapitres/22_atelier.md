# ATELIER — le son d'ONDE fabriqué au Push

**Ce que c'est.** Un atelier de son à la manière de Serum ou Vital, sur le moteur ONDE : **un son**, fait par **GEN** (un style et une famille), bougé par **MUTATE**, lancé au hasard par **FREEDOM**, réglé page par page, relié par des **liens** (une source tenue + un encodeur), dessiné sur les pads, joué par son séquenceur ou son arpégiateur, puis **envoyé** à une autre machine ou **rendu** en sample. Pas de presets d'usine : chaque son vient d'un geste, et l'historique les rejoue ; ta banque perso (User) garde ceux que tu veux.

**Le moteur.** Trois oscillateurs sur 42 tables (dont 16 nouvelles et 2 tables **GEN** : additive, formants, FM, harmonique, ou le son lui-même figé), tes propres tables (**USER 1-8**) et une table dessinée (**DRAWN**), un **MORPH** entre deux tables, des modes d'unisson (accord, quinte, octave, hasard, centre), huit VLFO (retard, lissage), quatre enveloppes, deux **courbes** dessinées (A et B, 16 points), une matrice de 16 liens, les **circuits de RACINE** en filtre (303, LADDER, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LPG, FORMANT, HP24, BP, BELGRAD), six effets dans un ordre, 8 ou 16 voix.

**Brancher** : Core l'entend sans câble. Prises OUT L / R, potard LEVEL. Au départ : un son tiré par GEN.

## À la souris

- Dans **SOUND**, cliquez sur une des 24 familles pour créer un son ou ouvrez **YOUR SOUNDS** pour en reprendre un. Cliquez sur un oscillateur, un filtre ou un effet pour ouvrir ses réglages. Tirez l’onde vers le haut pour changer de position dans la table. La molette change de table. **KEEP** protège une partie du son. **HISTORY** rappelle un essai.
- **NOTES** écrit les notes à la hauteur cliquée. Un clic droit ouvre un pas. Tracez les courbes dans **CURVES** et l’onde dans **DRAW**. Dans **IMAGE**, le bas de l’image donne les graves. Un point clair joue plus fort.
- Ouvrez **FILTER > FILTERS**. La liste Type de chaque filtre finit par **LP 24**. Baissez Cutoff pour atténuer les aigus. **AMP > SOUND ENV** règle le volume et **AMP > FILTER ENV** l’ouverture des filtres. Allongez Attack dans la seconde pour éclaircir la note progressivement. Réglez Filter 1 et Filter 2 séparément.
- Dans **AMP > DRIVE**, **Type and Place** donne le type et l’ordre de chaque saturation. SOFT > FILTER passe avant le filtre, FILTER > SOFT après. Montez Drive pour comparer. **SOURCE > OSC > FOLD IT** plie un oscillateur. **SOURCE > SUB + NOISE > FOLD THEM ALL TOGETHER** plie le mélange. Réglez Type, Place, Amount, Symmetry, Envelope et Velocity.
- **FX** présente les six effets par paires. **MOD** regroupe les seize liens, les LFO et les macros. **GEN > SEND + RENDER** règle Note et Length pour le WAV.

**Les huit grands boutons**. De gauche à droite au départ, Table, Position, Warp Amount, Unison Voices, Unison Detune, Cutoff, Resonance, Sound Macro 1.

## Les boutons

| Geste                   | Ce que ça fait                                                                                                                       |
| ----------------------- | ------------------------------------------------------------------------------------------------------------------------------------ |
| New                     | MUTATE (sa dose : +ATELIER encodeur 3)                                                                                               |
| Shift + New             | GEN dans le style et la famille de +ATELIER (encodeurs 1, 2)                                                                         |
| Delete + New            | Retour à l'ancre : le son du dernier GEN, FREEDOM, INIT ou chargement ; Undo annule |
| FREEDOM (rangée)        | FREEDOM : style, famille, options tirés, tout plus probable |
| Undo / Shift + Undo     | Undo (16 niveaux) / Redo ; les éditions de la séquence y entrent (un pas tenu et tous ses réglages = une entrée)                     |
| GEN (rangée) ; Shift + GEN | le GEN ; ses **réglages** (page GEN : FREEDOM = encodeur 8 seul)                                                                     |
| Delete + GEN (rangée)   | **INIT** : une scie seule, sans filtre, sans lien, sans effet                                                                        |
| Scène, tap court        | le **pattern** 1-8 de la page du rack, à la fin de celui qui joue (à l'arrêt : tout de suite)                                        |
| Scène tenue + encodeur  | un lien de cette source vers ce réglage (VLFO 1-4, ENV 2, ENV 3, VEL, SND M1 ; avec Shift : VLFO 5-8, ENV 4, RANDOM, NOTE, RND NOTE) |
| Delete + scène          | le pattern vidé (et son son, sauf celui qui joue)                                                                                    |
| Duplicate + scène       | le pattern qui joue copié là, avec son son ; Duplicate + scène + scène = la première vers la deuxième                                |
| Delete + encodeur       | tous les liens vers ce réglage supprimés ; le réglage ne bouge pas                                                                   |
| Record                  | les pads s'écrivent dans le pattern qui joue ; Record encore = fin ; une prise = un Undo                                             |
| Double                  | le pattern deux fois plus long, recopié : 16 → 32 → 64                                                                               |
| Duplicate + pas + pas   | (SEQ) le premier pas copié sur le suivant, avec ses verrous, COND, SLIDE, TIE                                                        |
| In / Out                | sur les pages OSC, UNI, VLFO : l'oscillateur ou le LFO suivant                                                                       |
| Shift + encodeur        | sur Table, Tbl B, Dest et Filter : le groupe suivant de la liste, avec son nom                                                       |
| Octave - / +            | le clavier par octaves                                                                                                               |
| Bande tactile           | dose Snd M1 ; il suit quand le doigt passe sur sa valeur, et reste où tu le laisses ; un toucher = un Undo                           |
| Shift + bande tactile   | bend, deux demi-tons de chaque côté ; les notes tenues suivent ; lâcher = retour                                                     |
| User / Browse           | User range le son (`USER nn`) ; Browse ouvre cette liste ; un son chargé s'annule par Undo                                           |
| Device (depuis ATELIER) | atteint aussi un Knobs collé à côté, sans prendre de bouton du rang des instruments                                                  |

**Rangée sous l'écran** (aucune page ouverte) : PLAY, SEQ, DRAW, GEN, MUTATE, FREEDOM, SEND, RENDER. Une page ouverte : les huit onglets. **Clip = SEQ** (la page ouverte se ferme), **Note = PLAY** depuis SEQ, comme sur RACINE. Un pas vide tapé en Clip prend la dernière note jouée, ramenée dans la gamme de Core si elle a changé ; rien de joué encore = la tonique.

- **PLAY** : les 64 pads en clavier dans la gamme de Core (trois degrés par rangée, comme Keys). Avec l'arpège allumé (SEQ 2/2), les touches tenues jouent l'arpège.
- **SEQ** : rangées 8-5 = 32 pas (◄ ► = page), rangées 4-1 = clavier. Tap sur un pas vide = la dernière note jouée ; pas tenu + touches = ses notes (jusqu'à 4, un accord) ; pas tenu + encodeurs 1-5 = NOTE, VEL, GATE, PROB, **COND** (1:2, 2:2, 1ST, PRE…, la liste commune) ; **pas tenu + encodeur 8 = SLIDE** (ON : la note glisse vers celle du pas suivant sans nouvelle attaque, avec le Glide d'ONDE, 80 ms s'il est à 0) ; **pas tenu + tap sur un pas plus loin = TIE** jusque-là (la note tient sans refrapper ; le même geste = délié) ; tap bref sur un pas plein = effacé ; Delete + pas = effacé. Il joue quand Core tourne.
- **Record** : horloge en marche, joue aux pads (PLAY ou les rangées 4-1 de SEQ) : chaque note va au pas le plus proche, avec sa vélocité et sa durée ; jusqu'à 4 notes par pas (une cinquième est refusée, l'écran le dit). Une note de plus de quatre pas continue en TIE sur les pas vides. Tu entends ce que tu joues, une seule fois : le pattern ne rejoue pas la note que tu viens d'écrire. La longueur du pattern ne change pas : règle-la avant (SEQ, ou Double). Arrêter l'horloge finit la prise, Record reste armé ; quitter ATELIER l'éteint. À l'arrêt, Record attend Play. Undo rend le pattern d'avant la prise ; un autre geste sur les pas au milieu coupe la prise en deux entrées.
- **Double** : la seconde moitié est la copie exacte de la première (notes, verrous, COND, SLIDE, TIE) ; à 64 il refuse. **Duplicate tenu, un pas, un autre pas** = copie ; continue de taper pour copier ailleurs, ◄ ► change de page entre les deux ; chaque copie = un Undo. Duplicate + scène reste la copie de pattern : les deux ne se mélangent pas.
- **Verrous de la séquence** : pas tenu + encodeur d'une page Device ouverte = ce réglage verrouillé sur ce pas (8 par pas, « L » devant la valeur, le pas change de teinte), relâché au pas suivant ; Delete + même geste = verrou ôté ; Fixed Length + même geste = condition du verrou. Un verrou ne tombe plus quand ATELIER publie un réglage en plein pas.
- **DRAW** : la courbe A (DRAW encore = B) ; une colonne = un point, une rangée = sa valeur ; ◄ ► = points 1-8 / 9-16. Les courbes servent de forme de VLFO, d'enveloppe (ENV 3, ENV 4) et de courbe de lien.
- **DRAW une 3e fois = TABLE** : la table **DRAWN** (dernier choix de Table). Images A-D le long de Pos (encodeur 1 FRAME, 2 FRAMES = combien). Encodeur 3 VIEW bascule l'image en WAVE (16 ou 32 points, encodeur 4 ; ◄ ► = les pages de 8) ou HARM (harmoniques 1-32, une rangée = 6 dB, rangée du bas = éteint). Encodeur 5 COPY > = l'image vers la suivante ; 6 FROM = la forme actuelle de l'OSC 1 à sa position ; 7, 8 = Table et Pos de l'OSC 1. On l'entend pendant qu'on dessine (l'OSC 1 passe sur DRAWN s'il n'y est pas) ; Undo, le patch et l'historique la gardent.
- Cliquez sur la destination à côté de **SEND**. Dans **SEND GOES TO**, choisissez la ligne de la machine puis la case à remplir. Sur le Push, tournez **Send to**, encodeur 5 de **+ATELIER**. Avec Shift, passez d’une machine à l’autre. Vérifiez le numéro si deux machines portent le même nom. Appuyez sur **SEND**. La destination reste choisie. **SENT >** confirme la réception. **NOT TAKEN** ou **IS GONE** signale un refus ou une machine absente. La commande ne se reporte pas sur une autre machine.
  - **LISIÈRE** reçoit le son entier avec les effets sur une piste précise ou la première vide. Un autre ATELIER remplace son son. **CANOPÉE**, **POLLEN** et **SOURCE** passent le son 1 ou 2 sur ONDE. La machine ajuste le niveau sur les premières notes.
  - **RACINE** et **SPORE** prennent une version réduite sur A ou B. Elles gardent leur filtre, leur enveloppe et leur glide. **ROSÉE** prend sur une voix la table, la position, le pli et la symétrie du premier oscillateur. Une table USER ou DRAWN voyage avec le son. Selon le moteur, un filtre peut être remplacé par LADDER et une table GEN par ANALOG.
  - Pour **GRAIN**, choisissez sa ligne puis un emplacement. SEND crée un WAV et le charge dans cette case. Dans GRAIN, cliquez sur la case. Ouvrez **SOUND > REGION** pour régler Start et Length. Jouez la note puis raccourcissez la lecture. Pour choisir un autre fichier, ouvrez **SAMPLES > Find a sound…**. Même principe pour GRAINE et KEYBED, une piste de FORÊT ou RÉCOLTE, un pad d’ÉPINE ou les grains de BRUME et FRICHE. Sans couche GRAINS, la couche choisie devient GRAINS. Le fichier reste avec les rendus.
  - **ALL** vise les machines qui reprennent le son de synthèse. **Undo** sur la machine qui reçoit rappelle le son précédent.
- **RENDER** : un WAV de la note de l'encodeur 6, long comme l'encodeur 7, dans `%LOCALAPPDATA%\Sylve\PushRack\atelier\`. Les rendus sont en tête des listes de GRAINE (Shift + Browse, scène 3 ATELIER), de FORÊT (Shift + Browse, vue par machine, groupe ATELIER) et de RÉCOLTE (Shift + Browse), le plus récent d'abord.

## Régler le GEN avant de le tirer

**Shift + GEN** (rangée du bas, aucune page ouverte) ouvre **+ATELIER 2/6 GEN**. La page reste ouverte : règle, Shift + New, écoute, re-règle. **FREEDOM = encodeur 8, seul** (Shift + New tenu + encodeur 8 marche toujours, c'est la même valeur).

| Encodeur  | De … à …             | Ce que ça change au prochain GEN                                                                 |
| --------- | -------------------- | ------------------------------------------------------------------------------------------------ |
| 1 Mod     | 0 à 200 %            | nombre et force des liens de modulation ; 0 = aucun lien ; au-dessus de 100, des liens en plus   |
| 2 Speed   | slow … fast          | la vitesse des VLFO (jusqu'à trois octaves de chaque côté, quatre divisions s'ils sont calés)    |
| 3 Length  | short … long         | les enveloppes : court et percussif, ou long et tenu                                             |
| 4 Bright  | dark … brt           | la coupure des filtres                                                                           |
| 5 Dirt    | clean … dirty        | drive, pli, warp, dose des effets qui salissent                                                  |
| 6 Rich    | plain … rich         | oscillateurs, unisson, sub, bruit                                                                |
| 7 FX      | 0 à 200 %            | nombre et MIX des effets ; 0 = aucun                                                             |
| 8 Liberte | 0 à 100 %            | FREEDOM                                                                                          |

Un cran = 5 %, avec Shift 1 % ; l'encodeur s'arrête sur la valeur normale. Tout à `normal` et 100 % : le GEN d'avant, au bit près. Le niveau reste celui du GEN. Un lien vers PITCH reste un vibrato d'un quart de demi-ton au plus.

**+ATELIER 3/6 KEEP** : OSC, FILTER, ENV, MOD, FX sur KEEP = cette partie du son reste, le GEN retire le reste. MOD gardé sur des oscillateurs neufs : un lien vers un oscillateur devenu muet passe à l'OSC 1, un lien vers son accord (Semi, Fine) tombe.

FREEDOM (rangée du bas) et les GEN de Session suivent ces deux pages. Elles sont dans le patch, et chaque pas de l'historique garde les siennes : le rejouer redonne le même son.

**Une ligne neuve, et la force.** Le GEN de notes dans un pattern vide écrit **deux mesures** (quatre en CHILL, DUB et AMBIENT) ; une longueur choisie avec Length reste, un pattern qui a des notes garde la sienne, et un rythme n'est jamais un des quatre derniers quand le style en a d'autres. Un son tiré par GEN répond à la force : une note douce (40) est 5 à 7 dB sous une note forte (100), et plus sombre quand le filtre est un passe-bas. Sirènes, montées et bourdons ne suivent pas la force. Une session d'avant garde ses tirages ; **Initialize** lui donne les nouveaux. **MUTATE et le type d'un filtre gardent le niveau** du son ; un passe-haut, qui enlève presque tout à une basse, la rend quand même plus faible.

**INIT** (Delete + Browse, ou Delete + GEN de la rangée, ou **SETUP > SOUND > Start From A Saw**) : pour faire un son de zéro. OSC 1 seul en scie pure, filtres OFF, aucun lien, aucun effet, Sustain à 100 %, ni glide, ni drift, ni unisson. Les **verrous de pas** du pattern qui joue partent aussi (ses notes, vélocités, SLIDE, TIE et conditions restent) ; un seul Undo rend le son et les verrous. Les prises MOD 1-4 et les routes restent branchées et l'écran les compte (`INIT: one saw  (2 MOD still on)`) : à ôter dans MOD > CV IN. La séquence, les tables USER et DRAWN et les réglages du GEN restent ; Undo ramène le son d'avant.

## Mélanger deux sons dans BLEND

Dans **BLEND**, choisissez A et B. Essayez un kick en A et le son d’ATELIER en B. Cliquez sur **HEAR** à côté de chaque onde, puis sur celui du mélange. **A file…** ouvre un fichier. **TAKE WHAT PLAYS NEXT** prend le prochain son du rack, jusqu’à 2,5 secondes. Arrêtez la lecture pour capter un seul coup.

Sur le Push, ouvrez **+ATELIER 5/6 BLEND**. Les encodeurs 1 et 2 choisissent A et B. Le troisième dose B. **Lock** accorde B sur A. **Shape** lui donne le mouvement du volume de A. Sous **Split**, A joue seul. **Room** laisse davantage de place au son le plus fort dans chaque bande. **B Pitch** règle l’intervalle.

La rangée 8 joue A, B ou BLEND, écrit le WAV, prend A ou B, les échange ou change le dosage. Dans la rangée 7, choisissez USER 1 à 8 pour créer une table lue par OSC 1. Avec Shift, créez aussi le son avec sa hauteur et sa durée. À la souris, utilisez **SWAP A AND B**, **ANOTHER DOSE**, **MAKE A TABLE**, **MAKE THE SOUND** ou **WRITE A WAV**.

## Les styles

**+ATELIER, encodeur 1 (Style)** : 19 styles. PSY, CHILL, TECHNO, FREE, DARK, AMBIENT ont chacun leur couleur (TECHNO court, sec et serré ; DARK grave, saturé et long ; CHILL chaud ; AMBIENT lent et large), puis ACID, HOUSE, FUNK, JAZZ, CLASSIC, SWING, LO-FI, TRANCE, DUB, DNB, BREAKS, GARAGE, AMAPIANO. Chaque style a **4 recettes** que la graine tire à chaque GEN (JAZZ : piano électrique FM, vibraphone, orgue, cuivre doux ; CLASSIC : cordes, bois, orgue d'église, harpe ; SWING : clarinette, trompette bouchée, contrebasse, vibraphone…). La famille (encodeur 2) reste le rôle (registre, enveloppe) ; la recette est l'instrument. L'écran dit `GEN LEAD JAZZ EP`. Le style du rack (Session, Shift + New tenu + un pad) trouve le sien par son nom : JAZZ, SWING, CLASSIC, FUNK (et DISCO), HOUSE, ACID, TRANCE, LO-FI (trip hop, hip hop). Depuis le 21/12, trois genres trouvent un voisin plus juste : HARDTECHNO, HARDTEK et HARDCORE → DARK (avant : TECHNO) ; IDM → AMBIENT ; DOWNTEMPO → LO-FI (avant : CHILL).

**+ATELIER, encodeur 2 (Family)** : 24 familles en quatre groupes ; **Shift + encodeur** saute d'un groupe à l'autre. **NOTES** : les dix de toujours, PAD à FX. Les quatorze autres ont leurs propres recettes (cinq à sept chacune, tirées par la graine) ; le style y met sa couleur, une de ses tables, un de ses effets.

| Groupe | Famille | Ce qu'elle tire |
| ------ | ------- | --------------- |
| **ONE SHOT** (un tap joue tout) | ZAP | lasers, pew, chirps qui montent, ricochets, sync |
| | PERC | blip, tom, bois, métal, verre, shaker, log drum |
| | HIT | boom, impact, cuivres de film, coup d'orchestre, chute de sub, tonnerre |
| | STAB | un accord sur une touche : rave, dub, house, voix, verre, à l'envers |
| | WHOOSH | passage de souffle, aspiration jusqu'à la coupure, vent, avion, tourbillon |
| **TRIPPY** (tenu ou en rythme) | GLITCH | bégaiements, données, modem, cassé, bande rembobinée, disque rayé, console 8 bits |
| | BUBBLE | gouttes, bouillon, résonance liquide, grenouille, sonar |
| | TRIPPY | montée sans fin, notes qui fondent, phases, voix qui se changent, sitar, kaléidoscope, vortex |
| | ALIEN | robot, langue inconnue, fantôme, insecte, bête, essaim |
| | SIREN | sirène dub, hurlement, alarme en mesure, soucoupe, pistolet laser |
| **MOTION** (note tenue) | RISER, FALLER | montée ou chute sur 1, 2 ou 4 mesures au tempo ; `Length` de la page GEN change le nombre de mesures ; FALLER a aussi l'arrêt de bande |
| | PULSE | une note tenue fait le rythme : gate, pompe, octaves, wobble, 303, trois temps à la fois, seize pas tirés au hasard |
| | DRONE | tanpura, moteur, espace, gorge, fond marin, bol |

GEN de notes suit la famille : RISER et FALLER = une note tenue aussi longue que la montée ; DRONE = une note (et sa quinte) ; PULSE et TRIPPY = une note par mesure ; HIT et WHOOSH = un coup par mesure ; les autres prennent le rythme du style. LISIÈRE a les mêmes familles.

## Device

| Onglet       | Pages                                                                                                                                                                           |
| ------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SOURCE (8)   | OSC et UNI (**In / Out = l'oscillateur 1, 2, 3**, écrit dans le titre : `OSC 2`), SUB NOISE, FOLD, MORPH, OSC MORE, GEN TABLES, USER (tables du joueur : 1 Slot, 2 File, 3 RND, 4 Clear)                                |
| FILTER (3)   | FILTER 1, FILTER 2 (les circuits de RACINE dans les types ; F Morph : LP > BP > HP), FILT DRIVE (DrvTyp1, DrvTyp2)                                                              |
| AMP (4)      | AMP ENV (ENV 1 et Level), FILTER ENV (ENV 2, les deux Env Amt), MOD ENV 3, MOD ENV 4 : une enveloppe par page |
| FX (8)       | 1 : encodeurs 1-6 = l'effet de chaque emplacement, un par un (tout le catalogue) ; Shift + encodeur = une famille à la fois ; Delete + encodeur = emplacement vidé ; 7 = FX MIX ; 2 : le MIX de chaque effet ; 3 à 8 : les réglages de l'effet 1 à 6 |
| MOD (6)      | MATRIX, VLFO (**In / Out ou encodeur 8 = le LFO 1 à 8** ; Shape, Rate, Mode, Fade, Delay, Smooth), MOD, MOD 2, CV IN, CV OUT                                                                                                       |
| SEQ (2)      | 1 : Length, Rate (1/32 à 1/4), Transp, Pattern (32, A1 à D8, la suivante attend la fin) ; 2 ARP                                                                                  |
| CURVES (8)   | A 1-8, A 9-16, B 1-8, B 9-16, puis le temps de chaque point (TA 1-8 … TB 9-16)                                                                                                  |
| +ATELIER (6) | 1 Style, Family, Mut Amt, History, Send to, Rnd Key, Rnd Len, Cost · 2 GEN · 3 KEEP · 4 OPTIONS (A Timed, B Timed, Oversmp) · 5 BLEND · 6 IMAGE |

Onglet tenu + scène n = sa page n. Aucune page ouverte : les huit premiers réglages d'ONDE (Table, Pos, WarpAmt, Unison, Detune, Cutoff, Reso, Snd M1).

**Shift + encodeur sur une longue liste** = le groupe suivant, nommé à l'écran (`Dest > FILTER 1: F1 Cut`) ; vers la gauche, le début du groupe puis celui d'avant ; sans Shift, un par un. **Table** et **Tbl B** : WAVES, VOICES, METAL, FM, STRINGS, DIGITAL, NOISE, USER, GEN DRAWN. **Dest** : OFF, PITCH, OSC 1, 2, 3, SUB NOISE, FILTER 1, 2, MIX, LFO RATE, LINKS, FOLD, MORPH. **Filter** : OFF, ONDE, CIRCUITS. (Source le faisait déjà.) Pareil en verrouillant un pas.

À la souris, cliquez sur l’oscillateur voulu dans SOUND. Ouvrez MOD pour ses modulations.

**MATRIX** (MOD, la première page de l'onglet) : 1 Source, 2 le lien affiché, 3 Dest, 4 Amount, 5 Curve ; AUX est sur MOD:MOD 2, encodeur 5. **Delete + encodeur 1, 2, 3 ou 4 = le lien affiché supprimé** (`L5 deleted`), une entrée d'Undo ; les liens qui bougeaient son amount partent avec lui (`L5 deleted, +1 on its amount`). Un pas de SEQ tenu : Delete ôte le verrou, comme avant. Même geste sur la page MATRIX d'ONDE de CANOPÉE, POLLEN, SOURCE, RACINE et SPORE.

**Delete + l'encodeur d'un réglage** (sur toute page d'ONDE, ou sans page sur les huit premiers) = tous les liens vers ce réglage supprimés (`Cutoff: 3 links deleted`, ou `Cutoff: no link`) ; le réglage ne bouge pas, une entrée d'Undo.

**Les boutons de scène** montrent les patterns : vert = joue, vert clignotant = attend, ambre = rempli, éteint = vide. Tap court = le pattern et son son. Tenu plus d'une demi-seconde, ou dès qu'un encodeur tourne : c'est un lien, aucun pattern ne part. Avec Shift : seulement les liens. Select tenu affiche les deux (`A3 used`, `VLFO 3`).

**MUTATE et la justesse** (22/12) : un lien d'un VLFO (ou de RANDOM) vers PITCH reste un vibrato, un quart de demi-ton au plus ; avant, un seul MUTATE le poussait à 2 demi-tons en moyenne et le son devenait faux. Un lien déjà réglé plus loin n'est ni changé ni augmenté : baisse-le ou supprime-le dans MATRIX. Les enveloppes vers PITCH (zaps) restent libres.

**USER 1-8** (SOURCE 8) : encodeur 1 = l'emplacement, 2 = le fichier (dossier Documents/PushRack/Wavetables, puis les douze tables fournies ; chargé quand l'encodeur s'arrête), 3 = RND (un fichier au hasard), 4 = vider. L'OSC 1 prend la table si aucun oscillateur ne la joue. À la souris, ouvrez **SOURCE > MADE TABLES** ou **SETUP > SOUND** pour choisir une table. Un fichier disparu = ANALOG, sans erreur.

**+ATELIER 6/6 IMAGE**. De gauche à droite, Reading, Lasts, Contrast, Floor, Outline, Highest, In key et Sides. La rangée 8 commande la lecture, la boucle, GEN, MUTATE, Undo, Redo, l’effacement et le WAV. Sur la rangée 7, choisissez une table USER. Avec Shift, créez le son entier.

**FILTER 3/3**. Les encodeurs 3 à 5 choisissent le type de pli de chaque oscillateur. Les trois suivants règlent le type du mélange, sa place et la dose d’enveloppe. Velocity se règle à la souris.

**FILT DRIVE** (FILTER 3/3) : encodeur 1 = type de drive du filtre 1, 2 = du filtre 2 : SOFT>F (celui d'avant), F>SOFT, HARD>F, F>HARD, RECT, DIGI, SHAPE, FUZZ, FOLD, TUBE, STACK (`>F` avant le filtre, `F>` après). Drive (FILTER 1 / 2, encodeur 4) est un pourcentage, Shift + Drive son réglage fin. À la souris : ouvrez **AMP > DRIVE > Type and Place**.

**ARP** (SEQ 2/2) : 1 Arp on/off, 2 Mode (Up, Down, UpDown, Random, Played, et Chord : ATELIER est polyphonique), 3 Rate (1/4 à 1/32T), 4 Gate, 5 Octaves (1 à 3), 6 Hold, 7 Pattern. Il tourne sur l'horloge et le swing de Core (horloge arrêtée : seul, au tempo de Core). Record écrit les touches jouées, pas les notes de l'arpège. Un motif sur « dés » est retiré à chaque GEN. **ARP allumé, la séquence passe aussi par l'arpège** (21/12) : un pas de SEQ sonne comme la même touche tenue sur les pads (avant, le pas jouait sa note nue). ARP éteint, rien ne change.

**La mesure du rack** (21/12) : un pattern vide fait une mesure de la mesure de Core en 1/16 (12 pas en 3/4 et 6/8, 24 en 12/8). Un pattern qui existe garde sa longueur ; quand la mesure change en jouant, il repart du pas 1 sur cette barre.

**Session** : ses 32 patterns sont des clips ; le GEN et le MUTATE du rack (une scène tenue + New, + Shift + New) lui demandent un son.

**Un sample en table** : un WAV déposé sur la page (ou chargé par **SETUP > SOUND > Load A Sample**) devient la table GEN SAMPLE. **Page LIVE** : comme sur les autres machines, huit réglages sous la main quand aucune page n'est ouverte.

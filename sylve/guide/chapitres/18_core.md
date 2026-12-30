# Core — Session, Scales, la console

Trois pages de Core passent par-dessus la machine : **Session** (les scènes du rack et le style du rack), **Scales** (gamme, tonique, accordage) et **Volume** (la console). **Appui court = la page reste ; bouton tenu = un coup d'œil**, elle se ferme au lâcher. Note ferme tout.

## À la souris

Pour faire bouger un réglage d’une autre machine, appuyez sur **L**. Dans **ALL LINKS**, choisissez une source à gauche. Sous **Where it goes**, vérifiez la machine et la piste, puis cliquez sur le réglage. Retrouvez le lien dans **What is linked**. Depuis SÈVE, utilisez **+ LINK A SETTING**.

**SESSION** montre les scènes du rack. Chaque colonne représente une machine. Pour lancer une scène à la mesure, cliquez sur la flèche à gauche. Si une machine n’a pas de motif dans cette scène, elle continue à jouer son motif actuel ou reste silencieuse. Vérifiez sa colonne dans SESSION. Cliquez sur un motif pour le lancer ou l’arrêter. Glissez-le vers une autre scène pour le déplacer. **KEEP WHAT PLAYS NOW** garde ce que vous entendez dans la première scène vide. **BACK AS STORED** reprend les motifs mémorisés. **STOP ALL** les arrête.

- **SCENE > NAME + KEY** règle le nom et la tonalité. **FOLLOWS** choisit la suite, **MAKE** crée une variation et **ALL** règle le lancement et les macros. Ouvrez **SETS** pour retrouver un ensemble complet.
- Dans **PUSH CORE**, ouvrez **MIXER**, **SENDS** ou **EFFECTS**. Cliquez sur une voie. Dans **CHANNEL > INSERTS**, choisissez Family, Effect et Mix pour INSERT 1 et INSERT 2. Les quatre retours sont dans **EFFECTS**. **MASTER** traite la somme.
- Glissez le nom d’une machine sur une autre voie de cette page pour partager le volume. **SPLIT THEM APART** sépare les machines s’il reste des voies libres. Dans le tiroir **MIXER** du bas, glisser un nom échange les voies.
- Réglez la gamme dans **TEMPO > SCALE** et la synchronisation dans **TEMPO > CLOCK**. **GROUPS** réunit les voies. **MOVES > FOLLOWERS** suit leur niveau. **SETUP** regroupe l’enregistrement, les macros, le Push et la Launch Control.

**Les huit grands boutons de PUSH CORE**. De gauche à droite, Low, Mid, High, Filter, Drive, Width, Pan, Level.

## Session : le rack entier

Colonne = une machine (◄ ► = colonnes 9-16), pad = un de ses patterns ; boutons de scène = les scènes du rack (A1 … D8). La rangée au-dessus des pads = mute de la colonne. Device = vue rack / RACK MACRO. Retaper le pattern qui joue ne fait rien (Shift = le relancer). **Shift + Session = EVERYBODY ON THE BAR** (toutes les machines recalées sur la mesure).

**Scènes** : appui = sur la mesure ; Shift = tout de suite ; tenir 0,5 s = ranger ; Delete + scène = ses liens remis à plat (chaque machine garde ses patterns ; pour vider un pattern : Delete + scène sur la machine) ; **Duplicate + scène = une vraie copie** (Duplicate + Shift + scène = un lien) ; scène tenue + User + rangée au-dessus des pads = nom de rôle (INTRO, GROOVE, BUILD, DROP, BREAK, PEAK, OUTRO, AMBI) ; User seul = SETS (chapitre « Le live »).

**Le style du rack** : un GEN de tout le rack d'un coup, dans un genre.

| Geste                       | Effet                                                               |
| --------------------------- | ------------------------------------------------------------------- |
| Shift + New tenu + rangée 1 | FOREST, FULL-ON, GOA, DARKPSY, HI-TECH, PSYCHILL, DOWNTMPO, AMBIENT |
| Shift + New tenu + rangée 2 | DUB, TECHNO, HRDTECHN, TEKNO, TRIBE, HARDTEK, HARDCORE, ACID        |
| Shift + New tenu + rangée 8 | Un des 8 derniers GEN du rack (pour revenir à un bon tirage)        |
| Scène tenue + Shift + New   | GEN dans cette scène, sans la lancer (préparer la suivante)         |
| Select + pad d'une colonne  | KEEP : cette machine ne bouge plus aux GEN, MUTATE, ANCHOR du rack  |
| Undo                        | `UNDO rack GEN` ; le tempo et le METER du rack aussi                |

Chaque machine reçoit le style le plus proche du genre, sur la mesure.

**Le genre dans Browse** : sur toute machine, Browse, **encodeur 8 = le genre** ; la liste se réduit aux sons du genre, `? DICE` tire dans le genre, et le genre devient le style du GEN de la machine.

## Scales : gamme et tonalité

| Pads / encodeurs | Rôle                                                                                                |
| ---------------- | --------------------------------------------------------------------------------------------------- |
| Rangée 8         | La gamme (6 pages par ◄ ► : 48 gammes)                                                              |
| Rangée 7         | Familles d'accordage : EQUAL, JUST, EDO, MAQAM, MAKAM, RAGA, GAMELAN, SCALA (Shift = avec sa gamme) |
| Rangées 4-5      | Affichage seul (les notes de la gamme)                                                              |
| Rangées 1-2      | La tonique (touches blanches / noires)                                                              |
| Encodeurs        | 1 gamme, 2 tonique, 3 TUNING (Delete = 12-TET), 4 HUMAN du rack, 5 HUMAN de la machine              |
| Boutons de scène | Mémoires de tonalité : tap = rappeler, tenu 0,5 s = ranger                                          |
| Undo             | La tonalité d'avant                                                                                 |

Tout le rack suit, sur la mesure. CANOPÉE transpose ses lignes au plus court ; BRUME glisse ses notes.

## La mesure du rack (21/12)

- **Tap Tempo tenu + encodeur TEMPO** = la mesure : 4/4, 3/4, 6/8, 12/8, 5/4, 7/8, puis on revient au début (à gauche : celle d'avant). L'écran la montre à côté du tempo ; `>3/4` = elle attend la barre (`METER 3/4   on the next bar`). Horloge en marche, elle change sur la barre suivante ; arrêtée, tout de suite. Gardée dans le patch (absente = 4/4) et dans les sets. Un appui isolé sur Tap ne change pas le tempo, sauf s'il suit un autre appui de moins de 2 s : tenir Tap pour tourner ne dérègle donc pas le tempo.
- **La mesure d'une scène** : Session, une scène tenue + Scales (la page KEY & TEMPO de la scène : 1 ROOT, 2 MOOD, 3 TEMPO, 4 RAMP, 5 TUNING), **encodeur 6 METER** : `keep`, puis 4/4 … 7/8 ; Delete + encodeur 6 (toucher ou tourner) = `keep`. Avant le 21/12, cet encodeur ne faisait rien. La scène change la mesure sur la barre où elle atterrit (horloge arrêtée : tout de suite). Une scène lancée hors de la barre (Shift + scène) prend sa mesure à la barre suivante.
- Suivent la mesure : scènes et chaînes sur la barre, transitions, sets, mutes, enregistrements, le numéro de mesure, le métronome (un clic par temps, plus aigu sur le 1). La règle des machines est dans « Ce qui est pareil partout ».

## Volume : la console

Pages (◄ ►) : VOLUME, SENDS, SENDS, PAN. Encodeur = la voie ; rangée 8 pressée = boost jusqu'à +6 dB. Octave = banques de voies. Bouton de machine tenu + encodeur = sa voie ; + scène = son niveau de scène. **Shift + Solo + bouton = CUE** (casque). Add Effect = INSERT du canal. Undo 16 niveaux.

**Groove par voie** (20/12) : Volume > Device > SENDS, encodeur 5 **GROOVE** (GLOBAL, STRAIGHT, MPC 54 / 58 / 62 %, SWING 8, SHUFFLE), 6 **SWING** (−100 à +100 %, relatif au gabarit ou au swing global ; Shift = 1 %), 7 **NUDGE** (−30 à +30 ms). La machine de cette voie joue sur sa propre horloge : la basse droite sous un charley qui swingue. Le micro-timing écrit par la machine s'ajoute au groove ; un NUDGE déplace aussi son changement de scène. Stop, horloge arrêtée = vide les queues de réverbe et d'écho.

| Onglet Device         | Contenu                                                                                    |
| --------------------- | ------------------------------------------------------------------------------------------ |
| EQ 1/2, 2/2           | EQ du canal (encodeur 6 = WIDTH) ; KILL                                                    |
| COMP, DUCK            | Compresseur ; le duck de la voie, son gate, et SC BUS (voir Le duck, plus bas)             |
| SENDS, BUSES, RETURNS | Envois, les 4 bus (A REVERB, B ECHO, C GRAINS, D SHIMMER ; TYPE dans BUSES), leurs retours |
| MASTER 1/3, 2/3, 3/3  | Le master ; CEILING en 2/3                                                                 |
| MIX 1/2               | 1 MUTE QUANT, 2 GLIDE, 3 ORDER, 4 **RACK NRG** (EACH / ALL / NONE)                         |

**Une machine garde sa voie.** Ajouter, enlever ou déplacer une machine dans Rack ne change plus la voie des autres : une nouvelle prend la première voie libre. Avec **ORDER** (RACK / FIXED), les machines sont rangées à nouveau, et volume, pan, envois, mute, solo, inserts, EQ, duck, groove et groupe suivent chacune. **Le filtre DJ d'une voie** est ici : Volume, Device, onglet EQ, encodeur 4 FILTER (ou XL, mode FILTRES).

**Le duck.** Le Duck de chaque machine et le DUCK de chaque voie ont la même course : 25 % = -3 dB, 50 % = -8, 75 % = -15, 100 % = -24. Le creux commence et finit sans clic.

- **Sous quoi on se creuse.** Volume, Device, onglet DUCK, appuyer encore jusqu'à **SC BUS**. Encodeur 1 **KEY** : le kick de FORÊT, une voie (CH 1 à 16), ou CLOCK, un coup par temps. La clé suit sa machine quand les voies sont rangées à nouveau. **DUCK+**, encodeur 1 SOURCE : le même choix pour une voie seule.
- **Combien de temps.** SC BUS, encodeur 3 **LENGTH** : KEY = aussi long que le kick sonne ; OWN = la frappe seule, puis le RELEASE de chaque machine ; 1/32 à 1/4 = sur le tempo, revenu avant la frappe suivante. Une session neuve part sur OWN, une ancienne garde KEY.
- **Quelle partie.** DUCK+, encodeur 7 **BAND** : FULL ; LOW, sous 250 Hz ; SUB, sous 120 Hz (la basse laisse la place au kick, son grain reste) ; MID, de 250 Hz à 2,5 kHz (une nappe laisse la place à une voix).
- Une machine qui a son propre Duck, sur une voie qui en a un aussi, se creuse deux fois. Le MIXER, à la souris, le dit : « its machine ducks too ».

Avec Device ouvert, la ligne 4 nomme **toujours** les huit onglets (le 5e s'appelle **REV BUS**) ; Select tenu ne la change pas. **Changer la réverbe** : Volume, Device, 5e bouton **REV BUS**, encodeur 1 = **TYPE** ; Gauche / Droite = les bus B, C, D.

**RACK NRG** : ALL = toutes les machines suivent l'ENERGY du rack (strip de Session) ; EACH = chacune la sienne ; NONE = aucune. Une machine neuve suit l'ENERGY du rack ; LUCIOLE la suit toujours.

## Nouveau du 09/12 (lot 0812F)

**Le GEN du rack, cible et graine**

| Geste (Session)                       | Effet                                                                                                  |
| ------------------------------------- | ------------------------------------------------------------------------------------------------------ |
| Shift + New tenu + rangée 7, pads 1-3 | Cible : NOTES / SOUND / ALL (pad blanc ; `TARGET ALL`). ALL = défaut = chaque machine sa propre TARGET |
| Shift + New tenu + encodeurs 1-4      | Les 4 chiffres d'une graine (`next seed #4F2A`) ; le prochain GEN du rack la prend, une fois           |
| Shift + New tenu + encodeurs 5-8      | Oublier la graine (les dés de Core)                                                                    |

- NOTES / SOUND : les machines qui ne savent pas faire l'un seul sont laissées et comptées (`GEN A3 #4F2A FOREST NOTES: 4 machines  (2 not NOTES)`). CHANT = NOTES ; DX7, CZ, PPG = SOUND. Une machine vide est remplie en entier.
- La cible est sauvée et rejouée avec l'historique (rangée 8).

**GEN dans une scène qui ne joue pas** (scène tenue + Shift + New) : toutes les machines à scènes écrivent cette scène sans la lancer, **maintenant aussi ROSÉE, BRUME (sans Voyage), ÉPINE, SÈVE, LUCIOLE**. ORAGE et RÉCOLTE sont sautées (`(n play only)`). RACINE et SPORE évitent le kick de FORÊT **de cette scène**. Dans une scène qui ne joue pas, FORÊT, RACINE, SPORE, CANOPÉE, CHANT n'écrivent que les notes.

**ORAGE et SENTIER suivent le style du rack** (transition du style ; style de morceau le plus proche).

**Duplicate tenu + scène + autre scène** = la 2e devient une vraie copie de la 1re (`SCENE A6: a copy of scene A2`) sur FORÊT, RACINE, SPORE, BRUME, ORAGE, ÉCORCE, ÉPINE, LIANE, LUCIOLE, RÉCOLTE (Undo de chacune). CANOPÉE, CHANT, ROSÉE, SÈVE : la carte seule, comme avant.

**Transitions** (corrections B3 à B8) :

- tap sur la scène visée (relâchée avant 0,35 s) = transition annulée ; **tenue** = éditer cette scène pendant que la montée continue (pads, New ; menu ouvert + un genre = changer de genre, `REPL`) ;
- Select + scène, ou le crossfader pris en pleine montée = la transition est annulée, la main gagne (`…, transition off`) ;
- Shift + scène tombe tout de suite, sans menu de transition (`TRANSITION: Shift + scene landed at once (none to it)`) ;
- pendant une transition, les chaînes de scènes attendent ; une scène relancée par la transition est bien comptée ;
- les messages longs passent en ligne 4 au lieu d'être coupés.
- L'ENERGY qui retombe sur la strip au drop (B9) est voulue : pas changée.

**Le genre de Browse est sauvé** avec le patch, par machine.

**CEIL** : doigt sur l'encodeur Master, plafond allumé = la ligne dit aussi ce qu'il prend (`CEIL -1.2dB`).

## Entrées, guitare, pads de genre

- **Entrée de l'extérieur** : une tranche qui reçoit une entrée de la carte (SETTINGS > « Card inputs to channels ») s'appelle « IN Audio » ; à la page Volume, sa ligne 3 montre « IN -12dB », « IN CLIP » ou « IN -- ». **Shift + Add Effect** = vue INPUT : pads 1-6 = accordeur (±1,3 cent mesuré), rangée 8 = niveau, encodeur 1 = **IN GAIN** (−∞..+24 dB, gardé dans le patch), Left / Right = autre entrée câblée. Recette complète : « Recettes », guitare ou micro.
- **Inserts Guitar** (dernière famille, encodeur 1) : GTR AMP (CLEAN / CRUNCH / LEAD, GAIN BASS MID TREBLE VOLUME, CAB et GATE dedans), GTR CAB (1X12 / 2X12 / 4X12, NEAR / FAR), GTR GATE.
- **Pad de genre** (Shift + New tenu, rangées 1-5, 35 genres : rangée 1 FOREST FULL-ON GOA DARKPSY HI-TECH PSYCHILL DOWNTMPO AMBIENT ; 2 DUB TECHNO HRDTECHN TEKNO TRIBE HARDTEK HARDCORE ACID ; 3 MENTAL ACIDCORE PROG DUBTECH HOUSE MINIMAL TRANCE TRIPHOP ; 4 FUNK DISCO DNB BREAKS HIPHOP AFRO IDM WORLD ; 5 JAZZ SWING CLASSIC ; légende fixe, la rangée du pad tenu) : le style du rack sans générer, et le tempo du genre (FOREST 155, FULL-ON 146, PSYCHILL 105, TECHNO 130, MENTAL 170, ACIDCORE 180…) si le tempo n'a pas été réglé à la main ; sinon Tap Tempo, New encore tenu. **Shift + Tap Tempo** = demi-tempo, encore = double.
- **Shift + Duplicate + scène + scène** : liens (la seconde joue les patterns de la première) ; sans Shift : copie.
- Undo du rack vide aussi les GEN espacés pas encore partis ; Shift + New tenu ne reste plus collé si on quitte Session.
- **Scales, encodeur 8** : QUANT OUT sur l'accord qui sonne (CHORD) ou sur la gamme (SCALE, défaut).

## Scènes, mutes et console, suite

**Scènes avec mutes**

| Geste (Session)      | Effet                                                            |
| -------------------- | ---------------------------------------------------------------- |
| Mute tenu + scène    | La scène range les mutes et solos des 16 voies ; encore = oublié |
| Shift + Mute + scène | SCENE MUTES ON / OFF (aussi au menu de Core)                     |
| Duplicate + scène    | Range aussi les mutes, quand SCENE MUTES est sur ON              |

Les mutes reviennent avec la scène, sur sa mesure (main, chaîne ou SENTIER) ; ce sont des mutes musicaux. Rack neuf : ON ; patch d'avant : OFF. Avant, Mute + scène lançait la scène.

**Chaîne de scènes à deux issues** : scène tenue sur Session, **encodeur 6 = B** (aucune, puis les scènes), **encodeur 7 = chance de A** (par 5 % ; 50 % au premier B ; 100 % = A seul). Le tirage se fait au début de la dernière passe. Un B efface le « ? ».

**DICE des macros du rack** : page RACK MACRO, **New** = les macros qui ont des cibles sont tirées entre 5 et 95 %, sur la mesure (horloge arrêtée : tout de suite ; New encore = annulé ; Undo de la page = retour).

**Crossfader du rack** (Shift + strip de Session ; XL MACROS fader 8) : toutes les machines à scènes glissent vers leur scène B ; SENTIER seul ne glisse pas.

## Parcours d'essai

1. **Coup d'œil.** Tenir Scales, lâcher. _Attendu :_ la page se ferme ; appui court = elle reste.
2. **Style du rack.** Session, Shift + New tenu + FOREST. _Attendu :_ tout le rack change sur la mesure.
3. **Revenir.** Shift + New tenu + rangée 8, pad 2. _Attendu :_ le GEN d'avant revient.
4. **KEEP.** Select + pad de RACINE, puis GEN TECHNO. _Attendu :_ RACINE ne bouge pas.
5. **Préparer une scène.** Scène B1 tenue + Shift + New. _Attendu :_ B1 se remplit sans partir.
6. **Undo.** _Attendu :_ `UNDO rack GEN`.
7. **Genre dans Browse.** FORÊT, Browse, encodeur 8 DARKPSY, `? DICE`.
8. **Gamme.** Scales, rangée 8, une gamme d'une autre page ; Undo.
9. **Accordage.** Rangée 7 MAQAM avec Shift. _Attendu :_ une gamme et un accordage arabes.
10. **Mémoire de tonalité.** Ranger la tonalité sur la scène 1, en changer, tap sur 1.
11. **HUMAN.** Encodeur 4. _Attendu :_ le rack moins raide.
12. **CUE.** Volume, Shift + Solo + bouton de BRUME. _Attendu :_ BRUME au casque.
13. **Boost.** Presser fort la rangée 8 sous une voie. _Attendu :_ jusqu'à +6 dB tant qu'on presse.
14. **RACK NRG.** MIX 1/2 encodeur 4 ALL, strip de Session. _Attendu :_ toutes les machines montent ensemble.
15. **EVERYBODY ON THE BAR.** Shift + Session. _Attendu :_ tout se recale.
16. **Copie de scène.** Duplicate + A1 + A2, modifier A2. _Attendu :_ A1 ne change pas.
17. **Cible NOTES.** Shift + New tenu + rangée 7 pad 1, puis GEN du rack. _Attendu :_ les lignes changent, les sons de FORÊT, RACINE, CANOPÉE, ROSÉE, BRUME restent.
18. **Graine.** Noter `#....` d'un bon GEN ; plus tard Shift + New tenu + encodeurs 1-4 sur ces chiffres, puis scène + Shift + New. _Attendu :_ le même GEN (si le rack est dans le même état).
19. **GEN dans une autre scène.** A1 joue ; A3 tenue + Shift + New. _Attendu :_ rien ne bouge ; A3 lancée = toutes les machines neuves, ROSÉE et BRUME comprises.
20. **Copie de scène à scène.** Duplicate tenu + A2 + A6, retoucher RACINE en A6. _Attendu :_ `SCENE A6: a copy of scene A2` ; A2 intacte.
21. **Transition annulée.** Lancer une transition vers A5, tap sur A5. _Attendu :_ annulée.
22. **Éditer la scène visée.** Transition vers A5, tenir A5 et toucher un pad. _Attendu :_ la montée continue, la scène A5 est retouchée.
23. **Genre sauvé.** Browse de FORÊT, genre DARKPSY ; sauver, rouvrir. _Attendu :_ Browse revient sur DARKPSY.
24. **CEIL.** CEILING allumé, rack fort, doigt sur Master. _Attendu :_ `CEIL -x.xdB`.
25. **Mutes de scène.** Couper RACINE, Mute tenu + A2 ; rendre RACINE ; lancer A2. _Attendu :_ RACINE se coupe sur la mesure.
26. **Deux issues.** A1 tenue, encodeur 6 sur A3, encodeur 7 à 50 %, A1 chaînée vers A2. _Attendu :_ après A1, tantôt A2, tantôt A3.
27. **Groove par voie.** Volume > Device > SENDS, voie de FORÊT, GROOVE MPC 58 %. _Attendu :_ FORÊT swingue, RACINE reste droite.
28. **DICE des macros.** RACK MACRO, New. _Attendu :_ les macros bougent sur la mesure ; Undo les rend.

## Pièges

- Par-dessus Session, Volume ou Scales, la plupart des boutons ne vont plus à la machine.
- Un GEN, un MUTATE ou un ANCHOR du rack change toutes les machines sauf celles en KEEP (l'écran dit combien sont gardées).
- Duplicate + scène copie ; pour un lien, Duplicate + Shift + scène.

## Suiveurs d'enveloppe sur Core (lot1512, 15/12)

Volume > Device > **RETURNS 3/3 = AMP** : encodeur 1 choisit AMP 1-4, 2 From (une machine, VOX, INPUT, MASTER, un bus),
3 Attack, 4 Release, 5 Gain, 6 Thresh, 7 Band, 8 Curve (les courbes « - » font baisser). Puis **MOD tenu sur Volume +
pad 1-4 de la rangée 7 + tourner un retour, un envoi ou un réglage de bus** = ce réglage suit AMP n (ex. : le retour de
réverbe qui baisse sous le kick de FORÊT, sans câble). Rien de réglé = rien ne tourne (patchs d'avant au bit).

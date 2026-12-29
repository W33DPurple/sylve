# CHANT — la mélodie

**Ce que c'est.** CHANT écrit, transforme et joue une phrase de 1 à 64 pas, et en tire une contre-mélodie (ou une réponse : ANSWER) et une basse. Elle suit les accords de CANOPÉE et les garde en mémoire. **Elle n'a aucun son** : elle joue les machines choisies dans **It plays**, CANOPÉE au départ. **Dans tes genres** : le lead psy, le riff goa ou acide, la mélodie lente du psychill.

| Machine choisie                    | Ce qu'il reçoit                                                      |
| ------------------------------- | -------------------------------------------------------------------- |
| Synthé mono (Minimoog, SH-101…) | la mélodie (avec `Bass` allumé : la basse, s'il n'y a pas de RACINE) |
| Synthé poly (CANOPÉE, Juno…)    | la mélodie et la contre-mélodie                                      |
| RACINE                          | la basse déduite (`Bass`, ROOT au départ)                            |
| SPORE, SOURCE                   | la mélodie (SPORE la crie, SOURCE la chante)                         |

Si le Push affiche `NOSYNTH:add/MACH`, ouvrez MACHINE et tournez l’encodeur 1, `Plays`. **It plays** permet de répartir les parties entre douze machines au maximum. **Au départ** : 32 scènes vides, `EMPTY  New=GEN` / `Browse=PHRASE`.

## À la souris

- Cliquez sur **It plays** pour ouvrir **WHO PLAYS IT**. Cochez les points de **MELODY**, **COUNTER** et **BASS** en face des machines à jouer. Faites défiler avec la molette ou les flèches. Si une partie reste muette, ouvrez la machine choisie et chargez un son.
- Dans **SONG**, réglez le niveau de chaque partie. M la coupe et S l’isole. Dans **STEPS**, cliquez pour écrire ou effacer une note, puis tournez la molette pour changer sa hauteur. **PHRASES** montre les phrases.
- Glissez sur les numéros de pas pour limiter **VARY**, **ANSWER**, **INVERT** ou **FILL** à un passage. Cliquez sur un numéro pour retrouver toute la phrase. **CONTINUE** propose une suite. **AGAIN** en propose une autre. **KEEP** garde celle qu’on entend.
- **SOURCE** règle les trois parties, **MOD** le jeu et le toucher, **GEN** la mélodie et FLOW, **SEQ** la lecture. **SETUP** permet de copier une phrase ou de l’enregistrer en MIDI.

**Les huit grands boutons**. De gauche à droite au départ, Octave, Glide, Vibrato, Late Off-beats, Legato, Counter, Expression, Transpose.

## Les boutons

**Note** : 64 pads = clavier dans la gamme (ambre = fondamentale de l'accord, jaune = notes de l'accord, bleu ciel = gamme, blanc = note jouée, rose = contre-mélodie) ; Shift + pad = ornement ; pression = vibrato ou brillance. Rangée du bas = 8 transformations sur la mesure : VARY, ANSWER, SEQ + (Shift = SEQ -), INVERT, RETRO, RHYTHM, THIN, FILL. Encodeurs : Octave, Glide, VibRate, Feel, Legato, Counter, Express, Transp (synthé jumelé : 2-3 = Cutoff, Reso). Strip = ENERGY ; Shift + strip = bend. Repeat tenu + pad = roulement.

**Clip** : rangées 8-5 = 32 pas par page (2 pages) ; rangées 4-1 = clavier ; encodeurs sans pas tenu = notes de la rangée (Shift = octave) ; Record arrêté = saisie pas à pas.

**Track** : colonnes 1-3 = MELODY, COUNTER, BASS (mute, solo, niveau ; Mute et Solo tenus agissent aussi). Encodeurs : Mel Lvl, Counter, BassLvl, Ctr Mode, Synth <, Synth >, Ctr Out, Bass (Shift + 1-3 = octave des parties).

**Device**

| Onglet / page                  | Encodeurs 1 à 8                                                                               |
| ------------------------------ | --------------------------------------------------------------------------------------------- |
| SOURCE 1/3 PHRASE              | Octave, Transp, Fit (OFF / STRONG / ALL), Follow, From, Vowel, Sing, Energy                   |
| SOURCE 2/3 PARTS               | Mel Lvl, Counter, **Ctr Mode**, Ctr Oct, Bass (OFF / ROOT / LINE), BassLvl, Bass Oct, Ctr Out |
| **SOURCE 3/3 ANSWER**          | Answer, Intrval, Delay, Silence, Chance, CtrSide                                             |
| FILTER, AMP, FX              | Ceux du synthé joué (l'onglet saute sur la machine jumelée)                                   |
| MOD (3 pages)                  | Press, VibRate, Express, Bend, Glide, Ornamnt, OrnSpeed, VelCurve ; CV IN ; CV OUT            |
| SEQ 1/3                        | Length, Divisn, Feel, Rotate, Legato, StepOrn, Next, Times                                    |
| SEQ 2/3 CLIP, 3/3 STEP         | PAGE, LEN, REST, TIE, OCT, Layout, Rows ; le pas tenu                                         |
| MACHINE                        | Plays, Synth <, Synth >, CtrSide, Twin, MORPH, Rate, AutoStor                                 |
| + STYLE 1/5                    | Style, Density, Keep, Seed, Mut Kind, Length, Divisn, Mutate                                  |
| + STYLE 2/5 AUTO               | Every, Chance, Mode, Trig, Mut Kind, Leash, Home, Chaos                                       |
| **+ STYLE 3/5 GEN**            | Hook, Repeat, Motion, Range, Space, Tension, Groove, Liberte                                  |
| **+ STYLE 4/5 KEEP**           | RHYTHM, NOTES, HOOK, FORM, ENDING, -, -, History                                              |
| **+ STYLE 5/5 FLOW**           | Flow, Lock, Steps, Fill, Spread, Bias, Chord, Jump                                            |

## Régler le GEN avant de le tirer

**+ STYLE 3/5 GEN** (l'onglet + STYLE, puis ► deux fois). La page reste ouverte : règle, Shift + New, écoute, re-règle. Tourner ne change jamais la phrase qui joue : c'est le prochain GEN qui l'entend. **FREEDOM = encodeur 8, seul** (la même valeur que Shift + New tenu + encodeur 8).

| Encodeur  | De … à …         | Ce que ça change au prochain GEN                                                             |
| --------- | ---------------- | -------------------------------------------------------------------------------------------- |
| 1 Hook    | short … long     | la longueur du hook : un quart de section, jusqu'à deux sections qui se répondent             |
| 2 Repeat  | new … same       | de la matière neuve à chaque section, ou le hook redit tel quel                              |
| 3 Motion  | steps … leaps    | la ligne va par degrés, ou par sauts                                                         |
| 4 Range   | small … wide     | l'écart entre la note la plus basse et la plus haute                                         |
| 5 Space   | full … airy      | nombre de notes, silences, respirations, durée des notes                                     |
| 6 Tension | calm … tense     | les notes fortes dans l'accord, ou à côté                                                    |
| 7 Groove  | strt … sync      | les notes sur le temps, ou en syncope                                                        |
| 8 Liberte | 0 à 100 %        | FREEDOM                                                                                      |

Un cran = 5 %, avec Shift 1 % ; l'encodeur s'arrête sur `normal`. Tout à `normal` : le style et sa recette tels quels.

**+ STYLE 4/5 KEEP** : ce qui reste au prochain GEN, et au MUTATE. RHYTHM ou NOTES : le même réglage que Keep (page 1), l'un ou l'autre. **HOOK** : le premier quart de la phrase reste note pour note (joué ou corrigé à la main compris), et le GEN écrit la suite avec lui. **FORM** : l'ordre des sections du dernier GEN. **ENDING** : le dernier quart reste. HOOK et ENDING gardent aussi la longueur et la division.

**History** (KEEP, encodeur 8) : les 32 dernières phrases de GEN et MUTATE, `3/12` ; tourner rejoue celle d'avant ou d'après, sur la mesure, avec les réglages GEN et KEEP qu'elle avait. Une phrase jouée ou corrigée à la main y entre avant d'être remplacée ; Undo revient aussi. L'historique n'est pas dans le patch, les pages GEN et KEEP oui. Chaque réglage des pages GEN et KEEP a son Undo : il revient seul, la phrase reste.

**Comment GEN écrit** : un hook (un rythme entier de la recette et un dessin de notes), redit avec ses notes, ses accents et ses glissés, déplacé en bloc sur l'accord du moment. Les autres sections sont faites avec lui : même début et autre fin, montée d'un degré, tête redite, contraste tiré du hook (en retard, renversé, étiré), relance d'un riff ou cadence d'une chanson. GEN écrit 24 phrases (jusqu'à 56) et garde l'une des quatre meilleures ; celles qui n'ont pas de hook, errent, ont un trou ou finissent en l'air sont écartées. **CANOPÉE ou des accords joués** : la phrase suit leur progression. **Sans accord** : elle reste sur l'accord de la tonique, comme la contre-mélodie et la basse dérivée (avant, elle suivait une progression que personne ne jouait).

**GEN après GEN** : le rythme des quatre dernières phrases est écarté quand le style en a un autre. TECHNO, TEKNO, HARDTEK et DARKPSY mettent une section à l'octave dans une phrase sur deux, ORIENT a ses ornements et sa seconde abaissée en descendant vers la tonique, LATIN et AFRO un glissé de temps en temps. **FREEDOM** (encodeur 8 de GEN) écrit aussi des notes qui ne viennent pas à chaque tour (une chance de 60 à 80 %, ou un tour sur deux), et des roulements en fin de section en FULL-ON, DARKPSY, HI-TECH, HARDTEK et ACIDCORE ; à 0, la phrase est la même à chaque tour.

**New touche aussi le rythme** : MUTATE en ALL bouge les hauteurs du hook et, à partir de 25 % de Mutate, une chose de son rythme : une note un pas plus loin, une coupée en deux, deux liées ; une deuxième retouche à partir de 60 %. Le même changement partout où le hook revient. L'une des huit dernières phrases ne revient pas. Ton riff doit garder son rythme : `Mut Kind` sur NOTES.

## FLOW : la mélodie qui se fabrique toute seule

**+ STYLE 5/5 FLOW** : une boucle de tirages au sort lue par un quantizer, comme une Turing Machine. Elle joue à la place de la phrase, dans la gamme et sur l'horloge, avec les rythmes du style. AUTO (2/5), lui, transforme la phrase toutes les N boucles.

| Encodeur | De … à …         | Ce que ça change, dès la note suivante                                                                  |
| -------- | ---------------- | ------------------------------------------------------------------------------------------------------- |
| 1 Flow   | OFF, ON, PHRASE  | ON : FLOW seul. PHRASE : il part de la phrase écrite, qui dérive. OFF : la phrase telle quelle          |
| 2 Lock   | 0 à 100 %        | 0 : toujours neuf. 50 % : environ une note change par tour. 100 % : la boucle est figée                 |
| 3 Steps  | 2 à 64           | la longueur de la boucle (Shift = par 4) ; 12 ou 15 décalent la boucle contre la mesure                 |
| 4 Fill   | 0 à 100 %        | le nombre de notes ; 50 % = les figures du style, 0 = silence, 100 % = chaque pas                       |
| 5 Spread | 0 à 100 %        | l'étendue ; 0 = une seule note. En PHRASE, 50 % = les intervalles écrits                                |
| 6 Bias   | -100 à +100 %    | vers le grave ou vers l'aigu                                                                            |
| 7 Chord  | 0 à 100 %        | l'attraction vers les notes de l'accord, d'abord sur les temps                                          |
| 8 Jump   | 0 à 100 %        | par degrés, ou par sauts jusqu'à l'octave                                                               |

**Moduler** : les huit sont des cibles comme les autres (MOD tenu + encodeur, CV IN, l'onglet LINKS, LIVE). La boucle garde ses tirages et refait ses notes à chaque pas : même figée, un LFO sur Bias, Spread ou Fill s'entend tout de suite, et la boucle revient quand il s'arrête.

**Les gestes** : **Shift + New** tire une autre boucle, **New** en change une partie (la dose est Mutate) ; en ON la phrase écrite ne bouge pas, en PHRASE ces gestes la transforment comme d'habitude. **Shift + Record** (CAPTURE) garde ce que FLOW vient de jouer, deux mesures ou la longueur de la boucle, dans la phrase de la scène ; Undo rend l'ancienne, qui est aussi dans History. Si tu as joué au clavier dans les deux dernières mesures, CAPTURE prend ton jeu, comme avant. FILL tenu ajoute des notes. Division, Feel et Legato (SEQ), le swing, Fit, la contre-mélodie, ANSWER et la basse dérivée s'appliquent à FLOW ; Density non (c'est Fill).

**Son hasard pour les autres machines** : dans LIENS, CHANT a deux sources de plus, « Hasard de FLOW » (la tension de la dernière note, 0 à 1) et « Porte de FLOW » ; au Push, `CHA FLOW` et `CHA FL.G` ; sur les prises, CV OUT `FLOW` et `FLOWGATE`.

Les réglages sont dans les scènes, le projet et Undo. Chaque scène a sa boucle, sauvée avec le projet.

**+ STYLE, les pads** : les 31 styles d'un coup, sans flèche ni page, à la même place que sous Shift + New (une seule carte). Le style courant est blanc, les autres ont la couleur de leur famille. Toucher un pad choisit le style (sans écrire de phrase) et l'écran dit son nom et sa famille, par ex. `STYLE: JAZZ (jazz)`.

| Rangée (du bas) | Pads                                                                                                                                                                             |
| --------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1               | SONG, PSY LEAD, TECHNO, ARPEGGIO, AMBIENT, DEEP, LO-FI, DOWNTMPO                                                                                                                 |
| 2               | La sorte de MUTATE que New fera (Mut Kind, comme l'encodeur 5) : ALL, NOTES, RHYTHM, ACCENTS, FILL, OCTAVES, ORNAMENT (un patch d'avant : ALL en dernier) ; la courante en blanc |
| 3               | GOA, ACID, TEKNO, HRDTECHN, FULL-ON, DARKPSY, HI-TECH, PSYCHILL                                                                                                                  |
| 4               | TRIBE, HARDTEK, HARDCORE, FOREST, MENTAL, ACIDCORE, FREE, FUNK                                                                                                                   |
| 5               | Pads 1-2 : JAZZ, CLASSIC ; pads 3-8 : AGAIN, GEN, COUNTER, FIT, PRESS, ORNAMENT                                                                                                  |
| 6               | Le mode de la contre-mélodie                                                                                                                                                     |
| 7               | La chaîne des phrases                                                                                                                                                            |
| 8               | Pads 1-2 : CONTINUE, KEEP (ils étaient en rangée 5) ; pads 3-7 : SWING, DNB, LATIN, AFRO, ORIENT (sous Shift + New : rangée 5, pads 3-7)                                                                         |

Familles : **chill** bleu (SONG, AMBIENT, DEEP, LO-FI, DOWNTMPO, PSYCHILL), **psy** vert (PSY LEAD, ARPEGGIO, GOA, FULL-ON, DARKPSY, HI-TECH, FOREST), **techno** rouge (TECHNO, TEKNO, HRDTECHN, TRIBE, HARDTEK, HARDCORE), **acid** jaune (ACID, MENTAL, ACIDCORE), **jazz** mauve (FREE, FUNK, JAZZ, CLASSIC, SWING). Sur cette page, les rangées 1-4 ne sont plus un clavier.

## ANSWER : la réponse dans les silences

Avec **Ctr Mode = ANSWER** (SOURCE 2/3 encodeur 3, ou Track encodeur 4), la contre-voix se tait pendant la mélodie et **répond dans ses silences**.

| Encodeur (SOURCE 3/3) | Valeurs               | Effet                                                                                                                    |
| --------------------- | --------------------- | ------------------------------------------------------------------------------------------------------------------------ |
| 1 Answer              | ECHO, PHRASE, TONIC   | ECHO = reprend ce qui vient d'être chanté ; PHRASE = 3-4 notes à elle ; TONIC = descend vers la fondamentale de l'accord |
| 2 Intrval            | 11 valeurs            | L'écart avec la mélodie                                                                                                  |
| 3 Delay               | 3 valeurs (ECHO seul) | Jusqu'où l'écho remonte                                                                                                  |
| 4 Silence             | 1/2 BEAT, 1 BEAT…     | **Le silence le plus court auquel elle répond**                                                                          |
| 5 Chance              | 0-100 %               | La chance qu'elle réponde                                                                                                |
| 6 CtrSide             | SAME / OTHER          | De quel côté sort la réponse (le même réglage que MACHINE enc. 4)                                                        |

- **Un CHANT neuf** (depuis le 08/12) est réglé PHRASE et Silence 1/2 BEAT : dès Ctr Mode = ANSWER, il répond.
- **Un CHANT d'avant** garde ECHO et 1 BEAT : il ne répond **presque jamais** (muet sur 17 styles sur 20, les silences du GEN durent un demi-temps). Mets `Silence` sur 1/2 BEAT.
- Tourner ces réglages hors du mode ANSWER : `Intrval: heard in Ctr Mode ANSWER`.
- ANSWER ne se verrouille pas sur un pas, n'a pas de voie d'automation, et PAGE MUTATE / DICE ne le touche pas ; MOD et LIVE le prennent.

**31 styles** : SONG, PSY LEAD, TECHNO, ARPEGGIO, AMBIENT, DEEP, LO-FI, DOWNTMPO ; GOA, ACID, TEKNO, HRDTECHN, FULL-ON, DARKPSY, HI-TECH, PSYCHILL ; TRIBE, HARDTEK, HARDCORE, FOREST, **MENTAL** (phrases acides qui marchent et se répondent), **ACIDCORE** (le riff 303 martelé), **FREE** (aucun cadre de genre : tous les rythmes et tous les intervalles), **FUNK** (riff en doubles croches à contretemps, court), **JAZZ** (ligne bebop : croches qui courent, par degrés, swing), **CLASSIC** (cantabile : notes longues, par degrés), **SWING** (electro swing : riffs courts et syncopés de cuivres des années 30, en croches swinguées, notes répétées, notes bleues), et depuis le 25/12 **DNB** (ligne trouée et anticipée sur le break), **LATIN** (montuno : l'accord brisé, anticipé presque à chaque temps), **AFRO** (en triolets de croches, une figure de deux temps qui tourne), **ORIENT** (chant par degrés, appoggiatures, trilles, glissés).

**Sous-genres tirés par la graine** : dans chaque style sauf FREE, chaque GEN tire un sous-genre (aucun réglage) et l'écran le dit (`GEN JAZZ BOSSA`, `GEN JAZZ BALLAD SAX`). JAZZ : BEBOP, BALLAD (noires et blanches, de l'espace), BOSSA (croches droites anticipées), MODAL (un accord, des quartes), BLUES (riff I-IV-V, notes bleues). CLASSIC : BAROQUE, ROMANTIC, MINIMAL (ostinato d'arpège). FUNK : RIFF, GHOST, CLAV. DEEP : DEEP, DISCO, PIANO. SWING : RIFF, CLARINET, SHOUT. DNB : LIQUID, JUNGLE, NEURO. LATIN : MONTUNO, SAMBA, BOLERO. AFRO : KORA, HIGHLIFE, AFROBEAT. ORIENT : MAQAM, TAKSIM, DABKE. SONG : VERSE, CHORUS, FOLK. ARPEGGIO : UPDOWN, BROKEN, THREES. AMBIENT : DRIFT, BELLS, CHORALE. HRDTECHN : STOMP, RAVE, SIREN. PSYCHILL : FLOAT, DESERT, DUB. TRIBE : ROUND, CLIMB, DRUMMY. HARDTEK : BOUNCE, SIREN, CHOP. HARDCORE : STAB, ANTHEM, RATTLE. FOREST : TWITCH, CREEP, CALL. MENTAL : WALK, ASK, SPIN. ACIDCORE : HAMMER, SLIDER, OCTAVE. LO-FI : BOOMBAP, JAZZY, SOUL. DOWNTMPO : CHILL, TRIPHOP, CINEMA. TECHNO : HYPNO, DUB, STAB. TEKNO : ROUND, BOUNCE, LEAP. ACID : 303, SQUELCH, JUMP. Les rolls psy ont chacun leurs figures : PSY LEAD (ROLLING, GALLOP, SPARSE), GOA (RUN, TRIPLET, ACIDIC), FULL-ON (GALLOP, OFFBEAT, OCTAVE : jamais les figures de PSY LEAD), DARKPSY (STUTTER, CRAWL, TRIPLE), HI-TECH (TRIPLE en trois contre quatre, ZAP, SPIRAL).

**Instrument tiré** (JAZZ, FUNK, LO-FI, sur un CHANT neuf) : le GEN tire aussi un instrument, l'écran dit `GEN JAZZ SAX`, `TRUMPET` ou `VIBES`, et la phrase est écrite pour lui. Sax et trompette respirent (un silence d'un demi-temps au moins toutes les 2 mesures pour le sax, toutes les mesures et demie pour la trompette) et restent dans leur registre ; vibraphone : notes d'un temps au plus, sans liaison. **CANOPÉE choisie** : le son qui joue la mélodie devient cet instrument (Winds pour sax et trompette, Mallet pour le vibraphone), au niveau du son qu'il remplace ; CANOPÉE affiche `CHANT > SAX on S1`, son Undo revient au son d'avant ; sa page GEN, Keep sur SOUND, garde ton son. **ROSÉE** qui suit CHANT (FOLLOW) : la voix V1 prend un son proche (DRONES soufflé, ou BIA en METAL pour le vibraphone), `CHANT > SAX on V1`, sauf une voix en KEEP. Une fois par GEN, rien ne bouge pendant que la phrase joue. POLLEN et SOURCE ne suivent pas.

**Notes chromatiques** : selon le sous-genre, GEN écrit des approches d'un demi-ton (bebop, clarinette, jazzy), des notes bleues (blues, funk, swing, boom bap) et des appoggiatures chromatiques (romantique, baroque), toujours résolues sur une note de la gamme juste après. Aucune dans les styles psy, techno et acid. Fit ALL les ramène dans l'accord (c'est son rôle) ; Fit OFF et STRONG les laissent (l'attraction des temps 1 et 3 ne touche plus une note chromatique).

**Shift + New tenu** : l'écran dit `GEN: r1/3/4/5=style r2=kind E8=LIB`. Un pad des rangées 1, 3, 4 ou 5 (pads 1-2) = GEN dans ce style (la carte du tableau plus haut) ; la rangée 2 = un MUTATE de cette sorte ; l'encodeur 8 = FREEDOM. ◄ ► décalent encore les styles d'une rangée (de 8), on n'en a plus besoin.

**Density** (page + STYLE, encodeur 2) : elle s'entend **tout de suite** sur la phrase qui joue, sans rien réécrire. À 50 % (point neutre, fixe), la phrase joue telle qu'écrite. En dessous, les notes faibles (hors des temps forts, douces) se taisent d'abord ; à 0 % il reste le quart le plus fort. Au-dessus, des répétitions et des notes de passage remplissent les trous, les places fortes d'abord ; à 100 %, chaque pas joue. Au **GEN**, elle règle aussi combien de notes la phrase reçoit ; dès 75 %, les styles en croches (AMBIENT, PSYCHILL, JAZZ, CLASSIC) écrivent en doubles croches. Une phrase générée à 20 % et laissée à 20 % s'amincit donc deux fois. Un patch d'avant dont Density n'était pas à 50 % garde l'ancien comportement (Density pour le prochain GEN seulement) jusqu'à ce qu'on la tourne.

**GEN écrit dans le format de Length et Divisn** : tourne-les, puis GEN. Les styles riff bouclent avec une relance en 4e mesure. Les temps forts suivent la division (1/8, 1/8T, 1/32).

**La mesure du rack** (21/12) : GEN, RHYTHM et CONTINUE comptent en temps de la mesure de Core ; plus de note posée entre deux croches de triolet. Les quatre sections d'une phrase font des temps entiers : en 3/4 (et 5/4, 7/8) la phrase fait 4 mesures, en 6/8 deux. **3/4** : la cadence tombe sur le 1 de la dernière mesure. **6/8, 12/8** : le temps est une noire pointée ; les styles en triolets ou en noires et les roulements (psy, acid, techno, funk) écrivent en croches, trois par temps, jamais en doubles croches ; le swing n'est pas ajouté (un 6/8 swingue déjà) ; la cadence va sur le 2e temps pointé (6/8) ou le 3e temps (12/8). Le métronome et la force des temps suivent la mesure.

**Browse** : jusqu'à 20 pages, une phrase par style (13 neuves du 08/12, dont MENTAL et ACIDCORE) ; `? DICE` en fin de page. **User** = la phrase en cours (la Density n'est plus gardée avec elle : son point neutre reste 50 %).

**Gestes propres**

| Geste                                          | Effet                                                         |
| ---------------------------------------------- | ------------------------------------------------------------- |
| New (phrase vide)                              | GEN                                                           |
| Shift + New tenu + rangée 2                    | MUTATE : ALL, NOTES, RHYTHM, ACCENTS, FILL, OCTAVES, ORNAMENT |
| Record (Play en marche)                        | Enregistre ; la 1re note fait le début ; overdub ensuite      |
| Record tenu + scène                            | Enregistre dans cette scène                                   |
| Quantize / Quantize tenu + scène               | Recale la phrase / grille du Quantize                         |
| Double                                         | Double la phrase                                              |
| Pas tenu + pas plus loin / + Shift + autre pas | Liaison / plage que la rangée du bas transforme seule         |
| Accent + pas tenu                              | Accent du pas                                                 |
| Duplicate + Clip                               | Copie les pas vers une autre machine                          |
| Shift + Accent tenu                            | FILL entendu, jamais écrit                                    |

## Nouveau du 09/12 (lot 0812F)

- **ANSWER sur 22 styles sur 22** : sur une phrase dense (aucun silence assez long), la réponse joue sur le dernier temps d'une mesure sur deux, par-dessus la mélodie, à 85 % de vélocité, avec Chance. ECHO reprend la note d'une mesure plus tôt. Les phrases à silences répondent comme avant. Un vieux patch répond donc au moins sur les phrases denses ; pour les autres, `Silence` 1/2 BEAT.
- **SLIDE** : pas tenu + encodeur 8 = off / ON / LOCK / ON+LOCK ; **LOCK = les verrous du pas glissent jusqu'à ceux du pas suivant** (ou vers la valeur du réglage), les réglages à crans ne glissent pas. Le glissé s'arrête à la fin de la note.
- **Conditions** : FILL, !FILL, PRE, !PRE ajoutées après les autres.
- **Fixed Length tenu + New = figer les dés** : ce que les conditions et probabilités ont décidé à la dernière passe est écrit dans les pas (`BAKE: N steps written` ; `BAKE: play it a pass first` ; `BAKE: no dice on this pass`). Une entrée d'Undo.
- Duplicate + scène + autre scène : CHANT ne copie que la carte.

## Nouveau du 15/12 (lot 1512, verrous)

- **Une condition par verrou** : note tenue + **Fixed Length** + encodeur d'un réglage verrouillé = la condition de ce verrou (la liste de COND, le même compteur de passes ; « - » = toujours). Fixed Length + VEL / RATCH (encodeurs des attributs) fait de la vélocité / du ratchet de la note un verrou à condition (la note revient à son défaut ; revenir à « - » le lui rend). Ligne 4 : la condition sous l'encodeur (« 1:2 », « x4 2:2 ») ; le pad de la note clignote. BAKE (Fixed Length + New) fige les dés des verrous. Un réglage sans verrou : « no lock (turn first) ». Le ratchet décidé à la première frappe vaut pour toute la note.

## Parcours d'essai

Prérequis : CHANT joue une CANOPÉE avec un son. Play en marche.

1. **État vide.** _Attendu :_ `EMPTY  New=GEN`, aucun son.
2. **Générer.** Shift + New. _Attendu :_ une phrase sur la mesure, jouée par CANOPÉE.
3. **Style.** Pad 2 (PSY LEAD), pad 5 (AMBIENT). _Attendu :_ doubles croches serrées ; notes longues liées.
4. **Varier.** New ×3, Delete + New. _Attendu :_ même rythme, autres notes ; puis l'original.
5. **Varier par sorte.** Rangée 2, pad 3 (RHYTHM). _Attendu :_ rythme neuf en 2e moitié.
6. **Transformer.** RETRO, INVERT, THIN, FILL ; Undo après chacun.
7. **ENERGY.** Strip vers le bas puis le haut. _Attendu :_ seuls les temps forts, puis tout revient.
8. **Jouer à la main.** Pads ambre et jaunes ; Shift + pad ; appuyer fort ; Shift + strip.
9. **Enregistrer.** Scène 2 vide, Record, 2 mesures, Record ; Quantize ; Double.
10. **Pas.** Clip, VEL, PROB 50 %, RATCH, SLIDE ; Delete + pas.
11. **Verrou.** Pas tenu + SOURCE enc. 1 à +1. _Attendu :_ cette note saute d'une octave.
12. **Contre-mélodie.** SOURCE 2/3 Ctr Mode `3RD DN`, Ctr Out ON. _Attendu :_ tierces dessous.
13. **Coller aux accords.** Fit ALL. _Attendu :_ moins de frottements.
14. **Le synthé depuis CHANT.** FILTER : Cutoff et Reso de CANOPÉE.
15. **Continue.** + STYLE rangée 8 pad 1. _Attendu :_ `CONTINUE: KEEP, AGAIN or UNDO`, puis `PROPOSAL: keep?` tant qu'elle joue.
16. **Scènes.** Trois phrases, alterner, enchaîner ; MORPH 4.
17. **Browse.** Page PSY LEAD, 1er bouton. _Attendu :_ `PSYLEAD1`.
18. **Basse déduite.** RACINE de l'autre côté. _Attendu :_ la fondamentale deux octaves sous ; LINE = une basse qui suit.
19. **Modulation.** MOD tenu + Cutoff. _Attendu :_ oscille à VibRate.
20. **CAPTURE.** Une mesure de silence, jouer, Shift + Record. _Attendu :_ la phrase boucle.
21. **Sens de lecture.** Double + bouton 2, puis 3.
22. **Chaîne « ? ».** 1 tenue + Shift + 2. _Attendu :_ 2 ou 3 au hasard.
23. **Scène vide en deux appuis.** Pendant une phrase, scène vide. _Attendu :_ `empty, press again to go` ; Shift + scène vide le demande aussi.
24. **Styles neufs.** + STYLE, rangée 3 pad 2 (ACID), Shift + New. _Attendu :_ glissés et sauts d'octave.
25. **CHANT joue SPORE.** _Attendu :_ `plays SPORE`, SPORE crie la phrase.
26. **Riffs.** TRIBE, HARDCORE. _Attendu :_ deux riffs différents.
27. **ANSWER neuf.** CHANT neuve, GEN ACID, Ctr Mode ANSWER. _Attendu :_ 3-4 notes répondent dans chaque respiration (trop bavard ?).
28. **ANSWER d'un vieux patch.** Ouvrir un patch d'avant le 08/12, Ctr Mode ANSWER : rien ; SOURCE 3/3 `Silence` 1/2 BEAT. _Attendu :_ les réponses arrivent.
29. **TONIC.** Answer TONIC pendant que CANOPÉE change d'accord. _Attendu :_ la réponse descend vers la nouvelle fondamentale.
30. **Chance.** Chance 40 %. _Attendu :_ réponses rares, changeantes.
31. **GEN au format.** SEQ 1/3 Length 32, Divisn 1/8, Shift + New. _Attendu :_ une phrase de 32 pas en croches, accents sur les temps.
32. **MENTAL.** + STYLE rangée 4 pad 5 (MENTAL), à 190 bpm, sur une SPORE. _Attendu :_ une phrase acide qui marche et se répond.
33. **Accord gardé.** CANOPÉE en FOREST, l'arrêter. _Attendu :_ CHANT reste sur le dernier accord entendu.
34. **Basse vers une réplique.** Coller un Taurus, `Bass` ROOT, sans RACINE. _Attendu :_ le Taurus joue la basse, rien ne double.
35. **ANSWER sur une phrase dense.** GEN HI-TECH, Ctr Mode ANSWER, Silence 1 BEAT. _Attendu :_ une note répond en fin de mesure 2 et 4, par-dessus la mélodie ; gêne-t-elle ?
36. **SLIDE LOCK.** Note 1 verrou Cutoff bas, note 2 haut ; note 1 tenue + encodeur 8 LOCK. _Attendu :_ le filtre glisse jusqu'à la note 2, coupé au relâché ; gênant en staccato ?
37. **Figer les dés.** Notes à PROB 50 %, une passe, Fixed Length tenu + New. _Attendu :_ `BAKE: N steps written`.
38. **Instrument JAZZ.** CHANT neuve avec CANOPÉE dans It plays, + STYLE rangée 5 pad 1 (JAZZ), Shift + New. _Attendu :_ `GEN JAZZ … SAX` (ou TRUMPET, VIBES) ; CANOPÉE dit `CHANT > SAX on S1` et joue un sax ; des respirations dans la phrase.
39. **Density en direct.** + STYLE encodeur 2 de 50 à 10 %, puis 90 %. _Attendu :_ la phrase s'éclaircit, puis se remplit, sans être réécrite ; à 50 % elle revient telle quelle.
40. **SWING.** + STYLE rangée 8 pad 3, Shift + New. _Attendu :_ riffs courts de cuivres en croches swinguées.
41. **Le hook revient.** + STYLE, SONG, Shift + New cinq fois. _Attendu :_ un début qu'on reconnaît quand il revient, une montée au milieu, une fin.
42. **Page GEN.** + STYLE 3/5, Hook à `short`, Repeat à `same`, Shift + New ; puis Motion à `leaps`. _Attendu :_ rien ne bouge en tournant, le GEN suivant est plus répété, puis plus sautillant.
43. **KEEP HOOK.** Un GEN qui plaît, + STYLE 4/5, HOOK sur KEEP, Shift + New trois fois. _Attendu :_ le premier quart ne bouge pas, la suite change et le reprend.
44. **History.** + STYLE 4/5, encodeur 8 vers la gauche. _Attendu :_ `5/8 GEN SONG FOLK`, la phrase d'avant sur la mesure.
45. **Avec CANOPÉE.** Quatre accords qui tournent, deux tours, puis GEN sur CHANT. _Attendu :_ le hook se déplace avec les accords.
46. **FLOW.** + STYLE 5/5, Flow ON, Lock 0, puis 50, puis 100 %. _Attendu :_ jamais deux fois pareil, puis une boucle qui bouge peu à peu, puis la même à chaque tour ; OFF rend la phrase.
47. **FLOW modulé.** Lock 100 %, MOD tenu + encodeur 6 (Bias) avec un LFO lent. _Attendu :_ la boucle monte et descend sans attendre son début.
48. **Garder.** Un passage de FLOW qui plaît, Shift + Record, Flow OFF. _Attendu :_ `FLOW KEPT in A1: 32 steps`, la phrase le rejoue ; Undo rend l'ancienne.

## Pièges

- Si deux synthés jouent la mélodie, retirez un point dans WHO PLAYS IT.
- Une RACINE choisie reçoit la basse, pas la mélodie, tant que `Bass` n'est pas OFF.
- Un appui sur la scène qui joue ne l'arrête pas (la case « rien » de Session).
- Une scène vide demande un 2e appui dans les 2 s pendant qu'une phrase joue, avec ou sans Shift.
- RETRO retourne la phrase une fois ; REVERSE (Double + bouton 2) change seulement le sens de lecture.
- Energy ne revient pas avec Undo.
- Select + Record tenu 1 s = `BOUNCE: none on CHANT` (il n'arme plus Record) ; Fixed Length + New fige les dés.

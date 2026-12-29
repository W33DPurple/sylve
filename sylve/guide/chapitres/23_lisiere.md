# LISIÈRE — quatre sons d'ATELIER à jouer

**Ce que c'est.** ATELIER fabrique un son, LISIÈRE en joue quatre ensemble. Chaque piste est un **son complet** d'ATELIER (ses liens, ses courbes, ses tables USER / DRAWN / GEN, ses six effets), avec sa séquence de 1 à 64 pas. **Trente-deux scènes** changent d'un coup les quatre sons, les quatre séquences, les mutes et les volumes.

**Au départ elle est vide** : quatre pistes sans son ni notes, silence, aucune charge. Sur le Push, GEN et MUTATE laissent les pistes vides. À la souris, GEN peut créer le son et les notes de la piste vide ouverte.

**Brancher** : Core l'entend sans câble. Prises MIX L / R et une paire par piste, potard LEVEL ; V/OCT et GATE par piste, MOD IN 1-4, CV OUT 1-2.

## À la souris

- Ouvrez **TRACKS**. Cliquez sur **PICK A SOUND** pour remplir une piste vide ou choisissez un son dans **ATELIER SOUNDS**. **GEN MAKES** choisit les notes, le son ou les deux. Double-cliquez sur le volume ou le panoramique pour le rétablir. M coupe la piste, S l’isole.
- Dans **NOTES**, cliquez pour écrire ou retirer la dernière note jouée. Un clic droit ouvre ce pas. Dans **SCENES**, cliquez sur une des 32 scènes pour la lancer à la mesure. Le clic droit permet de mémoriser, copier, vider ou enchaîner une scène.
- Dans **FILTER > FILTERS**, les deux listes Type se terminent par **LP 24**. Sous **FILTER > DRIVE**, comparez SOFT > FILTER et FILTER > SOFT dans **Type and Place**. Le premier sature avant le filtre, le second après. Montez Drive pour entendre la différence.
- **AMP > SOUND ENV** règle le volume de la piste. Dans **AMP > FILTER ENV**, allongez Attack et montez Filter 1 pour éclaircir la note après son départ. Réglez Filter 2 séparément. **SOURCE > FOLD** plie chaque oscillateur ou le mélange sous **FOLD THEM ALL TOGETHER**. Pour le mélange, choisissez Type et Place puis montez Amount.
- **FX** donne six effets par piste. **PLAY** agit sur les quatre pistes. **SETUP > SOUND > Edit It In ATELIER** renvoie le son pour le modifier. Sur le Push, dans **FILTER 3/3 DRIVE**, les encodeurs 7 et 8 règlent MixType et FoldPos.

**Les huit grands boutons**. De gauche à droite au départ, Volume, Cutoff, Resonance, Decay, Release, Sound Macro 1, Effects, Pan.

## La remplir

1. Dans ATELIER, ouvrez la liste à côté de **SEND**. Sur le Push, utilisez **+ATELIER**, encodeur 5. Choisissez la bonne LISIÈRE puis la piste 1 à 4 ou **First empty**.
2. Cliquez sur **SEND**. Le son remplace celui de la piste indiquée, même si une autre piste est ouverte. Avec **First empty**, si les quatre pistes sont pleines, rien ne change.
3. Avec **ALL**, la piste sélectionnée reçoit le son. Pour viser la première vide, réglez **SEND to** sur EMPTY dans **+LISIERE**, encodeur 8.
4. Ou **Browse** dans LISIÈRE : la liste est celle d'ATELIER (`User` range un son, d'un côté comme de l'autre).

**Undo** ramène le son d'avant. **Shift + bouton de piste = RETURN** : le son repart dans ATELIER pour être retouché, puis SEND le ramène.

## Les boutons

| Geste                         | Ce que ça fait                                                                                     |
| ----------------------------- | -------------------------------------------------------------------------------------------------- |
| Rangée du bas 1-4             | la piste choisie                                                                                   |
| Rangée du bas 5-8             | mute des pistes 1-4, sur la barre ; Shift : tout de suite ; encore pendant que ça clignote : annulé |
| Shift + 1-4                   | RETURN : le son retourne dans ATELIER                                                              |
| Delete + 1-4, Delete + Browse | INIT : la piste (la choisie, avec Browse) vidée, son et notes ; un Undo rend tout                  |
| Solo tenu + 1-4               | solo de la piste, sur la barre ; Shift : tout de suite. Mute tenu + 1-4 : son mute                 |
| Duplicate + piste + piste     | la première copiée sur la deuxième                                                                 |
| Scène, tap                    | la scène, sur la barre ; Shift ou horloge arrêtée : tout de suite ; encore : annulée               |
| Delete + scène                | la scène vidée ; celle qui joue garde ses sons et perd ses notes                                   |
| Duplicate + scène             | la scène qui joue copiée là ; Duplicate + scène + scène : la première sur la deuxième              |
| Scène tenue + scène           | la chaîne : la première mène à la seconde ; encore : défaite                                       |
| Scène tenue + encodeurs 1, 2  | sa scène suivante, son nombre de barres                                                            |
| Bande tactile                 | le Filter de PLAY (ouvert au milieu), même reprise que RACINE ; il reste où tu le laisses ; Undo   |
| Shift + bande tactile         | bend de la piste choisie, deux demi-tons de chaque côté ; lâcher = retour                          |
| Note                          | le clavier de la piste ; ◄ ► = piste d'avant / d'après                                             |
| Note, encore                  | **les quatre pistes** : deux rangées de pads chacune, dans sa couleur, la 1 en haut ; encore : une |
| In / Out                      | l'oscillateur, la paire de VLFO ou l'emplacement d'effet de la page ; ailleurs, la piste           |
| Shift + Delete                | ALL OFF : tout ce qui est tenu, gardé par HOLD ou arpégé                                           |
| Shift + Accent tenu           | FILL                                                                                               |
| Clip                          | les pas (rangées 8-5) et le clavier (rangées 4-1)                                                  |
| Clip, encodeurs               | aucune page ouverte : la note des huit pas de la rangée touchée en dernier ; Shift : l'octave      |
| Record                        | les touches s'écrivent dans les pas ; une prise = un Undo                                          |
| Double                        | la séquence deux fois plus longue (64 pas au plus)                                                 |
| New / Shift + New             | MUTATE / GEN de la piste choisie (une ligne neuve : deux mesures, quatre en CHILL, DUB et AMBIENT ; le son arrive au niveau des trois autres) |
| Delete + New                  | la piste comme au dernier SEND, Browse ou GEN                                                      |
| Undo / Shift + Undo           | 16 niveaux, sons et notes ; Redo                                                                   |

Ce que touchent New et Shift + New se choisit sur **SEQ, encodeur 4** : `NOTES` (au départ), `SOUND` ou `ALL`.

## Les encodeurs

Aucune page ouverte, pour la piste choisie : **Volume, Cutoff, Reso, Decay, Release, Snd M1, FX MIX, Pan** (LIVE permet d'en remplacer).

Sur le Push, la première page de **PLAY** agit sur les quatre pistes. Les deux suivantes sont MIX et DUCK. Tout est neutre au départ ; **Delete + encodeur** y revient. Les sons gardés dans les scènes ne bougent pas.

| Enc. | Nom     | Effet                                                                            |
| ---- | ------- | -------------------------------------------------------------------------------- |
| 1    | Filter  | filtre DJ : à gauche il coupe l'aigu, à droite le grave                          |
| 2    | Space   | une réverbe sur le mélange (MIX, pas les sorties de piste)                       |
| 3    | Drive   | saturation, volume compensé en partie                                            |
| 4    | Density | à gauche les pas faibles tombent, à droite la dernière note revient sur les vides |
| 5    | Length  | durée des notes des séquences, de /8 à x8                                        |
| 6    | Bright  | le cutoff des quatre sons                                                        |
| 7    | Tail    | leurs relâchements                                                               |
| 8    | Octave  | les séquences, -2 à +2 octaves                                                   |

Page suivante, **MIX** : les quatre volumes, les quatre pans.

**Les autres pages** portent les noms d'ATELIER, pour la piste choisie : SOURCE (niveaux et positions ; un oscillateur ; son unisson ; SUB NOISE), FILTER (1, 2, DRIVE), AMP (AMP ENV, FILTER ENV, MOD ENV 3, MOD ENV 4), FX (emplacement, effet, mix, FX MIX, puis ses réglages), MOD (VLFO, macros Snd M1-8, CV IN, CV OUT), SEQ (la séquence ; **ARP** : arpégiateur de la piste, HOLD en 6, **accord sous un doigt** en 8), +LISIERE (ECO, voix, legato, glide, SEND to). La matrice, les courbes et les tables se règlent dans ATELIER. Une piste vide n'affiche pas de faux réglages : elle dit quoi faire.

**Clip** marche comme dans ATELIER : tap sur un pas vide = la dernière note jouée, dans la gamme de Core (rien de joué encore = la tonique) ; pas tenu + touches = ses notes ; pas tenu + encodeurs = NOTE, VEL, GATE, PROB, COND, SLIDE (une page ouverte : les verrous) ; pas tenu + un pas plus loin = TIE.

## Les scènes

- **Même son** dans les deux scènes : la note tenue et l'écho continuent.
- **Même son, réglages différents** : il glisse en 40 ms.
- **Autre son** : il entre pendant que l'ancien s'éteint (0,35 s).
- **Scène vide** : mêmes sons, aucune note. C'est la façon de commencer une nouvelle partie.

Le rack la pilote comme les autres machines : Session (scènes, arrêt de la séquence), GEN / MUTATE / ANCHOR, énergie, fill, transitions, gel, panique, crossfader, copie de pas d'une machine à l'autre. Les mutes sont aussi sur le Launch Control.

## La façade

Sur l’ancienne façade, les huit touches de scène montrent une banque à la fois. Sur la page à la souris, ouvrez **SCENES** pour voir les quatre banques ensemble.

## La charge

Une piste vide ou mutée ne coûte plus rien une fois sa queue finie. Quatre sons complets coûtent cher : surtout les effets (six par piste, c'est trop pour quatre pistes) et les filtres de circuit joués en accords. Garde deux ou trois effets par piste. Le GEN de LISIÈRE ne tire que des effets légers, 8 voix au plus, et ni MS-20 ni WASP ; un son venu d'ATELIER (SEND, Browse) garde tout.

**ECO** (+LISIERE, encodeur 1), pour les quatre pistes d'un coup : 4 voix par piste au plus, les 3 premiers effets de la chaîne (les autres affichent « ECO cut » sur la page FX), les filtres de circuit en mono dans chaque voix (l'unisson perd sa largeur, les effets gardent la leur), MS-20 et WASP joués par le filtre SEM, l'ancien son d'un changement de scène éteint en 0,12 s. Les sons gardés dans les scènes ne changent pas : ECO coupé, ils sont comme dans ATELIER.

# LISIÈRE — quatre sons d'ATELIER à jouer

**Ce que c'est.** ATELIER fabrique un son, LISIÈRE en joue quatre ensemble. Chaque piste est un **son complet** d'ATELIER (ses liens, ses courbes, ses tables USER / DRAWN / GEN, ses six effets), avec sa séquence de 1 à 64 pas. **Huit scènes** changent d'un coup les quatre sons, les quatre séquences, les mutes et les volumes.

**Au départ elle est vide** : quatre pistes sans son ni notes, silence, aucune charge. Elle attend tes sons ; GEN et MUTATE n'en inventent jamais dans une piste vide.

**Brancher** : Core l'entend sans câble. Prises MIX L / R et une paire par piste, potard LEVEL ; V/OCT et GATE par piste, MOD IN 1-4, CV OUT 1-2.

## La remplir

1. Choisis la piste dans LISIÈRE (rangée du bas, boutons 1-4).
2. Dans ATELIER : **SEND**, avec `LISIERE` (ou `ALL`) comme cible (+ATELIER, encodeur 5). Le son arrive sur la piste choisie, avec ses effets, à la place de celui qu'elle avait. **+LISIERE, encodeur 8, SEND to = EMPTY** : il va sur la première piste vide, sans rien remplacer (toutes pleines : la piste choisie).
3. Ou **Browse** dans LISIÈRE : la liste est celle d'ATELIER (`User` range un son, d'un côté comme de l'autre).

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

Ce que touchent New et Shift + New se choisit sur **PAS, encodeur 4** : `NOTES` (au départ), `SOUND` ou `ALL`.

## Les encodeurs

Aucune page ouverte, pour la piste choisie : **Volume, Cutoff, Reso, Decay, Release, Snd M1, FX MIX, Pan** (LIVE permet d'en remplacer).

**PLAY**, première page de MACHINE, joue les quatre pistes d'un coup. Tout est neutre au départ ; **Delete + encodeur** y revient. Les sons gardés dans les scènes ne bougent pas.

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

**Les autres pages** portent les noms d'ATELIER, pour la piste choisie : SOURCE (niveaux et positions ; un oscillateur ; son unisson ; SUB NOISE), FILTRE (1, 2, DRIVE), AMP (AMP ENV, FILTER ENV, MOD ENV 3, MOD ENV 4), FX (emplacement, effet, mix, FX MIX, puis ses réglages), MOD (VLFO, macros Snd M1-8, CV IN, CV OUT), PAS (la séquence ; **ARP** : arpégiateur de la piste, HOLD en 6, **accord sous un doigt** en 8), +LISIERE (ECO, voix, legato, glide, SEND to). La matrice, les courbes et les tables se règlent dans ATELIER. Une piste vide n'affiche pas de faux réglages : elle dit quoi faire.

**Clip** marche comme dans ATELIER : tap sur un pas vide = la dernière note jouée, dans la gamme de Core (rien de joué encore = la tonique) ; pas tenu + touches = ses notes ; pas tenu + encodeurs = NOTE, VEL, GATE, PROB, COND, SLIDE (une page ouverte : les verrous) ; pas tenu + un pas plus loin = TIE.

## Les scènes

- **Même son** dans les deux scènes : la note tenue et l'écho continuent.
- **Même son, réglages différents** : il glisse en 40 ms.
- **Autre son** : il entre pendant que l'ancien s'éteint (0,35 s).
- **Scène vide** : mêmes sons, aucune note. C'est la façon de commencer une nouvelle partie.

Le rack la pilote comme les autres machines : Session (scènes, arrêt de la séquence), GEN / MUTATE / ANCHOR, énergie, fill, transitions, gel, panique, crossfader, copie de pas d'une machine à l'autre. Les mutes sont aussi sur le Launch Control.

## La façade

Dans l'écran : les quatre pistes (son, famille, style, niveau, pas) et les huit scènes. Clic sur une piste = choisie ; clic sur un pas = écrit avec la dernière note jouée, ou effacé ; clic sur une scène = sur la barre (Shift : tout de suite, clic droit : son menu). Dessous, volume, pan, M, S et prises de chaque piste. À droite, l'éditeur : toutes les pages du Push à la souris, avec GEN, MUTATE, BACK, RETURN, BROWSE, INIT, UNDO, REDO.

## La charge

Une piste vide ou mutée ne coûte plus rien une fois sa queue finie. Quatre sons complets coûtent cher : surtout les effets (six par piste, c'est trop pour quatre pistes) et les filtres de circuit joués en accords. Garde deux ou trois effets par piste. Le GEN de LISIÈRE ne tire que des effets légers, 8 voix au plus, et ni MS-20 ni WASP ; un son venu d'ATELIER (SEND, Browse) garde tout.

**ECO** (+LISIERE, encodeur 1), pour les quatre pistes d'un coup : 4 voix par piste au plus, les 3 premiers effets de la chaîne (les autres affichent « ECO cut » sur la page FX), les filtres de circuit en mono dans chaque voix (l'unisson perd sa largeur, les effets gardent la leur), MS-20 et WASP joués par le filtre SEM, l'ancien son d'un changement de scène éteint en 0,12 s. Les sons gardés dans les scènes ne changent pas : ECO coupé, ils sont comme dans ATELIER.

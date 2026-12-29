# POLLEN — le nuage de grains

**Ce que c'est.** POLLEN joue un son en grains (5 ms à une seconde) rejoués en nuage, ou l'**étire** en nappe (STRETCH). Chaque touche = un nuage à sa hauteur (do 4 = tel quel). Faite sur CANOPÉE (SON 1 / SON 2, séquenceur, arpège, patterns, FREEZE, MOD, inserts, envois) ; Engine : GRAINS d'abord, puis tous les moteurs de CANOPÉE. **Dans tes genres** : le granulaire rythmique tekno (SYNC 1/16), la nappe étirée psychill et ambient, la voix en poussière.

**Au départ** : vide ; Shift + New, Browse (sons de GRAINS) ou Engine. La graine par défaut est CHOIR.

## À la souris

- Ouvrez **CLOUD**. À gauche, choisissez la source puis **GRAINS** ou **STRETCH**. Glissez sur l’onde de côté pour choisir le passage, vers le haut pour disperser les grains. La molette règle leur taille.
- Maintenez **FREEZE** pour rester au même endroit ou **REVERSE** pour lire à l’envers. Un clic droit garde le geste. **THEY STAY** le fait pour tous les gestes. Ouvrez **SOURCE > WHAT IT EATS** pour changer ce que lit le nuage.
- Dans **CHORDS**, cliquez sur un pas pour écrire le dernier accord. La molette change l’accord. Retrouvez les notes dans **LINE**, **MELODY** et **DUO**. **SOURCE > TWO SOUNDS** règle les deux sons.
- Dans **AMP > ENVELOPE**, Attack, Decay, Sustain et Release règlent le volume. Allongez Release pour laisser résonner les notes. Dans **FILTER > SECOND FILTER, ANY MODEL**, choisissez un des 26 modèles ou OFF. Essayez CLEAN 24, baissez Cutoff et montez Amount sous **SECOND FILTER ENVELOPE**. Réglez son Attack, Decay, Sustain et Release pour ouvrir le filtre sans changer la durée des notes.
- Dans **AMP > DRIVE + FOLD**, choisissez Type et Place pour chaque effet. PRE agit avant le filtre, POST après. Montez Drive, puis Amount dans FOLD. Velocity accentue le pli sur les notes fortes. **FX > INSERTS** donne deux effets. Réglez Family, Effect, Place et Mix pour chacun. **MOD** règle les mouvements et **SEQ** la séquence.

**Les huit grands boutons**. De gauche à droite au départ, Position, Spray, Grain Size, Density, Pitch, Scan, Cutoff, Reverb Amount.

## Ce qu'elle mange

**FROM** (SOURCE, ou l'onglet `+GRN`) :

- **SEED**, neuf graines : VOICE, CHOIR, BELLS, STRINGS, GLASS, WIND, METAL, PLUCK, BEATS (synthèses de la maison).
- **Une machine du rack, sans câble** : FORÊT, RACINE, CANOPÉE, CHANT, ROSÉE, BRUME, ORAGE, RÉCOLTE, SPORE, ou VOX IN (le micro d'ORAGE). Pas FRICHE, POLLEN, SOURCE ni LIANE. Elle garde les dernières secondes (environ 8 s à 48 kHz, 4 s à 96 kHz) ; POSITION 0 = maintenant. Au-dessus de 70 % d'IN GAIN, un genou doux arrondit l'entrée.
- **FILE** : clic droit > SON 1 / SON 2, un WAV (huit secondes au plus), gardé avec le patch.
- Si la machine se tait **2 s et au moins la durée en mémoire** (environ 8 s), POLLEN joue la graine du style (`NO>SEED`, `NO SIGNL`) ; elle repasse dessus dès que la machine rejoue.
- **FREEZE** fige la mémoire ; le nuage figé est gardé avec le patch.

## Les boutons

**Note** : rangées 1-7 = clavier dans la gamme. **Rangée 8 tenue = huit gestes** : FREEZE, SWARM, DUST, STRETCH, REVERSE, SHIMMER, SCATTER, STUTTER ; Shift + pad = il reste, **et revient avec le patch** (FREEZE et son nuage compris). Pression = plus dense, grains plus courts. Strip = **POSITION** (elle reste) ; Shift + strip = bend (tous les moteurs). Encodeurs : Position, Size, Density, Spray, Pitch, Scan, Shape, Seed. Rangée du bas = celle de CANOPÉE (2 LAYOUT ; 7 SEQ sur la mesure).

**Device** : les pages communes sont celles de CANOPÉE. Pages de GRAINS (dans SOURCE, FILTER, AMP et `+GRN`) :

| Page    | Encodeurs 1 à 8                                                                                           |
| ------- | --------------------------------------------------------------------------------------------------------- |
| CLOUD   | Position, Spray, Size, Density, Pitch, Jitter, Octave, Reverse                                            |
| SOURCE  | From, Seed, Freeze, In Gain, Scan, Drift Rt, Drift, Sync (FREE, 1/8, 1/16, 1/32)                          |
| GRAIN   | Shape, Spread, Cutoff, Reso, Tune, Level                                                                  |
| AMP     | Attack, Decay, Sustain, Release                                                                           |
| STRETCH | Mode (GRAINS / STRETCH), puis en STRETCH : Factor (x8-x50), Window, Smear, Pos, Pitch, Spread, Mode, Seed |

**STRETCH** : une seconde de FORÊT devient près d'une minute de nappe. Smear 0 = reconnaissable, 1 = lisse et flou. Strip = Pos. Gestes : FREEZE = la tête s'arrête, REVERSE, STRETCH = x50, SCATTER = Smear 1. Changer Window en jouant = un petit trou.

**Générer** : les 31 styles de CANOPÉE. Graines par style : TEKNO, TRIBE, HARDTEK, HARDCORE = BEATS, METAL, VOICE frappés ; HI-TECH = sans VOICE ; PSYCHILL = CHOIR, GLASS, STRINGS longs ; AMBIENT = sans STRINGS ; GOA = METAL, BELLS, VOICE ; DARKPSY = METAL, WIND à l'envers ; TECHNO = STRINGS, METAL hachés ; HOUSE et DISCO = STRINGS, CHOIR ; FUNK = PLUCK, BEATS ; JAZZ, SWING, LOFI = PLUCK, longs ; CLASSIC = STRINGS, très longs ; WORLD = PLUCK, BELLS ; AFRO = BELLS, PLUCK ; DNB = CHOIR, GLASS, longs ; BREAKS = BEATS, VOICE ; FREE = GLASS, METAL, BELLS, de toutes les tailles. En GRAINS, les grains sautent les silences de la graine (VOICE en a entre ses mots). STRETCH souvent en AMBIENT, PSYCHILL, DARKPSY, DOWNTMPO, DUB, jamais dans les styles durs ; un STRETCH tiré par GEN s'en va au suivant, celui que tu as choisi reste. **GEN ne change jamais FROM.** New = MUTATE.

**Loin vers l'aigu.** Deux ou trois octaves au-dessus de do 4, les grains restent propres : ils lisent une copie du son faite pour ça, sans les reflets durs d'avant. Une touche tenue pendant que tu en joues d'autres garde ses grains. Avec Sync, une touche frappée entre deux coups de l'horloge sonne tout de suite si le coup vient de passer, sinon au suivant ; même très courte, elle sonne toujours. Scan à 0 laisse le nuage là où il était arrivé ; un GEN le ramène à Position.

**Les réglages qui attendent.** Freeze et In Gain agissent sur une machine, VOX IN ou un fichier, pas sur une SEED ; Factor, Window et Smear en STRETCH ; Size, Density, Spray, Jitter, Octave, Sync et Shape en GRAINS ; Drift Rt une fois Drift monté. Tournés hors de leur place, l'écran le dit (`no effect, …`).

**Undo** : 10 niveaux.

**Ce qui vient de CANOPÉE** (20/12, même module) : **Record** écrit la séquence (en Note comme en Clip ; Shift + Record = la boucle libre) ; le **filtre de couche** (FILTER, dernière page LAYER FILTER : Model, Cutoff, Reso, KeyTrk, Env) ; la page **FILT DRIVE** d'Onde ; avec `Target` NOTES, Shift + New ne touche jamais au son ; un son tiré par le GEN reste à son niveau (`GEN: -3 LU (crests)` s'il reste bas). Dans ATELIER, choisissez **POLLEN** puis **SOUND 1** ou **SOUND 2** à côté de SEND. Cliquez sur **SEND**. Ce son passe sur ONDE. Avec ALL, le son édité reçoit le transfert. Undo le reprend. L'instrument tiré par le GEN de CHANT ne touche pas POLLEN.

**La mesure du rack** (21/12, même code que CANOPÉE) : GEN, MUTATE, les accords, LOWER et +MELO écrivent une mesure de la mesure de Core (12 pas en 3/4 et 6/8, 24 en 12/8), posée par rôle. Une séquence qui existe garde sa longueur ; quand la mesure change en jouant, elle repart du pas 1 sur la barre ; à un RATE autre que NORMAL, POLLEN se recale sur la barre.

## Nouveau du 09/12 (lot 0812F)

- **MENTAL et ACIDCORE** : page 3 des styles (►►), pads 1-2 ; environ 2 LU sous les autres styles.

## Parcours d'essai

Prérequis : Play, une CANOPÉE ou une FORÊT qui joue.

1. **Graine.** Shift + New.
2. **Manger une machine.** FROM = FORET, une touche.
3. **POSITION.** Strip.
4. **Pression.**
5. **FREEZE.** Tenir FREEZE, muter FORÊT ; Shift + FREEZE.
6. **Gestes.** SWARM, DUST, STRETCH, SHIMMER, STUTTER.
7. **SYNC 1/16.**
8. **Style dur.** TEKNO.
9. **Machine muette.** FROM = RACINE, RACINE arrêtée. _Attendu :_ après environ 8 s de silence, `NO>SEED`, la graine joue.
10. **Fichier.** Clic droit > SON 1.
11. **SYNC sur grains longs.** AMBIENT, 1/32. _Attendu :_ sans bond de volume.
12. **STRETCH.** Factor x20, Smear 0 puis 1.
13. **STRETCH figé.** FREEZE tenu.
14. **Geste gardé.** Shift + FREEZE, sauver, rouvrir le patch. _Attendu :_ le nuage figé revient, FREEZE allumé.
15. **Entrée forte.** IN GAIN 90 % sur FORÊT. _Attendu :_ plus fort sans écrêter.
16. **Graines GOA.** GEN GOA ×4. _Attendu :_ METAL, BELLS ou VOICE, jamais WIND.
17. **Refus.** FROM : chercher FRICHE. _Attendu :_ pas dans la liste.
18. **MENTAL.** ►►, pad 1. _Attendu :_ un nuage dur au tempo ; un peu plus bas que les autres styles.

## Pièges

- La strip est la POSITION, pas le morph de CANOPÉE (MORPH reste dans MACHINE).
- Le nuage figé est gardé avec le patch ; la mémoire, non.
- La graine attend environ 8 s de silence, pas 2 s.
- En STRETCH, loin de do 4 avec Smear bas, ça peut battre un peu.

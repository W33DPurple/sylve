# LIANE — la polyrythmie qui relie les machines

**Ce que c'est.** LIANE fait jouer les autres. Quatre **lianes** comptent les pulsations de Core et frappent toutes les _n_ (une sur 3, sur 4, sur 5, sur 7 : le rack roule en polyrythmie, comme le Subharmonicon). Chaque liane a **huit pas** (allumés ou non, une note chacun) ; **CHAOS** en retourne et en déplace à chaque tour, puis revient à ce que tu as écrit. **Dans tes genres** : les percussions tribales qui se croisent, la basse en sous-harmoniques, le roulement hard techno, la polyrythmie lente du psychill.

**Brancher, sans câble** : la **cible** de chaque liane = FORÊT (`Lane` = la piste), RACINE, CANOPÉE, ROSÉE (`Lane` = la voix), BRUME, SPORE, FRICHE, ÉPINE (un pad), GRAINE (un slot), POLLEN, SOURCE (ces quatre par le réglage `Target`, SEQ 2/3), ou **OWN** (deux VCO du Subharmonicon, sous-harmoniques, ladder) ; CV = ses prises GATE et PITCH. **Au départ** : vide, `EMPTY  Brws=STYLES` / `Shift+New=GEN`.

## À la souris

- Dans **LIANES**, choisissez la machine que joue chaque liane, puis sa piste ou sa voix. Pour écouter le son de LIANE, choisissez **OWN VOICE**. Ouvrez **SOUNDS** pour retrouver un son. **TIME** montre les durées, **STEPS** les pas.
- Cliquez sur un pas du cercle pour l’activer. Glissez ou tournez la molette pour changer sa note. Alt + clic fixe la fin. Tirez le nombre central vers le haut pour ralentir la liane. **PULSE** règle les quatre ensemble. **LINK TO** choisit de quelle liane elle dépend.
- Pour OWN VOICE, ouvrez **AMP > AMP**. Attack, Decay, Sustain et Release règlent le volume. Dans **FILTER > FILTER**, choisissez SUBH ou un des 26 modèles. Baissez Cutoff puis montez Amount sous **ITS ENVELOPE**. Son Attack, Decay, Sustain et Release modèlent la couleur de la note.
- Ouvrez **AMP > DRIVE** pour saturer le son et **FILTER > FOLD** pour le plier. Réglez Type et Place dans chaque page. PRE agit avant le filtre, POST après. Dans **FX > INSERTS**, choisissez Family, Effect, Place et Mix pour les deux inserts de la voix. **SENDS** règle la part de chaque liane.

**Les huit grands boutons**. De gauche à droite au départ, Subs, Cutoff, Resonance, Filter Env, Decay, Chance, Gate, Force.

## Les boutons

**Note** : rangées 8-5 = les quatre lianes (rangée 8 = liane 1) : tap = le pas joue (**à l'appui**) / se tait (**au relâché**) ; Shift + tap = longueur ; **Delete + pas = effacé** ; **pas tenu + encodeur = verrou** (FILTER 1-3, AMP 2-3, FX 1/4 1-4, SEQ 1/3 7-8 ; Delete + pas tenu + encodeur = verrou retiré ; pas tenu + Accent = accent du pas, verrou VEL à 100 % ; pas tenu + **Shift + Accent** = SLIDE). Rangée 4 : 1-4 = choisir la liane, 5-8 = la couper. Rangée 3 = la cible (Shift = CV). Rangées 2-1 = la division (1 à 16 ; Shift = décalage). Encodeurs = les huit notes de la liane (`+2 B` = degré et nom). Strip = ENERGY. ◄ ► = liane. Scènes = 32 patterns, gestes communs.

**Device** (les onglets de toutes les machines : SOURCE = la voix, FILTER, AMP, FX = les envois, MOD, SEQ = les lianes, MACHINE, +LIANES ; noms préfixés par la liane, `1:Div`)

| Onglet / page     | Encodeurs 1 à 8                                                                               |
| ----------------- | --------------------------------------------------------------------------------------------- |
| SOURCE 1/2        | Wave, Sub 1, Sub 2, Intrval, SubMix, Glide, Transp                                           |
| SOURCE 2/2 CUIVRE | Cuivre, Level, Brill, Swell, Attack, Detune, Chorus, Chord (5TH, TRIAD, 7TH, SUS4)            |
| FILTER / AMP    | Cutoff, Reso, Env Amt, attaque et chute, 6 Model, 7 Fold, 8 FoldTyp / Attack, Decay, Drive, Type, Master, **Sustain** (6), **Vel>Vol** (7), **Trim** (8) |
| AMP 2/2 | F.Atk, FDecay, Env Amt, attaque du CUIVRE, Release, F.Sus, F.Rel, DrvPos |
| FX 1/4            | La voix OWN seule : 1-4 = ses Send A-D ; 5-8 = la dose de la liane choisie dans chacun        |
| FX 2/4, 3/4       | INSERT, INSERT 2 (verrous sur l'encodeur 2 et 4-8 ; LIVE, MOD, CV OUT les prennent : `INS_…`) |
| FX 4/4 DUCK       | 4 Duck, 7 Duck Shape : la voix OWN s'efface sous le kick                                       |
| MOD (3 pages)     | Energy, Nrg>Den, Nrg>Cha ; CV IN ; CV OUT                                                     |
| SEQ 1/3           | Div, Shift, Length, Density, Octave, Mode (SCALE / SUB / FIX / MUSE : les 8 pas deviennent les 8 curseurs d'un registre qui compose), Gate, vélocité                 |
| SEQ 2/3, 3/3      | Target, Lane, Bits, Mute, Pulses, Rotate, L.Rate, AutoStor ; Next, Bars, **Link**, Target du GEN (enc. 7), FREEDOM (enc. 8)      |
| MACHINE           | Master, Rate (1/4 … 1/16T), Reset, Chaos, Transp, **Accent** (6), **Phrase** (7) |
| +LIANES           | 1-4 Div des lianes ; 5-8 leur Density                                                         |

**Pulses** (SEQ 2/3, encodeur 5) répartit les coups de la liane en Euclide sur sa longueur ; **Rotate** (6) fait tourner les pas ; **L.Rate** (7) met la liane sur son propre pouls (MACH = celui de la machine). **Model** (FILTER, encodeur 6) : SUBH = l'échelle d'avant, puis les 26 modèles communs, même coupure et même Reso.

**Phrase** (28/12, MACHINE, encodeur 7) : huit pas reviennent vite. Sur 2, 4 ou 8 BARS, les lianes **répondent** à la fin de la phrase : la fin de la ligne part ailleurs dans la gamme et ramène au début, un coup entre ou s'en va ; avant le milieu, une note change. La réponse appartient à la ligne : la même à chaque tour, une autre dès qu'on y écrit. OFF = les huit pas tels qu'écrits, comme avant. **Accent** (encodeur 6) : les coups sur le temps passent devant, ceux d'entre-deux reculent, sur OWN et sur les machines que les lianes jouent ; un verrou VEL sur un pas l'emporte. GEN règle les deux.

**La voix OWN** : **Sustain** (AMP, encodeur 6) est le niveau où la note et son filtre retombent tant que le pas est tenu, à l'allure de Decay et de FDecay ; 100 % = tenue à plat, comme avant. **Vel>Vol** (encodeur 7) = ce que fait la force d'un coup : plus doux et plus sombre, plus fort et plus clair ; 0 % = un peu de niveau seulement, comme avant. Une LIANE neuve commence à 45 %. **Trim** (encodeur 8) est le niveau du son lui-même, en dB : un GEN du son le règle, pour que le nouveau arrive aussi fort que le précédent. Deux notes ne sont jamais tout à fait pareilles.

**Link** (25/12, SEQ 3/3, encodeur 3) : ce que la liane choisie fait de la précédente. FREE = seule, comme avant ; WITH = ne frappe qu'avec elle ; GAPS = seulement dans ses trous ; BAR 1/2, 2/2, 4/4 = une mesure sur deux, l'autre, la quatrième (question, réponse) ; TUNE = prend sa note ; MIRROR = sa note à l'envers autour de la tonique ; ADD = sa note ajoutée à la sienne ; PASS (26/12) = la note que l'autre tenait juste avant : de liane en liane, la note descend, chacune à son pas. **GEN Target** (encodeur 7) : LINES (rythmes, notes et liens ; ni la voix ni son filtre), SOUND (la voix de LIANE et son filtre), ALL. (28/12) Le tout premier GEN d'une LIANE vide dont on n'a pas touché la voix tire aussi un son. Quatre GEN de suite ne donnent jamais le même rythme. GEN laisse les lianes coupées coupées, sauf si les quatre le sont.

Add Effect = INSERT ou FX 1/4. La banque garde verrous et insert. 16 niveaux d'Undo.

**La mesure du rack** (21/12) : **Reset** (MACHINE) compte des mesures de la mesure de Core, depuis la barre où elle a changé : en 3/4, Reset 1 remet les lianes au départ tous les 3 temps. Le BOUNCE de LIANE dure aussi des mesures entières de la mesure. Les divisions (une sur 3, sur 5…) ne changent pas : elles comptent les pulsations, pas les mesures.

**CUIVRE** (éteint au départ) : un accord de cuivres CS-80 tiré des lianes (la note SCALE la plus grave, empilée selon `Chord`), changé seulement à la barre. **Tenir un pad 1-4 de la rangée 4 et presser** = il gonfle (le pad le plus pressé décide ; Swell dose).

**Générer** : New = MUTATE (au lâcher, sur la mesure) ; Shift + New = GEN ; New tenu + rangée 1 = ce style (4 pages) ; Delete + New = l'ancre ; FREEDOM = SEQ 3/3 encodeur 8, ou Shift + New tenu + encodeur 8. Page 1 : POLY, TRIBE, TEKNO, PSY, DARKPSY, CHILL, LABY, EUCLID ; 2 : HARDCORE, HI-TECH, GOA, FOREST, AMBIENT, DOWNTMPO, HARDTEK, FULL-ON ; 3 : DUB, INDUS, HARDTECH, PSYCHILL, TECHNO, MENTAL, ACIDCORE, FREE ; 4 : HOUSE, DISCO, FUNK, JAZZ, SWING, LATIN, AFRO, CLASSIC (JAZZ, SWING et AFRO passent la machine en 1/8T : le swing et le 12/8 sont écrits dans les pas ; LATIN pose la clave, AFRO la cloche, sur les lianes 1 et 2 : mets-les sur la même piste). Chaque style tire un de ses 4 jeux de diviseurs (deux GEN TEKNO ne donnent plus toujours 1 : 2 : 3 : 6). GEN écrit en degrés de la gamme, garde ton RATE et tes décalages. **Browse** = les styles, puis les 32 patterns.

**Crossfader du rack** (Session, Shift + strip ; XL MACROS fader 8) : LIANE glisse vers sa scène B.

## Nouveau du 09/12 (lot 0812F)

- **SLIDE des verrous** : **pas tenu + Shift + Accent** (15/12 ; Accent seul = l'accent du pas, comme partout) = `L1 S3: SLIDE LOCK ON` / `OFF` ; les verrous du pas glissent jusqu'au pas allumé suivant. Gate, vélocité, insert et réglages à crans ne glissent pas. Carte des boutons : `STEP+SH+ACC=SLIDE LOCK`.
- **Duplicate + scène + autre scène** copie vraiment le pattern.

## Parcours d'essai

Prérequis : Play.

1. **Seule.** _Attendu :_ `EMPTY…` ; un tap sur un pas la fait jouer.
2. **GEN.** POLY.
3. **Division.** Liane 2, rangées 1-2.
4. **Vers FORÊT.** Liane 1 → FORÊT piste 3 div 3 ; liane 2 → piste 5 div 5.
5. **Vers RACINE.** SUB, div 2.
6. **ENERGY.**
7. **DUB.**
8. **Refus.** Machine déjà jouée par CHANT. _Attendu :_ `L1>CANOPEE: taken by another`.
9. **HARDTECH, PSYCHILL.**
10. **RESO et DRIVE.** Sans bond ni claquement.
11. **CUIVRE.** SOURCE 2/2 ON, pad 1 rangée 4 pressé.
12. **Accord du cuivre.** 7TH, SUS4.
13. **Verrou de pas.** Pas 3 de la liane 1 tenu + FILTER Cutoff. _Attendu :_ ce coup seul plus ouvert.
14. **Verrou retiré.** Delete + pas 3 tenu + Cutoff. _Attendu :_ le verrou part.
15. **Envois de la voix.** Liane sur OWN, FX 1/4 encodeur 1. _Attendu :_ la voix de LIANE part en réverbe ; l'encodeur 5 en règle la dose pour cette liane seule.
16. **Insert.** Add Effect, un effet, verrou sur l'encodeur 4 d'un pas.
17. **Tap.** Un pas éteint s'allume à l'appui ; un pas allumé s'éteint au relâché. En marche, il joue dès la pulsation suivante.
18. **SLIDE LOCK.** Pas 1 verrou Cutoff bas, pas 3 haut ; pas 1 tenu + Shift + Accent. _Attendu :_ `L1 S1: SLIDE LOCK ON` ; le filtre glisse jusqu'au pas 3. Le geste Accent est-il naturel ?
19. **Euclide.** Liane 1, SEQ 2/3 Pulses 5 sur Length 8, puis Rotate. _Attendu :_ 5 coups répartis, qui tournent.
20. **LATIN.** New tenu, page 4, LATIN ; lianes 1 et 2 vers la même piste de FORÊT. _Attendu :_ la clave.
21. **Model.** FILTER encodeur 6 sur MS-20, voix OWN. _Attendu :_ la voix change de circuit, sans clic.

## Pièges

- Un seul pilote par machine : si CHANT la joue, LIANE est refusée ; `not in rack` si la cible manque.
- LIANE ne tient le lien que pendant que Core tourne.
- Avec deux FORÊT, seule la première joue.
- Deux lianes en OWN : le verrou de la 1 tombe quand la 2 joue.
- FORÊT et ROSÉE ne se gèlent pas tant que LIANE est dans le rack.
- La voix OWN est à écouter.

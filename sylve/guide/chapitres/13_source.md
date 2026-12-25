# SOURCE — la voix

**Ce que c'est.** SOURCE fait parler, chanter et chœurer le rack. Quatre voix (Engine, les siennes d'abord), deux à la fois avec SON 1 et SON 2. Faite sur CANOPÉE (séquenceur, arpège, patterns, FREEZE, MOD, inserts, envois). **Dans tes genres** : « tekno free party » dit par un jouet, le vocodeur goa, le chœur psychill, la voix qui compte avant le drop.

**Au départ** : vide ; Shift + New, Browse, ou Engine. Case **Sound** (SOURCE 1) : chaque cran tire un son du moteur pour le style (`DRAW >`).

## Les quatre voix

**VP-330** (vocodeur, onglet `+VP33`). **MOD** = qui parle : SPEAK, VOWELS, une machine (la batterie qui parle), VOX IN. **CARRIER** = qui chante : VP-330 (ses scies sur les touches), une autre machine (les touches ouvrent la voix, la machine donne les notes), NOISE ; pas VOX IN. Avec une machine en MOD **et** une machine en CARRIER, les touches n'ont plus d'effet. BANDS, FORMANT, SIBIL, REACT, WIDTH, HOLD, HUMAN, ENSEMBLE ; la strip = la VOYELLE.

**SPEAK** (Speak & Spell, `+SPK`). Chaque touche dit un mot de la PHRASE à sa hauteur : DIGITS, COUNT, TEKNO, ACID, PSY, RAVE, ROBOT, SPELL, ELEMENTS, PLUR, BOOM, VOWELS, TRIBE, DARK, UP, YESNO. MODE WORD / LOOP (un mot par croche tant qu'on tient) / ONE (`Word` n'agit qu'en ONE). SPEED, INFLECT, OCTAVE, FORMANT, BUZZ, WHISPER, LO-FI, BITS. **CHIP** (page TOY) = qui parle : FORMANT, SPELL, MOUTH ; **BEND** dérègle les deux derniers.

**CHOIR** (`+CHOR`). Le chœur de CANOPÉE ; la strip fait aah > ooh. **Les gestes de la rangée du haut n'y font rien.**

**HARMO** (harmoniseur, `+HRM`). Ce qui vient de **FROM** (la voix parlée, une machine, VOX IN) emmené à chaque touche. TUNE = ramené à la hauteur de la touche ; SHIFT = un intervalle par touche. DRY, WINDOW, DETUNE, SPREAD, GLIDE. Une machine de FROM absente : SOURCE dit sa phrase ; **une machine présente mais arrêtée : silence**.

## Les boutons

**Note** : rangées 1-7 = clavier. **Rangée 8 tenue** : AAH, OOH, ROBOT (sans effet sur VP-330), OCT+, WHISPER, FREEZE, STUTTER, TALK (le mot suivant sans touche) ; Shift = il reste. Pression par voix (avec l'option Poly aftertouch de Core). Strip = VOYELLE (VP-330), aah > ooh (CHOIR), FORMANT (SPEAK), DRY (HARMO). Encodeurs = les premiers réglages du moteur.

**Device** : pages communes de CANOPÉE ; pages des voix dans SOURCE, FILTRE, AMPLI et leur onglet :

| Voix / page                        | Encodeurs                                                                                                                               |
| ---------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------- |
| VP-330 VOCODER, BANK, CARRIER, AMP | Mod, Carrier, Phrase, Speed, Vowel, Human, Ensemble, Hold ; Bands, Formant, Sibil, React, Width ; Wave, Sub, Cutoff, Tune, Level ; ADSR |
| SPEAK WORDS, VOICE, TOY            | Phrase, Mode, Word, Speed, Inflect, Octave, Glide ; Formant, Buzz, Whisper, Attack, Release, Tune, Level ; Lo-Fi, Bits, Tone            |
| HARMO HARMONY, INPUT, AMP          | From, Mode, Dry, Window, Detune, Spread, Glide ; In Gain, Phrase, Speed, Cutoff, Tune, Level ; ADSR                                     |
| CHOIR                              | MOUTH, SINGERS, ENVELOPE                                                                                                                |

**Générer** (31 styles de CANOPÉE) : durs = SPEAK et vocodeur, mots du style, jouet sale ; PSYCHILL, AMBIENT = chœur et voyelles ; GOA, DARKPSY, FULL-ON = vocodeur et harmonies. **GEN ne change jamais MOD, CARRIER ni FROM.**

**Avec les autres** : sous CHANT, elle chante sa mélodie (SPEAK : un mot par note) ; le vocodeur prend CANOPÉE en CARRIER pendant que SPEAK parle ; MOD et SÈVE peuvent l'écouter.

**Ce qui vient de CANOPÉE** (20/12, même module) : **Record** écrit la séquence (en Note comme en Clip ; Shift + Record = la boucle libre) ; le **filtre de couche** (FILTRE, dernière page LAYER FILTER : Model, Cutoff, Reso, KeyTrk, Env) ; la page **FILT DRIVE** d'Onde ; avec `Target` NOTES, Shift + New ne touche jamais au son ; un son tiré par le GEN reste à son niveau (`GEN: -3 LU (crests)` s'il reste bas). Le **SEND d'ATELIER** a sa cible **SOURCE** : le son arrive sur le son édité de la couche en main, qui passe sur Onde (`ONDE: … from ATELIER`), Undo le reprend. L'instrument tiré par le GEN de CHANT ne touche pas SOURCE.

**La mesure du rack** (21/12, même code que CANOPÉE) : GEN, MUTATE, les accords, LOWER et +MELO écrivent une mesure de la mesure de Core (12 pas en 3/4 et 6/8, 24 en 12/8), posée par rôle. Une séquence qui existe garde sa longueur ; quand la mesure change en jouant, elle repart du pas 1 sur la barre ; à un RATE autre que NORMAL, SOURCE se recale sur la barre.

## Nouveau du 09/12 (lot 0812F)

- **MENTAL et ACIDCORE** : page 3 des styles, pads 1-2 ; SOURCE fait parler SPEAK et le vocodeur.

## Parcours d'essai

Prérequis : Play, une CANOPÉE en accords.

1. **Générer.** TEKNO. _Attendu :_ des mots tekno, un jouet sale.
2. **SPEAK.** DIGITS. _Attendu :_ « one », « two »… à la hauteur des touches.
3. **LOOP.**
4. **Le jouet.** LO-FI, BITS.
5. **Vocodeur sur CANOPÉE.** MOD = SPEAK, CARRIER = CANOPEE.
6. **Voyelle.** CARRIER = VP-330, MOD = VOWELS, la strip.
7. **Gestes.** ROBOT (sur SPEAK), WHISPER, FREEZE, TALK.
8. **Harmoniseur.** HARMO, voix parlée, TUNE.
9. **CHOIR.** La strip.
10. **DRAW.** `DRAW >`.
11. **Sous CHANT.**
12. **HARMO sans machine.** FROM sur une machine absente du rack. _Attendu :_ SOURCE chante sa phrase. (Une machine présente mais arrêtée : silence.)
13. **CS-80 et Terrain dans SOURCE.**
14. **Machine × machine.** VP-330, MOD = FORÊT, CARRIER = CANOPÉE. _Attendu :_ la batterie fait parler les accords ; les touches n'y changent rien.
15. **CHOIR sans gestes.** CHOIR, tenir AAH. _Attendu :_ rien ne change.
16. **Les onglets.** Engine HARMO. _Attendu :_ dernier onglet `+HRM`.
17. **MENTAL.** ►►, pad 1. _Attendu :_ SPEAK ou le vocodeur, des mots acides.

## Pièges

- Parole faite de formants à la main : intelligible ou non, à juger.
- Harmoniseur au-delà d'une quinte = effet « chipmunk ».
- BITS très bas peut écraser une voix douce jusqu'au silence.
- Volume encore variable d'un style à l'autre (FOREST plus bas, TRIBE plus fort).
- Les liens par numéro (MOD, CARRIER) ne voient pas FRICHE, POLLEN, SOURCE ni LIANE.

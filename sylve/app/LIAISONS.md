# Liaisons entre modules dans l'application

Chaque module joue N échantillons d'affilée (N = 32, 64 au plus, toujours pair) sur son cœur ; tous ensemble, un rendez-vous par bloc.
Ce qu'un module écrit et qu'un autre lit à chaque échantillon passe par `src/core/Quantum.hpp`.
Sans `PUSHRACK_APP` (le plugin Rack), ces types SONT `std::atomic` : rien ne change (`tests/test_appli_quantum.cpp` le vérifie à la compilation).

| type | pour | ce que lit un autre module à l'échantillon k |
|---|---|---|
| `qt::Timed<T>` | un état publié en continu, un compteur de coups et ce qui l'accompagne | la valeur que la cellule avait à l'échantillon k - N |
| `qt::Stamp` | un numéro d'échantillon publié (`args.frame`) | celui de k - N, plus N : ramené à l'horloge du lecteur ; un négatif (« jamais ») reste tel quel |
| `std::atomic` | boîtes aux lettres (`exchange`), propriétaires (`compare_exchange`), réglages, affichage | la valeur du moment |

L'auteur relit ses propres écritures tout de suite. Un fil hors moteur (interface, travailleurs) lit et écrit la valeur du moment ; ce qu'il écrit
arrive aux modules au rendez-vous suivant.

## Ce que le moteur doit respecter

1. `epoch` monte de 1 par bloc, `n` pair et constant, les blocs se suivent sans trou dans `args.frame`. Changer N : repartir de cellules neuves n'est pas
   possible (elles sont globales) ; laisser passer un bloc avec `epoch` augmenté de 2 suffit : tout le monde lit alors la valeur stabilisée.
2. Au rendez-vous, personne ne joue : `commit()` sur toutes les listes `dirty`, les vider, PUIS `qt::settlePosted()`.
3. `Now::dirty` : lui réserver de la place d'avance (`reserve(4096)`), sinon ses premiers `push_back` allouent dans le fil audio.
4. Un module se retire entre deux blocs, après le rendez-vous (les listes `dirty` contiennent des pointeurs vers ses cellules).
5. Lier `app/engine/Quantum.cpp`. Le numéro de case du fil est pris avant `main()` ; au-delà de 63, arrêt franc avec un message.
   Le plugin étant lié DANS l'exécutable, il n'y a qu'une copie de tout cela. S'il devenait une DLL, il faudrait que `gTlsIndex` et les fonctions viennent d'un seul côté.

## Les liaisons

Retard : N échantillons partout, sauf mention.

| fichier (src/core) | qui écrit | qui lit | type | test de fraîcheur, vérifié avec N |
|---|---|---|---|---|
| Shared.hpp `Transport` | Core (ou une machine seule) | toutes | Timed ; demandes `runAsk bpmAsk swingAsk bpmGlideAsk` et `owned metronome concert` atomic | aucun ; les machines et Core restent décalés de N, constant |
| Shared.hpp `PatternLink` | la machine (état), Core (demandes à génération) | Core, la machine | Timed ; `copies*` atomic | `génération != vue` : une demande arrive au même échantillon relatif que le tick |
| Shared.hpp `AudioLink` | chaque machine | Core, ORAGE, ROSÉE, RÉCOLTE, GRAINE, BRUME | son Timed, `frame` Stamp | lecture en `frame - 1`, cellules `frame & 1` : juste si N est pair ; retard N + 1 (1 dans Rack) |
| Shared.hpp `Registry` | Core (`groove`) | machines | `groove` Timed, table des modules atomic | - |
| Sidechain.hpp `SidechainBus` | FORÊT, Core | machines à duck, Core | owner atomic, frames Stamp, reste Timed | kStale 4 : juste. Prise d'une cellule : `justWritten` (voir plus bas) |
| Sidechain.hpp `KickPattern` | FORÊT | RACINE, SPORE, Core | motif Timed, `when_` Stamp ; scènes et demandes atomic (elles vont avec des boîtes aux lettres) | âge maximum en échantillons : juste |
| VoiceBus.hpp | toutes les voix, CHANT (voyelle) | CANOPÉE, ORAGE, suiveurs AMP | owner atomic, `frame readAt vowelFrame_` Stamp, reste Timed | « 256 lectures du même échantillon » : chaque échantillon a son numéro, juste |
| VoiceBus.hpp `now_` | toutes, à chaque échantillon | Insert, Choir, Drones | sous `PUSHRACK_APP` : une base constante, chacun en tire SON échantillon | exact, retard nul |
| MasterInsert.hpp, SendBus.hpp | Core, STUDIO FX, ORAGE | l'autre | son Timed, frame Stamp | `frame - 1` : comme AudioLink ; un aller-retour = 2 (N + 1) |
| DeckBus.hpp | CONFLUENCE (casque, réglages de la voie SESSION), Core (niveaux du casque, crête), app/host/Dj.cpp (gestes d'un contrôleur) | l'autre | `cue` est un AudioLink ; réglages et niveaux atomic ; `hands` file à un écrivain et un lecteur | `cue` : comme AudioLink, retard N + 1 ; les réglages arrivent au bloc suivant |
| EnvLink.hpp, NoteLink.hpp | SLOW ACID, CHORDS, CHANT, LIANE, claviers | invités | owner atomic, `frame_` Stamp, reste Timed | kStale 2 : juste |
| LineBus.hpp (FOLLOW) | la machine suivie | celles qui suivent | `frame wanted followsAt` Stamp, reste Timed | `wanted != frame` : juste ; la première note suivie attend un aller-retour (2N) |
| HarmonyLink.hpp, BassLink.hpp | CANOPÉE, CHORDS / RACINE, SPORE | mélodies, CANOPÉE | owner atomic, frame Stamp, mot Timed | juste |
| GuestFeed.hpp, LianeBus.hpp, RackMod.hpp, Transition.hpp, RackStyleNow.hpp | Core, SÈVE, LUCIOLE, LIANE | machines | Timed ; owners et apprentissages atomic | battements : un nouveau par échantillon, juste |
| SongLink.hpp | SENTIER, Core | l'autre | Timed ; `aliveFrame arrangeFrame` Stamp | demande puis atterrissage : 2N ; comptes d'atterrissages, pas de délai compté |
| RackMacro.hpp `MacroCell` | Core | machines | Timed (séquence comprise) ; apprentissage atomic | la séquence et les valeurs arrivent ensemble |
| Instrument.hpp | Core / la machine | l'autre | `mutedTakeAt coreQuietAt coreHeardAt` Stamp ; `spaceSend noteCount notesOff xfadeAsk` Timed ; `rackAsk*`, Launch Control, pages : atomic | juste |
| CoreBuses.hpp, SharedFxPage.hpp | Core | pages des machines | `stamp_` Stamp, valeurs atomic (affichage) | fenêtre 24000 : juste |
| core/Twin.hpp, UserBank, SliceShelf | réserves | les machines | inchangés (séquence d'atomics, verrou hors fil audio) | un gros paquet à la fois : la valeur du moment convient |
| machines/onde/OndeSend.hpp (SEND) | le travailleur d'un ATELIER (verrou entre écrivains) | CANOPÉE, POLLEN, SOURCE, RACINE, SPORE, ROSÉE, sur leur fil audio | anneau de 8 sons, chacun une séquence d'atomics et une adresse (id du module, place) | un son par appel ; pas pour elle, ou `dropped` : passé. Rien n'attend, rien d'alloué |
| atelier/SoundBus.hpp (SEND, RETURN) | les travailleurs d'ATELIER et de LISIÈRE | les mêmes, jamais le fil audio | anneau de 8 sons par sens, sous verrou, la même adresse | comme le précédent ; LISIÈRE le pose sur son fil audio par `results` |
| core/SendPlaces.hpp `SendList` | l'interface (AtelierWidget::step, trois fois par seconde) | la surface d'ATELIER, fil audio | séquence d'atomics | en cours d'écriture : l'adresse n'est pas trouvée, redemandée au tour suivant |
| core/SendPlaces.hpp `WordBox` | `sendAsk` l'interface ; `sendNow` la surface | l'autre | séquence d'atomics, un écrivain | la valeur du moment |
| core/SendPlaces.hpp `SendTickets` | celle qui prend le son (`landed`), le travailleur d'ATELIER (`drop`) | l'autre | atomics | numéro du billet : 64 en vol ; sans réponse en 3 s, le son est retiré |
| Atelier.hpp `sentFiles`, Instrument::sendFile | le travailleur d'ATELIER, sous `bench` | l'interface, qui charge le WAV dans la machine | verrou hors fil audio, `sentReady` atomic | la machine est cherchée de nouveau par son id : partie, c'est dit |
| câbles | - | - | tampons du moteur (`app/engine/BlockCore.inl`) | N |

### Prise d'une cellule libre
Un propriétaire se prend par `compare_exchange` si la cellule paraît abandonnée. Avec un bloc de retard, une cellule prise à l'instant paraissait encore
abandonnée : deux modules démarrant ensemble se la volaient. `qt::justWritten()` regarde la valeur du moment ; dans Rack elle vaut toujours faux.

## Lectures directes d'un autre module (hors cellules)

- Pointeurs vers un `Instrument` voisin ou inscrit : `patterns`, `audioLink`, `noteLink`, `envLink`, `guestFeed`, `macros` : tous des cellules ci-dessus.
- Méthodes virtuelles appelées par Core depuis son fil : `pushName linkVoices linkTag rackGenHas rackGenPhase rackTargetCan trackMutes liveAssigns deviceTabs frontCanvas...` :
  lectures d'entiers et de booléens simples, au pire vieilles ou neuves d'un bloc. Même course que dans Rack à plusieurs fils.
- `KNOBS` et le Push écrivent des paramètres d'autres modules (`ParamQuantity::setValue`) : des `float` alignés, sans danger.
- Les écrans (`Canvas`) sont doublés et changent au plus une fois par bloc.
- `PushCore::ModuleBus` pilote aussi des modules d'autres plugins par leurs entrées et paramètres : sans objet dans l'application.

## Données communes non atomiques

- Tables construites au premier usage (`static bool built`) : BRUME (paramètres, natifs, ambiances, Ochd, Synthi), FORÊT (conditions), ONDE, ONDE basse, CANOPÉE (fiches de moteurs),
  RAINMAKER, porte de ROSÉE. Deux modules pouvaient les construire en même temps, et pour les `std::string` d'ONDE lire une mémoire rendue.
  Corrigé par `qt::Built` : un fil construit, les autres attendent (dans Rack : un `bool`, comme avant).
- Petits textes `static char[]` (Roll de RACINE et SPORE, modes ENERGY de FORÊT) : un par fil dans l'application (`QT_THREAD`).
- `CanopeeFacade`, `OrageFacade`, `ForetFacade`, `RhythmFacade`, `LisiereFacade`, `Tuning` : fil de l'interface seulement.

## Ce qui reste discutable

- Deux modules qui écrivent la même cellule dans le même bloc : le second n'est vu qu'au bloc suivant (compteurs : rien n'est perdu, l'instant est arrondi au bloc).
- `Core` entend les machines avec un aller-retour de 2N + 1 : 65 échantillons, 1,4 ms à 48 kHz (N = 32). C'est constant ; le son ne se décale pas entre machines.
- Une machine qui écoute une machine qui écoute une machine : N de plus par maillon (32 = 0,67 ms). Rack : un échantillon.

## Mesures (`app/tests/quantum_check.cpp`, sur un cœur lent 20-23, priorité basse)

Écriture 7 ns, écriture de la même valeur 5 ns, lecture 3 à 5 ns (un `std::atomic` : 0,6 et 0,4 à 1 ns). Cent accès par échantillon et par module
coûtent donc de l'ordre de 2 % d'un cœur LENT. Non mesuré sur un cœur rapide ni dans l'application.

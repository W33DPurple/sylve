# CONFLUENCE, les platines DJ

CONFLUENCE lit des fichiers WAV, AIFF, MP3, FLAC, OGG et M4A. Elle repère leur tempo, leurs temps, leur tonalité et leur niveau. La tranche **SESSION** au milieu des platines permet de passer du disque aux machines du rack.

Ajoutez CONFLUENCE dans la liste des machines et cliquez dessus. Sa table occupe la fenêtre. Elle passe par une voie de Core, puis ORAGE et ÉCORCE. Les fichiers d’origine restent en place. Sylve garde les repères, les tempos, les étoiles et les listes dans son dossier `Confluence`.

## La page

Cliquez sur **2 decks** ou **4 decks** pour changer le nombre de platines visibles. Sur chaque onde qui défile en haut, le trait rouge central indique ce que vous entendez. Les graves prennent la couleur de la platine et les aigus sont presque blancs. Les marques rouges indiquent les mesures. Attrapez l’onde pour retenir le disque. La molette change le zoom.

Cliquez sur la lettre d’une platine pour ouvrir son menu. À côté figurent le titre, le tempo de lecture, la tonalité et le temps restant. Cliquez dans la vue du morceau entier pour aller à cet endroit.

| Bouton | Geste et résultat |
| --- | --- |
| CUE | À l’arrêt, pose le repère et joue tant que vous appuyez. En lecture, revient au repère et s’arrête |
| PLAY | Lance ou arrête la platine. **Start** choisit le départ immédiat, au temps ou à la mesure |
| SYNC | Aligne la platine sur le tempo et les temps communs |
| ‹ loop 4 › | Divise la boucle par deux, l’active ou la coupe, double sa durée |
| ‹‹ 4 ›› | Recule ou avance du nombre de temps indiqué en gardant la pulsation |
| 1 à 8 | Cliquez sur une place vide pour garder la position. Cliquez à nouveau pour y retourner. Le clic droit renomme ou retire le repère |
| VOICE, DRUMS, BASS, REST | Après séparation, cliquez pour couper ou rétablir une partie. Glissez de côté pour régler son niveau. Le clic droit l’isole, puis rétablit les autres |
| notes | Relève les notes pour une machine ou un fichier MIDI |
| ROLL | Maintenez pour répéter un passage court. Au lâcher, le morceau reprend là où il serait arrivé. **back** fait de même à l’envers |
| EFFECT | Choisissez un effet après le volume de la platine |
| KEY | **KEY LOCK** garde la hauteur quand le tempo change. Réglez la tonalité par demi-tons. **MATCH KEY** cherche le déplacement le plus court compatible avec l’autre platine |
| GRID | Si les temps sont mal placés, utilisez **BAR HERE**, décalez la grille ou divisez ou doublez le tempo |

Le curseur de droite règle le tempo. Dans le menu de la platine, choisissez une plage de ±4, 8, 16 ou 50 %. Vous y trouvez aussi QUANTIZE et SLIP.

**Mixer**. Réglez Gain, High, Mid, Low et Filter. Tournez une bande à fond à gauche ou faites un clic droit pour la couper. Filter garde les graves à gauche et les aigus à droite. Chaque tranche a son volume, son indicateur de niveau, son écoute au casque et son côté du crossfader. SESSION règle les autres machines ensemble.

**Fichiers**. Cliquez sur **+ Add a folder** ou déposez un fichier sur une platine. L’analyse se fait en arrière-plan. **Big list** agrandit la liste et **Decks** rétablit les platines. Dans une fenêtre basse, la liste se déplie pendant la recherche ou quand vous tournez le bouton de navigation du contrôleur.

| Recherche | Résultat |
| --- | --- |
| `bpm:138-144` | Entre ces deux tempos |
| `key:8A` ou `key:Am` | Tonalité |
| `genre:psy`, `artist:x`, `year:2015-2020` | Informations du fichier |
| `stars:4` | Quatre étoiles ou plus |
| `new`, `unplayed` | Ajouts des trente derniers jours, morceaux jamais joués |
| `-mot` | Sans ce mot |

**What mixes now** trie les morceaux selon le tempo, la tonalité et l’énergie du morceau en cours. Cliquez sur une colonne pour changer le tri. Glissez un titre sur une platine ou double-cliquez pour prendre la première libre. Le clic droit ouvre les étoiles, les listes, la tonalité et la correction du tempo. **Genres…** filtre la liste. **+ Keep this search** conserve une recherche qui accueillera les prochains fichiers correspondants.

Le nombre en haut à droite indique les fichiers à analyser. Cliquez dessus pour suspendre l’analyse. Elle attend aussi quand une platine joue et que l’ordinateur est chargé. **From Traktor, rekordbox, M3U** importe les listes, repères et grilles disponibles.

## Séparer les parties

Cliquez sur **Stems: voice, drums, bass, rest…**. La première fois, Sylve propose de récupérer le modèle Spleeter de Deezer, environ 146 Mo. Si vous avez déjà `4stems.tar.gz`, choisissez ce fichier. Un téléchargement interrompu peut reprendre.

Cliquez ensuite sur **Stems: take this piece apart** ou faites un clic droit sur le titre dans la liste. Plusieurs morceaux peuvent attendre leur tour. Le calcul se suspend si le son réclame les ressources. Les quatre traits à côté du titre signalent que le résultat est prêt. Sylve le garde dans `Confluence/Stems`. Le clic droit puis **Throw its stems away** libère la place.

Coupez **DRUMS** sur A pour laisser la batterie de B sous la voix de A. Les quatre parties ouvertes redonnent le morceau. Une coupure prend 5 ms. Un nouveau morceau démarre avec les quatre parties ouvertes. Le tempo, les boucles, les effets et KEY LOCK s’appliquent à l’ensemble. Une partie isolée peut laisser entendre des traces des autres. Au-dessus de 11 kHz, la répartition des aigus suit celle des fréquences voisines.

## Les notes

Cliquez sur **notes** près des quatre parties.

- Pour écrire dans les pas d’une machine, choisissez 1, 2 ou 4 mesures. La lecture commence au début de la boucle ou à la mesure en cours. Essayez la basse sur RACINE, les accords sur CANOPÉE ou la batterie sur FORÊT. Les notes suivent la tonalité de la platine et la tessiture de la machine. **Undo** sur cette machine revient en arrière.
- Pour un fichier MIDI, choisissez le morceau entier avec une piste par partie. Gardez le jeu d’origine ou recalez les notes à la double croche.

Sans séparation, choisissez mélodie, basse ou batterie. Sur un mix complet, séparez d’abord les parties pour limiter les notes parasites. La basse suit une seule note à la fois. La batterie distingue kick, caisse claire et charleys fermé et ouvert. Les toms et les claps peuvent tomber sur les sons voisins. Vérifiez les voix à l’oreille. Les glissés ne sont pas écrits.

## Le tempo

Quand la session joue, les platines en SYNC suivent ses mesures. Choisissez **Tempo: the deck** pour que la session suive la platine qui mène. Si la session est arrêtée, la platine qui joue depuis le plus longtemps mène. Le tempo reste en place quand elle s’arrête.

## Le casque

Cliquez sur le casque d’une tranche. Utilisez les sorties 3 et 4 de la carte dans **SETTINGS**. **Cue / mix** passe de la préparation au mix public. Avec deux sorties, cliquez sur **Decks left, mix right** ou activez **SPLIT** sur la page **TABLE** du Push pour entendre la préparation à gauche et le mix à droite.

## Le Push

Les quatre colonnes de gauche jouent A et celles de droite B. **Octave ▲ ▼** passe à C et D.

| Rangée | Commandes de chaque platine |
| --- | --- |
| 8 et 7 | Huit repères. Delete + pad retire le repère |
| 6 | ROLL pendant l’appui, 1/8, 1/4, 1/2 ou 1 temps |
| 5 | Boucle deux fois plus courte, marche ou arrêt, deux fois plus longue, lecture arrière pendant l’appui |
| 4 | Saut arrière, saut avant, ralentir, pousser |
| 3 | Couper les graves, les médiums, les aigus, effet |
| 2 | SYNC, KEY LOCK, SLIP, charger le morceau choisi |
| 1 | CUE, PLAY, casque, choisir la platine des encodeurs |

Dans **STEMS**, la rangée 3 coupe ou rétablit VOICE, DRUMS, BASS et REST. La rangée 4 isole chaque partie. Les encodeurs 1 à 4 règlent les niveaux à gauche et 5 à 8 à droite. Si les parties manquent, appuyez sur un de ces pads pour les demander.

Les boutons de scène 1 à 4 choisissent la platine des encodeurs et du ruban. Les boutons 5 à 8 règlent les écoutes au casque. Touchez le ruban pour retenir le disque. Avec Shift, vous le poussez. Dans **Browse**, tournez l’encodeur 1 pour parcourir les titres puis chargez avec la rangée du bas.

Les onglets sont DECK, EQ, MIX, FX (deux pages), LOOP, SESSION, TABLE et STEMS. En Note, les encodeurs règlent les quatre volumes, le crossfader, sa courbe et le casque.

## La Launch Control XL

Dans la page XL, choisissez **9 DECKS** ou ouvrez **Controller** puis **Launch Control XL: the mixer of the decks**. Les colonnes 1 à 4 règlent les platines et la cinquième la session. Les trois rangées règlent High, Mid et Low. Les faders règlent les volumes. Les colonnes 6 à 8 regroupent les filtres, le niveau et le casque. Les faders 6 et 7 règlent le tempo de A et B. Le huitième commande le crossfader. Les boutons commandent le casque, la coupure des graves, SYNC et KEY LOCK.

Maintenez **Device** ou appuyez brièvement pour garder le second plan. La première rangée règle les gains, la deuxième les tonalités puis les quatre parties de A, la troisième les résonances puis les parties de B. Les boutons du bas coupent les parties de A à gauche et de B à droite.

## Un contrôleur DJ

Branchez le contrôleur. Si Sylve le reconnaît, son nom apparaît en haut. Les correspondances viennent de Mixxx. Les contrôleurs uniquement HID, comme certains Traktor, ne répondent pas ici.

Cliquez sur le nom pour choisir un modèle, inverser les curseurs de tempo ou apprendre une commande. Choisissez la fonction puis touchez la commande MIDI.

## Parcours d’essai

1. Ajoutez un dossier. Glissez un titre sur A et un autre sur B. Vérifiez le titre, le tempo et l’onde de chaque platine.
2. Lancez A, activez SYNC sur B puis lancez B. Les marques rouges doivent s’aligner.
3. Coupez les graves de B et montez son volume. Ouvrez ses graves en baissant ceux de A.
4. Cliquez sur **Start the session**. Montez SESSION puis baissez les platines.
5. Séparez A puis coupez DRUMS pendant que B joue. Il reste une seule batterie.
6. Activez le casque de C et préparez un titre sur C. Vérifiez qu’il reste hors du mix public.

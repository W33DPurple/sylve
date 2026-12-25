# Sylve

Une application Windows pour jouer de la musique électronique en direct : 21 machines (boîte à rythmes, basse, accords,
mélodie, drones, sampler, effets de master, modulation, image…) réglées sur la même horloge et la même gamme, un mixeur,
des scènes, un arrangement qui retient ce qui vient d'être joué, et l'enregistrement machine par machine.

Elle se joue à la souris, à l'**Ableton Push 1** et à la **Novation Launch Control XL 3**. Aucun contrôleur n'est obligatoire.

_In English: a standalone live electronic-music instrument for Windows, played with the mouse or an Ableton Push 1.
The interface and the guide are in French. Free software, GPLv3._

## Installer

1. Télécharger `Sylve-1.0-windows.zip` et le décompresser en entier.
2. Ouvrir `Sylve.exe`. Rien d'autre à installer.
3. Pas de son ? `RÉGLAGES`, première ligne : choisir la carte.

Il faut Windows 10 ou 11 en 64 bits et un processeur avec AVX2 (Intel de 2013, AMD de 2015, ou plus récent). Le programme
n'est pas signé : Windows peut afficher un avertissement. `SHA256.txt` permet de vérifier le fichier téléchargé.

- `LISEZMOI-FR.txt` : l'essentiel en une page.
- `Guide.html` : chaque machine, ses pages et ses gestes.

Les sessions, les sons et les enregistrements vont dans `%LOCALAPPDATA%\Sylve`. Pour tout désinstaller : supprimer le dossier
de Sylve et celui-là. Sylve n'envoie rien sur Internet ; seule la synchronisation Ableton Link, éteinte au départ, parle au réseau local.

## Compiler

Voir `app/BUILDING.md`. `Sylve-1.0-sources.zip` contient les sources qui correspondent exactement au programme publié.

## Licence

GNU GPL version 3, sans aucune garantie. Sylve est faite à partir du code de
[VCV Rack](https://github.com/VCVRack/Rack) 2.6.6 (GPLv3, © 2016-2023 VCV), modifié ; elle n'est ni faite ni approuvée par VCV.
Aucun dessin de VCV n'est inclus : les panneaux, les boutons et les prises sont ceux de Sylve. Toutes les licences des
parties reprises sont dans le dossier `licences`.

Les sons fournis sont synthétisés par nos propres outils (`tools/`) ; aucun enregistrement ni contenu de ROM d'un instrument
n'est inclus. Les marques et noms d'instruments cités appartiennent à leurs propriétaires et ne servent qu'à dire de quoi un
son s'inspire ; aucun de ces fabricants n'est lié à Sylve. ASIO est une marque et un logiciel de Steinberg Media Technologies GmbH.

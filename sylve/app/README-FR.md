# Sylve

**Une pièce pleine de machines, dans une seule appli Windows gratuite.** Batterie, basse, accords, mélodie, bourdons, sampler, effets sur le mélange, modulation et images : 21 machines qui jouent ensemble, sur une seule horloge et une seule gamme.

On y joue comme sur du matériel : les machines ont leurs boutons, leurs motifs et leurs scènes, et on construit le morceau en direct, à la main, avec un Ableton Push 1, une Launch Control XL 3, ou simplement la souris.

![Sylve avec une session qui joue](images/sylve.png)

### [Télécharger Sylve pour Windows](https://github.com/W33DPurple/sylve/releases/latest)

Prendre le fichier qui finit par `-windows.zip`. Gratuit, code ouvert, sans compte, rien à installer.

[Voir et écouter](https://www.youtube.com/@sylvemachines) · [Read in English](../README.md)

L'appli est en anglais. Le dossier contient le guide en français (`Guide-FR.html`) et une notice d'une page (`LISEZMOI-FR.txt`).

## Le premier son, en une minute

1. Décompresser tout le dossier et ouvrir `Sylve.exe`.
2. Cliquer **FORÊT** à gauche, puis **KIT** > **Kit + pattern**, et en choisir un.
3. Appuyer sur **Espace**. La batterie joue.
4. Cliquer **RACINE**, puis **GEN** : une ligne de basse. GEN encore pour une autre.
5. Cliquer **CANOPÉE**, puis **GEN** : des accords. Puis **CHANT**, **GEN** : une mélodie par-dessus.

Ensuite, couper quelque chose, attendre huit mesures, le rendre. C'est déjà du live.

Pas de son ? `SETTINGS`, première ligne : choisir la carte son. Le guide commence par dix leçons courtes, faites pour la souris, et consacre un chapitre à chaque machine : comment commencer, et quelques essais à faire.

## Si Windows affiche un avertissement bleu

« Windows a protégé votre ordinateur » apparaît parce que le programme n'est pas signé : un certificat se paie chaque année, et Sylve est gratuit. Cliquer **Informations complémentaires**, puis **Exécuter quand même**. Pour vérifier avant : `SHA256.txt`, sur la page de téléchargement, permet de contrôler le fichier, et tout le code est ici.

## Comment l'IA a servi

Sylve est « vibe-codé » : plus d'un demi-million de lignes de C++, écrites avec Claude, le modèle d'IA d'Anthropic, sur le moteur ouvert de VCV Rack (600 000 lignes de plus avec ses bibliothèques, écrites par des gens). Je choisis ce que font les machines, je les joue sur de vrais contrôleurs et je renvoie ce qui sonne mal jusqu'à ce que ce soit juste. Les sons fournis sont synthétisés par nos propres outils.

## Ce qu'il faut

Windows 10 ou 11 en 64 bits et un processeur avec AVX2 (Intel depuis 2013, AMD depuis 2015). Aucun contrôleur n'est nécessaire. Sylve ne charge pas les plugins VST et n'existe pas sur Mac ni sur Linux.

## Dire ce qui ne va pas

Le bouton **FEEDBACK**, en haut de l'appli (ou dans le menu de session sur un petit écran), ne demande aucun compte.

## Vie privée

Sylve n'envoie rien d'elle-même. La fenêtre FEEDBACK envoie ce qui y est écrit, la version et la machine à l'écran vers un formulaire Google que l'auteur lit, et seulement au clic sur SEND. La synchronisation Ableton Link, éteinte au départ, parle au réseau local.

Les sessions, les sons et les enregistrements sont dans `%LOCALAPPDATA%\Sylve`. Pour tout enlever : supprimer le dossier de Sylve et celui-là.

Le reste (liste des machines, compilation, licence GPLv3) est dans la [version anglaise](../README.md).

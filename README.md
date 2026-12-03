# Frigo Rush

Un petit jeu de gestion anti-gaspi écrit en **C99** avec **raylib**, jouable dans le navigateur grâce à **WebAssembly**.

Tu tiens le frigo d'un resto : les livraisons arrivent sur un tapis, les clients font la queue, et chaque produit a une date limite. Le but est de servir tout le monde sans rien laisser périmer.

**[▶ Jouer en ligne](https://marcosyh.github.io/Frigo-Rush/)**

![Démo : une partie, puis la vue « sous le capot »](docs/demo.gif)

## Comment jouer

La première partie commence par un court tutoriel guidé, au ralenti. Il se relance depuis **Paramètres**.

| Action | Touche |
| --- | --- |
| Servir le client au comptoir | clic sur un produit encadré du frigo |
| Ranger la caisse en tête du tapis | `Espace` ou clic sur le tapis |
| Afficher les structures de données en direct | `Tab` |
| Pause | `P` / `Échap` |
| Paramètres (musique, volumes) | `S` |
| Couper tout le son | `M` |

- L'anneau autour d'un produit se vide avec le temps. Quand il est presque périmé, la case passe en noir. Une fois périmé, le produit part à la poubelle et tu perds de la réputation.
- Si un client attend trop longtemps, il s'en va.
- **Bonus anti-gaspi :** si tu as plusieurs fois le même produit, sers celui qui périme le plus tôt.
- Le niveau monte toutes les 40 secondes. La partie s'arrête quand la réputation tombe à zéro.

## Musique

Quatre morceaux au choix dans **Paramètres** (`S`) : *Service*, *Lo-fi*, *Rush* et *Nuit*, ou aucune musique. Le volume de la musique et celui des effets se règlent séparément, et le choix est retenu d'une partie à l'autre.

Comme les effets sonores, la musique ne vient d'aucun fichier : chaque morceau est décrit par une grille d'accords et des motifs rythmiques (batterie, basse, arpège, nappe), synthétisé au premier lancement en une boucle qui s'enchaîne sans coupure, puis diffusé en continu.

## Sous le capot

Le jeu est construit autour de deux structures de données écrites à la main, sans aucune bibliothèque. Appuie sur `Tab` pendant une partie pour les voir travailler en direct.

![Vue sous le capot](docs/xray.png)

| Élément du jeu | Structure | Opérations |
| --- | --- | --- |
| Frigo | tas binaire (min-heap) trié par date de péremption | prochain à périmer en O(1), ranger ou retirer en O(log n) |
| Tapis de livraison | file circulaire (FIFO) | enfiler et défiler en O(1) |
| File de clients | file circulaire (FIFO) | enfiler et défiler en O(1) |
| Événements logique → affichage | file circulaire | O(1) |

Quelques choix de conception :

- **Structures génériques.** `RingQueue` et `PriorityHeap` stockent des éléments de taille quelconque (copie par valeur). Le tas prend une fonction de comparaison, comme `qsort`.
- **Logique séparée de l'affichage.** `src/game/` n'inclut jamais raylib. La logique publie des événements dans une file, que l'interface lit pour jouer les sons et les animations. C'est ce qui permet de tester tout le gameplay sans fenêtre.
- **Déterministe.** Le hasard vient d'un xorshift avec une graine, donc une même graine donne exactement la même partie, ce que vérifient les tests.
- **Retrait au milieu du tas.** Servir un produit qui n'est pas à la racine passe par `ph_remove_at`, qui bouche le trou avec le dernier élément puis le fait remonter ou descendre.

## Structure du projet

```
src/
  core/            structures de données génériques (aucune dépendance)
    ring_queue.*     file circulaire
    priority_heap.*  tas binaire
    rng.h            générateur pseudo-aléatoire xorshift
  game/            règles du jeu, sans raylib
    food.*           ingrédients et recettes
    game.*           état d'une partie, mise à jour, événements
  app/             tout ce qui touche à l'écran et au son (raylib)
    play.c           écran de jeu et vue « sous le capot »
    screens.c        menu, aide, pause, fin de partie
    music.*          musique synthétisée et diffusée en continu
    tutorial.*       tutoriel guidé de la première partie
    ui.* fx.* icons.* audio.* theme.h
  main.c           boucle principale, entrées, sauvegarde du record
tests/             tests unitaires (sans raylib, avec ASan/UBSan)
tools/make_gif.py  assemble la démo animée du README
web/shell.html     page qui accueille le jeu dans le navigateur
assets/fonts/      IBM Plex Sans et IBM Plex Mono
```

## Compiler et lancer

Il faut un compilateur C et raylib :

```sh
brew install raylib            # macOS
sudo apt install libraylib-dev # Debian / Ubuntu (ou compiler raylib depuis les sources)
```

```sh
make run     # compile et lance le jeu
make test    # tests unitaires avec AddressSanitizer et UBSan
```

### Version navigateur

Il faut [Emscripten](https://emscripten.org/) (`brew install emscripten`). Au premier lancement, raylib est téléchargée dans `deps/` et compilée pour le web.

```sh
make web     # produit build/web/index.html
make serve   # sert le jeu sur http://localhost:8123 (ou make serve PORT=9000)
```

### Captures d'écran et démo

```sh
make shots   # régénère les images de docs/ et l'aperçu de partage (preview.png)
make gif     # enregistre la démo animée : un bot joue, image par image (nécessite Pillow)
```

## Captures

| Menu | Tutoriel | Partie |
| --- | --- | --- |
| ![Menu](docs/menu.png) | ![Tutoriel](docs/tutorial1.png) | ![Partie](docs/play.png) |

| Aide | Paramètres | Fin de partie |
| --- | --- | --- |
| ![Aide](docs/help.png) | ![Paramètres](docs/settings.png) | ![Fin de partie](docs/over.png) |

## Crédits

- [raylib](https://www.raylib.com/) (licence zlib)
- [IBM Plex](https://github.com/IBM/plex) (SIL Open Font License, voir `assets/fonts/OFL.txt`)
- Musique et sons synthétisés dans le code, icônes dessinées en formes vectorielles : aucun fichier média externe.

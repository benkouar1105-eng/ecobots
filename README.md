# EcoBots

Simulation en C (mode console) de la surveillance d'une réserve naturelle :
un drone détecte les déchets, un robot les ramasse et les rapporte au centre
de collecte. Projet Informatique 1, ING1, semestre 1 (2026-2027).

## Deux versions

- **Version console** (demandée par le sujet) : `src/main.c` + `src/affichage.c`.
- **Version graphique** (en plus, avec la bibliothèque raylib, autorisée par
  le sujet) : `src/main_graphique.c` + `src/affichage_graphique.c`.

Les deux utilisent exactement le même module `simulation` : seul l'affichage
change.

![Version graphique](docs/captures/jeu_graphique.png)

## Installer raylib (version graphique, une seule fois)

Sous Windows, double-cliquer sur `installer_raylib.bat` à la racine du
projet. Il télécharge raylib 5.5 et le compile avec votre gcc dans le
dossier `raylib/` du projet (ignoré par Git). Il faut `git`, `gcc` et
`mingw32-make` dans le PATH (fournis par WinLibs ou MSYS2).

## Compiler et lancer

Avec `make` (Linux, macOS, ou Windows avec MinGW) :

```
make          # produit l'exécutable ecobots
./ecobots
make test     # lance les tests unitaires du module simulation
```

Sans `make`, sous Windows (Code::Blocks, CLion ou ligne de commande) :

```
gcc -Wall -std=c99 -o ecobots.exe src/main.c src/simulation.c src/affichage.c src/console.c
```

Avec **Code::Blocks** : ouvrir `EcoBots.cbp` (Fichier > Ouvrir), puis F9
(compiler et exécuter). Le projet range les fichiers en trois dossiers :
Headers, Sous-programmes et Main. Deux cibles sont proposées dans la liste
« Build target » : **Graphique** (par défaut) et **Console**.

Version graphique avec make : `make graphique` puis `./ecobots_graphique`.

Avec **VS Code** : Ctrl+Shift+B compile (tâche définie dans `.vscode/tasks.json`).

## Commandes

| Touche | Action |
|---|---|
| Z / Q / S / D | déplacer le drone (haut / gauche / bas / droite), aussi les flèches en version graphique |
| I / J / K / L | déplacer le robot (haut / gauche / bas / droite) |
| X | quitter |

Au lancement, on choisit une carte fixe (1) ou une carte générée
aléatoirement (2).

## Règles

- Grille de 20 × 40. Cases : libre `.`, obstacle, centre de collecte `C`,
  station de recharge `S`, déchet détecté `*`. Les obstacles ont un aspect :
  forêt `#`, plan d'eau `~`, rochers `^` ou barrière `=`.
- À chaque tour, un déchet peut apparaître (5 %) sur une case libre. Il reste
  invisible tant que le drone n'est pas passé sur sa case ou sur une des
  8 cases voisines.
- Le robot ramasse automatiquement un déchet détecté (3 au maximum) et dépose
  son chargement en arrivant sur le centre.
- Fin : touche X, 20 déchets collectés, 3 000 tours, ou robot en panne de
  batterie loin d'une station.

## Extensions réalisées

1. **Génération aléatoire de la réserve** (`genererReserve`) : zones
   d'obstacles créées à partir de graines, centre et stations placés au
   hasard, vérification par propagation que la réserve est accessible
   depuis le centre.
2. **Batterie et stations de recharge** : chaque déplacement consomme de la
   batterie (le robot chargé consomme double), un engin à 0 ne bouge plus,
   les stations et le centre rechargent de 10 points par tour, alerte sous
   20 %.

## Organisation du code

| Fichier | Rôle |
|---|---|
| `src/simulation.c/.h` | types, constantes et règles. Aucun affichage ni saisie. |
| `src/affichage.c/.h` | tous les affichages (grille, panneau, bilan). Lit la simulation en `const`. |
| `src/console.c/.h` | accès bas niveau à la console : curseur, couleurs, pause, clavier non bloquant. |
| `src/main.c` | menu, boucle principale, traduction des touches en appels de la simulation. |
| `src/affichage_graphique.c/.h` | affichage graphique raylib (fenêtre, décor, engins, panneau). |
| `src/main_graphique.c` | boucle principale de la version graphique. |
| `tests/tests_simulation.c` | tests unitaires du module simulation. |

`console.c` utilise `<windows.h>` et `<conio.h>` sous Windows, et les
séquences ANSI sous Linux/macOS. Si le module `affichage_console.h` fourni en
cours doit être utilisé, il suffit de réécrire `console.c` avec ses
fonctions : `affichage.c` et `main.c` ne changent pas.

Voir aussi [docs/modifications.md](docs/modifications.md) (écarts par
rapport au rendu de mi-parcours), [docs/graphe_appels.md](docs/graphe_appels.md)
et [docs/raylib.md](docs/raylib.md) (fonctions raylib utilisées, à savoir
expliquer en soutenance).

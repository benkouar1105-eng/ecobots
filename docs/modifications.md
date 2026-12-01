# Modifications par rapport au rendu de mi-parcours

Ce fichier sert de base à la partie 2 du compte rendu final.

## Données

- `TypeCase` contient une valeur de plus, `STATION` (extension 2).
- `Drone` et `Robot` ont un champ `batterie` (extension 2).
- `Simulation` a deux champs de plus :
  - `raisonFin` : pourquoi la simulation s'est arrêtée (`FIN_UTILISATEUR`,
    `FIN_OBJECTIF`, `FIN_TOURS`, `FIN_PANNE`), pour que le bilan l'affiche ;
  - `evenement` : dernier événement notable (ramassage, robot plein, dépôt,
    déplacement refusé, batterie vide). Le module simulation n'affiche rien :
    il range l'événement, et le module affichage écrit le message.
- Nouvelles constantes : `NB_STATIONS`, `TAUX_ACCESSIBLE`, `COUT_DRONE`,
  `COUT_ROBOT_VIDE`, `COUT_ROBOT_CHARGE`.

## Sous-programmes

- `initialiserSimulation(Simulation *sim, int carteAleatoire)` reçoit un
  paramètre pour choisir la carte fixe ou la génération aléatoire.
- Ajouts dans le module simulation :
  - `chargerCarte` : remplit la grille à partir de la carte texte ;
  - `estDansGrille` : test réutilisé par `deplacer`, `detecterDechets`,
    `genererReserve` ;
  - `placerDechet` : pose un déchet si la case est valide. Utilisé par
    `faireApparaitreDechet` et par les tests ;
  - `compterDechetsARamasser` : utilisé par le panneau d'informations ;
  - `estStation` : utilisé par `rechargerEngins` et `verifierFin`.
- Ajouts dans le module affichage : `afficherMenu` (choix de la carte) et
  `afficherCadre` (cadre dessiné une seule fois pour éviter le
  clignotement).
- `gererRobot` n'est plus appelé par `main` mais directement par
  `deplacerRobot`, comme indiqué dans le tableau des sous-programmes.
- Nouveau module `console.c/.h` entre `affichage.c` et la console, pour que
  le programme compile sous Windows et sous Linux (voir README).

## Boucle principale

- Toutes les touches en attente sont traitées à chaque tour (et non une
  seule), sinon les appuis répétés s'accumulent et le drone répond avec
  du retard.
- `rechargerEngins` est appelé à chaque tour (extension 2).
- Nouvelle condition de fin : robot à 0 de batterie hors d'une station.

## Aspect des obstacles et version graphique

- Nouveau type `TypeDecor` (`DECOR_FORET`, `DECOR_EAU`, `DECOR_ROCHER`,
  `DECOR_BARRIERE`) et tableau `decor[HAUTEUR][LARGEUR]` dans `Simulation`.
  Il ne change pas les règles (tous restent des `OBSTACLE`), il sert
  seulement à l'affichage. La carte fixe utilise `#`, `~`, `^` et `=`.
  `genererReserve` donne un type à chaque zone et ajoute `NB_BARRIERES`
  segments de barrière.
- Version graphique ajoutée en plus de la console (autorisée par le sujet) :
  `affichage_graphique.c/.h` et `main_graphique.c`, avec raylib. Le module
  simulation n'a pas changé pour cela, ce qui montre la séparation
  moteur / IHM.

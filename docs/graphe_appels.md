# Graphe d'appels

```mermaid
flowchart LR
  main --> initialiserConsole
  main --> afficherMenu
  main --> lireTouche
  main --> toucheAppuyee
  main --> initialiserSimulation
  main --> afficherCadre
  main --> traiterTouche
  main --> faireApparaitreDechet
  main --> detecterDechets
  main --> rechargerEngins
  main --> verifierFin
  main --> afficherReserve
  main --> afficherInfos
  main --> attendre
  main --> afficherBilan
  main --> restaurerConsole

  initialiserSimulation --> chargerCarte
  initialiserSimulation --> genererReserve
  genererReserve --> tirerCaseLibre
  genererReserve --> propagerDepuis
  propagerDepuis --> estDansGrille

  traiterTouche --> deplacerDrone
  traiterTouche --> deplacerRobot
  traiterTouche --> arreterSimulation
  deplacerDrone --> deplacer
  deplacerDrone --> consommerBatterie
  deplacerRobot --> deplacer
  deplacerRobot --> consommerBatterie
  deplacerRobot --> gererRobot
  deplacer --> estDansGrille
  detecterDechets --> estDansGrille
  faireApparaitreDechet --> placerDechet
  placerDechet --> estDansGrille
  rechargerEngins --> estStation
  verifierFin --> estStation

  afficherInfos --> compterDechetsARamasser
  afficherInfos --> afficherBatterie
  afficherInfos --> texteEvenement
  afficherReserve --> afficherCaractere
  afficherMenu --> effacerEcran
  afficherCadre --> effacerEcran
  afficherCadre --> allerA
  afficherReserve --> allerA
  afficherCaractere --> changerCouleur
  attendre --> attendreMs
```

## Version graphique

```mermaid
flowchart LR
  main_graphique --> ouvrirFenetre
  main_graphique --> dessinerMenu
  main_graphique --> initialiserSimulation
  main_graphique --> lireClavier
  main_graphique --> faireApparaitreDechet
  main_graphique --> detecterDechets
  main_graphique --> rechargerEngins
  main_graphique --> verifierFin
  main_graphique --> dessinerJeu
  main_graphique --> dessinerFin
  main_graphique --> fermerFenetre
  lireClavier --> deplacerDrone
  lireClavier --> deplacerRobot
  lireClavier --> arreterSimulation
  dessinerMenu --> bouton
  dessinerJeu --> dessinerScene
  dessinerFin --> dessinerScene
  dessinerScene --> dessinerHerbe
  dessinerScene --> dessinerArbre
  dessinerScene --> dessinerEau
  dessinerScene --> dessinerRocher
  dessinerScene --> dessinerBarriere
  dessinerScene --> dessinerCentre
  dessinerScene --> dessinerStation
  dessinerScene --> dessinerDechet
  dessinerScene --> dessinerRobot
  dessinerScene --> dessinerDrone
  dessinerScene --> dessinerPanneau
  dessinerPanneau --> jaugeBatterie
  dessinerPanneau --> compterDechetsARamasser
  dessinerJeu --> afficherEcranVirtuel
```

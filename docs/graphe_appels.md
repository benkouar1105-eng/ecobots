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

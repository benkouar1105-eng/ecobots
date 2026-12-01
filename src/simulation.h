/*
 * simulation.h
 * Module simulation : types, constantes et sous-programmes qui modifient
 * l'etat de la simulation EcoBots.
 * Ce module ne fait AUCUN affichage et AUCUNE saisie clavier
 * (separation moteur de simulation / IHM demandee par le sujet).
 */
#ifndef SIMULATION_H
#define SIMULATION_H

/* ---------- Constantes de la simulation de base ---------- */
#define HAUTEUR            20   /* nombre de lignes de la grille            */
#define LARGEUR            40   /* nombre de colonnes de la grille          */
#define CAPACITE_ROBOT      3   /* dechets transportes au maximum           */
#define PROBA_APPARITION    5   /* chance (en %) d'apparition par tour      */
#define NB_ESSAIS_MAX      50   /* essais pour trouver une case libre       */
#define OBJECTIF_COLLECTE  20   /* dechets a collecter pour gagner          */
#define TOURS_MAX        3000   /* duree maximale (en tours)                */
#define DELAI             100   /* pause entre deux tours (ms)              */

/* ---------- Constantes de l'extension 1 (reserve aleatoire) ---------- */
#define TAUX_OBSTACLES     20   /* % maximum de cases obstacles             */
#define NB_GRAINES          8   /* nombre de zones d'obstacles              */
#define NB_STATIONS         2   /* stations de recharge (en plus du centre) */
#define TAUX_ACCESSIBLE    90   /* % minimum de cases libres atteignables   */
#define NB_BARRIERES        3   /* segments de barriere                     */

/* ---------- Constantes de l'extension 2 (batterie) ---------- */
#define BATTERIE_MAX      100   /* niveau de batterie maximal               */
#define RECHARGE           10   /* points recuperes par tour sur station    */
#define SEUIL_ALERTE       20   /* alerte batterie faible (en %)            */
#define COUT_DRONE          1   /* cout d'un deplacement du drone           */
#define COUT_ROBOT_VIDE     1   /* cout d'un deplacement du robot vide      */
#define COUT_ROBOT_CHARGE   2   /* cout d'un deplacement du robot charge    */

/* Raisons possibles de la fin de la simulation */
#define FIN_AUCUNE          0
#define FIN_UTILISATEUR     1
#define FIN_OBJECTIF        2
#define FIN_TOURS           3
#define FIN_PANNE           4   /* robot en panne de batterie hors station */

/* Evenements du dernier tour (lus par l'IHM pour afficher un message) */
#define EVT_AUCUN           0
#define EVT_RAMASSAGE       1
#define EVT_ROBOT_PLEIN     2
#define EVT_DEPOT           3
#define EVT_BLOQUE          4   /* deplacement refuse (obstacle / bord)  */
#define EVT_BATTERIE_VIDE   5   /* engin immobilise, batterie a 0        */

/* ---------- Types ---------- */

/* Contenu d'une case de la reserve */
typedef enum { LIBRE, OBSTACLE, CENTRE, DECHET, STATION } TypeCase;

/* Aspect d'un obstacle (utile seulement a l'affichage) */
typedef enum { DECOR_AUCUN, DECOR_FORET, DECOR_EAU, DECOR_ROCHER,
               DECOR_BARRIERE } TypeDecor;

/* Coordonnees d'une case */
typedef struct {
    int ligne;
    int colonne;
} Position;

/* Drone de surveillance */
typedef struct {
    Position pos;
    int nbDeplacements;
    int batterie;          /* extension 2 : 0 a BATTERIE_MAX */
} Drone;

/* Robot de collecte */
typedef struct {
    Position pos;
    int charge;            /* dechets transportes (0 a CAPACITE_ROBOT) */
    int nbDeplacements;
    int batterie;          /* extension 2 : 0 a BATTERIE_MAX */
} Robot;

/* Etat complet de la simulation */
typedef struct {
    TypeCase grille[HAUTEUR][LARGEUR]; /* carte de la reserve              */
    int connu[HAUTEUR][LARGEUR];       /* 1 si le dechet a ete detecte     */
    TypeDecor decor[HAUTEUR][LARGEUR]; /* aspect des obstacles             */
    Position centre;                   /* position du centre de collecte   */
    Drone drone;
    Robot robot;
    int nbPresents;    /* dechets actuellement dans la reserve            */
    int nbDetectes;    /* dechets detectes depuis le debut                */
    int nbCollectes;   /* dechets deposes au centre                       */
    int nbTours;       /* tours de boucle effectues                       */
    int enCours;       /* 1 tant que la simulation continue               */
    int raisonFin;     /* FIN_xxx                                         */
    int evenement;     /* EVT_xxx : dernier evenement notable             */
} Simulation;

/* ---------- Sous-programmes ---------- */

/* Initialisation */
void initialiserSimulation(Simulation *sim, int carteAleatoire);
void chargerCarte(Simulation *sim, const char carte[HAUTEUR][LARGEUR + 1]);
void genererReserve(Simulation *sim);                 /* extension 1 */

/* Deplacements */
int  estDansGrille(int l, int c);
int  deplacer(const Simulation *sim, Position *pos, int dl, int dc);
void deplacerDrone(Simulation *sim, int dl, int dc);
void deplacerRobot(Simulation *sim, int dl, int dc);

/* Regles de la simulation */
void detecterDechets(Simulation *sim);
int  placerDechet(Simulation *sim, int l, int c);
void faireApparaitreDechet(Simulation *sim);
void gererRobot(Simulation *sim);
void verifierFin(Simulation *sim);
void arreterSimulation(Simulation *sim);
int  compterDechetsARamasser(const Simulation *sim);

/* Extension 2 : batterie */
int  consommerBatterie(int *batterie, int cout);
int  estStation(const Simulation *sim, Position pos);
void rechargerEngins(Simulation *sim);

#endif

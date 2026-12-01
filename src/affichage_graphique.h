/*
 * affichage_graphique.h
 * Module d'affichage graphique (bibliotheque raylib), propose EN PLUS du
 * mode console. Comme affichage.c, il lit la simulation en lecture seule
 * et ne modifie jamais ses donnees.
 */
#ifndef AFFICHAGE_GRAPHIQUE_H
#define AFFICHAGE_GRAPHIQUE_H

#include "simulation.h"

/* Zone de jeu dessinee sur l'ecran "virtuel". L'ecran virtuel s'adapte
 * aux proportions de la fenetre (plein ecran compris) puis est agrandi
 * pour remplir toute la fenetre. */
#define ZONE_LARGEUR   1680
#define ZONE_HAUTEUR    760
#define TAILLE_CASE      32   /* taille d'une case en pixels */

#define NB_SKINS          3   /* apparences au choix pour chaque engin */

/* Reglages choisis dans le menu Options */
typedef struct {
    int carteAleatoire;   /* 0 : carte fixe, 1 : carte aleatoire        */
    int skinDrone;        /* 0 a NB_SKINS - 1                            */
    int skinRobot;        /* 0 a NB_SKINS - 1                            */
    int pleinEcran;       /* 1 : plein ecran                             */
} Reglages;

/* Choix possibles dans les menus */
#define CHOIX_RIEN        0
#define CHOIX_JOUER       1
#define CHOIX_OPTIONS     2
#define CHOIX_QUITTER     3
#define CHOIX_REPRENDRE   4
#define CHOIX_REJOUER     5
#define CHOIX_MENU        6
#define CHOIX_RETOUR      7

void ouvrirFenetre(int pleinEcran);
void changerPleinEcran(int pleinEcran);
void fermerFenetre(void);
int  fenetreFermee(void);
void preparerPartie(const Reglages *reglages);  /* remet l'affichage a 0 */

int  dessinerMenu(void);                        /* retourne CHOIX_xxx   */
int  dessinerOptions(Reglages *reglages);       /* CHOIX_RETOUR ou RIEN */
void dessinerJeu(const Simulation *sim, float dt);
int  dessinerPause(const Simulation *sim, float dt);
int  dessinerFin(const Simulation *sim, float dt);

const char *nomSkinDrone(int skin);
const char *nomSkinRobot(int skin);

#endif

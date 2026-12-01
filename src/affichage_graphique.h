/*
 * affichage_graphique.h
 * Module d'affichage graphique (bibliotheque raylib), propose EN PLUS du
 * mode console. Comme affichage.c, il lit la simulation en lecture seule
 * et ne modifie jamais ses donnees.
 */
#ifndef AFFICHAGE_GRAPHIQUE_H
#define AFFICHAGE_GRAPHIQUE_H

#include "simulation.h"

/* Taille de l'ecran "virtuel" sur lequel tout est dessine.
 * Il est ensuite agrandi ou reduit pour remplir la fenetre. */
#define ECRAN_LARGEUR   1680
#define ECRAN_HAUTEUR    760
#define TAILLE_CASE       32   /* taille d'une case en pixels */

/* Ce que l'utilisateur a choisi dans le menu */
#define MENU_RIEN         0
#define MENU_CARTE_FIXE   1
#define MENU_ALEATOIRE    2
#define MENU_QUITTER      3

void ouvrirFenetre(void);
void fermerFenetre(void);
int  fenetreFermee(void);

int  dessinerMenu(void);                       /* retourne MENU_xxx     */
void dessinerJeu(const Simulation *sim, float dt);
void dessinerFin(const Simulation *sim, float dt);

#endif

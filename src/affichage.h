/*
 * affichage.h
 * Module affichage : tous les sous-programmes d'affichage console.
 * Ils recoivent la simulation en lecture seule (const Simulation *).
 */
#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "simulation.h"

void afficherMenu(void);
void afficherCadre(void);
void afficherReserve(const Simulation *sim);
void afficherInfos(const Simulation *sim);
void afficherBilan(const Simulation *sim);
void afficherRejouer(void);
void attendre(int ms);

#endif

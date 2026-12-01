/*
 * main.c
 * Programme principal d'EcoBots : menu, boucle de simulation et
 * lecture non bloquante du clavier. Chaque touche est traduite en appel
 * d'un sous-programme du module simulation.
 */
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include "simulation.h"
#include "affichage.h"
#include "console.h"

/* Traduit une touche en action sur la simulation. */
static void traiterTouche(Simulation *sim, char touche)
{
    switch (touche) {
        /* drone : Z Q S D */
        case 'Z': deplacerDrone(sim, -1,  0); break;
        case 'Q': deplacerDrone(sim,  0, -1); break;
        case 'S': deplacerDrone(sim,  1,  0); break;
        case 'D': deplacerDrone(sim,  0,  1); break;
        /* robot : I J K L (gererRobot est appele par deplacerRobot) */
        case 'I': deplacerRobot(sim, -1,  0); break;
        case 'J': deplacerRobot(sim,  0, -1); break;
        case 'K': deplacerRobot(sim,  1,  0); break;
        case 'L': deplacerRobot(sim,  0,  1); break;
        /* extension 4 : fil de recuperation */
        case 'F': lancerFil(sim); break;
        /* quitter */
        case 'X': arreterSimulation(sim); break;
        default: break;
    }
}

/* Joue une partie complete. Retourne 1 si le joueur veut rejouer. */
static int jouerPartie(Simulation *sim)
{
    char touche = 0;

    /* Menu : carte fixe ou aleatoire (extension 1) */
    afficherMenu();
    while (touche != '1' && touche != '2' && touche != 'X')
        touche = (char)toupper(lireTouche());
    if (touche == 'X')
        return 0;
    initialiserSimulation(sim, touche == '2');

    afficherCadre();
    afficherReserve(sim);
    afficherInfos(sim);

    /* Boucle de simulation */
    while (sim->enCours) {
        /* on traite toutes les touches en attente (lecture non bloquante) */
        while (toucheAppuyee() && sim->enCours) {
            touche = (char)toupper(lireTouche());
            traiterTouche(sim, touche);
        }

        faireApparaitreDechet(sim);
        detecterDechets(sim);
        rechargerEngins(sim);          /* extension 2 */
        gererRetourAuto(sim);          /* extension 3 */
        mettreAJourFil(sim);           /* extension 4 */
        sim->nbTours++;
        verifierFin(sim);

        afficherReserve(sim);
        afficherInfos(sim);
        attendre(DELAI);
    }

    afficherBilan(sim);
    afficherRejouer();
    touche = (char)toupper(lireTouche());
    return touche == 'R';
}

int main(void)
{
    static Simulation sim;     /* static : la structure est assez grosse */

    srand((unsigned int)time(NULL));
    initialiserConsole();
    while (jouerPartie(&sim)) {
        /* on recommence tant que le joueur appuie sur R */
    }
    restaurerConsole();
    return 0;
}

/*
 * main_graphique.c
 * Programme principal de la version graphique (raylib) d'EcoBots.
 * La simulation est exactement la meme que dans la version console :
 * seuls l'affichage et la lecture du clavier changent.
 *
 * raylib affiche environ 60 images par seconde. La simulation, elle,
 * avance d'un tour tous les DELAI millisecondes, comme en console.
 */
#include <stdlib.h>
#include <time.h>
#include "raylib.h"
#include "simulation.h"
#include "affichage_graphique.h"

/* Touche appuyee, ou maintenue (repetition automatique) */
static int touche(int code)
{
    return IsKeyPressed(code) || IsKeyPressedRepeat(code);
}

/* Lit le clavier et appelle les sous-programmes de la simulation.
 * Les lettres sont lues avec GetCharPressed() : on obtient le caractere
 * tape, ce qui fonctionne avec un clavier AZERTY comme QWERTY. */
static void lireClavier(Simulation *sim)
{
    int car = GetCharPressed();

    while (car > 0) {
        switch (car) {
            case 'z': case 'Z': deplacerDrone(sim, -1,  0); break;
            case 'q': case 'Q': deplacerDrone(sim,  0, -1); break;
            case 's': case 'S': deplacerDrone(sim,  1,  0); break;
            case 'd': case 'D': deplacerDrone(sim,  0,  1); break;
            case 'i': case 'I': deplacerRobot(sim, -1,  0); break;
            case 'j': case 'J': deplacerRobot(sim,  0, -1); break;
            case 'k': case 'K': deplacerRobot(sim,  1,  0); break;
            case 'l': case 'L': deplacerRobot(sim,  0,  1); break;
            case 'f': case 'F': lancerFil(sim);             break;
            case 'x': case 'X': arreterSimulation(sim);     break;
            default: break;
        }
        car = GetCharPressed();
    }

    /* fleches pour le drone, Echap pour quitter */
    if (touche(KEY_UP))    deplacerDrone(sim, -1,  0);
    if (touche(KEY_LEFT))  deplacerDrone(sim,  0, -1);
    if (touche(KEY_DOWN))  deplacerDrone(sim,  1,  0);
    if (touche(KEY_RIGHT)) deplacerDrone(sim,  0,  1);
    if (IsKeyPressed(KEY_ESCAPE)) arreterSimulation(sim);
}

int main(void)
{
    static Simulation sim;
    int choix = MENU_RIEN;
    float attente = 0.0f;      /* temps ecoule depuis le dernier tour (ms) */

    srand((unsigned int)time(NULL));
    ouvrirFenetre();

    /* Menu : carte fixe ou aleatoire */
    while (choix == MENU_RIEN && !fenetreFermee()) {
        choix = dessinerMenu();
        if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) choix = MENU_CARTE_FIXE;
        if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) choix = MENU_ALEATOIRE;
        if (IsKeyPressed(KEY_ESCAPE)) choix = MENU_QUITTER;
    }
    if (choix != MENU_CARTE_FIXE && choix != MENU_ALEATOIRE) {
        fermerFenetre();
        return 0;
    }
    initialiserSimulation(&sim, choix == MENU_ALEATOIRE);

    /* Boucle de simulation */
    while (sim.enCours && !fenetreFermee()) {
        float dt = GetFrameTime();

        lireClavier(&sim);

        attente += dt * 1000.0f;
        while (attente >= DELAI && sim.enCours) {
            faireApparaitreDechet(&sim);
            detecterDechets(&sim);
            rechargerEngins(&sim);
            gererRetourAuto(&sim);
            mettreAJourFil(&sim);
            sim.nbTours++;
            verifierFin(&sim);
            attente -= DELAI;
        }

        dessinerJeu(&sim, dt);
    }

    /* Ecran de fin (on vide d'abord les touches deja appuyees) */
    while (GetCharPressed() > 0) { }
    while (!fenetreFermee()) {
        dessinerFin(&sim, GetFrameTime());
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)
            || IsKeyPressed(KEY_ESCAPE))
            break;
    }

    fermerFenetre();
    return 0;
}

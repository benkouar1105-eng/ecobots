/*
 * main_graphique.c
 * Programme principal de la version graphique (raylib) d'EcoBots.
 * La simulation est exactement la meme que dans la version console :
 * seuls l'affichage et la lecture du clavier changent.
 *
 * Le programme passe d'un ecran a l'autre (menu, options, jeu, pause,
 * fin) : c'est une petite "machine a etats".
 *
 * raylib affiche environ 60 images par seconde. La simulation, elle,
 * avance d'un tour tous les DELAI millisecondes, comme en console.
 */
#include <stdlib.h>
#include <time.h>
#include "raylib.h"
#include "simulation.h"
#include "affichage_graphique.h"

/* Ecrans du programme */
#define ETAT_MENU     0
#define ETAT_OPTIONS  1
#define ETAT_JEU      2
#define ETAT_PAUSE    3
#define ETAT_FIN      4
#define ETAT_QUITTER  5

/* Touche appuyee, ou maintenue (repetition automatique) */
static int touche(int code)
{
    return IsKeyPressed(code) || IsKeyPressedRepeat(code);
}

/* Vide les caracteres tapes pendant un menu */
static void viderClavier(void)
{
    while (GetCharPressed() > 0) { }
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

    /* fleches pour le drone */
    if (touche(KEY_UP))    deplacerDrone(sim, -1,  0);
    if (touche(KEY_LEFT))  deplacerDrone(sim,  0, -1);
    if (touche(KEY_DOWN))  deplacerDrone(sim,  1,  0);
    if (touche(KEY_RIGHT)) deplacerDrone(sim,  0,  1);
}

/* Fait avancer la simulation d'un tour */
static void jouerTour(Simulation *sim)
{
    faireApparaitreDechet(sim);
    detecterDechets(sim);
    rechargerEngins(sim);       /* extension 2 */
    gererRetourAuto(sim);       /* extension 3 */
    mettreAJourFil(sim);        /* extension 4 */
    sim->nbTours++;
    verifierFin(sim);
}

/* Prepare une nouvelle partie avec les reglages choisis */
static void nouvellePartie(Simulation *sim, const Reglages *reglages)
{
    initialiserSimulation(sim, reglages->carteAleatoire);
    preparerPartie(reglages);
    viderClavier();
}

int main(void)
{
    static Simulation sim;
    Reglages reglages = { 0, 0, 0, 1 };   /* carte fixe, skins 0, plein ecran */
    int etat = ETAT_MENU, choix;
    float attente = 0.0f;                 /* temps depuis le dernier tour (ms) */

    srand((unsigned int)time(NULL));
    ouvrirFenetre(reglages.pleinEcran);
    preparerPartie(&reglages);

    while (etat != ETAT_QUITTER && !fenetreFermee()) {
        float dt = GetFrameTime();

        /* F11 : plein ecran ou fenetre, depuis n'importe quel ecran */
        if (IsKeyPressed(KEY_F11)) {
            reglages.pleinEcran = !reglages.pleinEcran;
            changerPleinEcran(reglages.pleinEcran);
        }

        switch (etat) {
            case ETAT_MENU:
                choix = dessinerMenu();
                if (choix == CHOIX_JOUER) {
                    nouvellePartie(&sim, &reglages);
                    attente = 0;
                    etat = ETAT_JEU;
                } else if (choix == CHOIX_OPTIONS) {
                    etat = ETAT_OPTIONS;
                } else if (choix == CHOIX_QUITTER) {
                    etat = ETAT_QUITTER;
                }
                break;

            case ETAT_OPTIONS:
                if (dessinerOptions(&reglages) == CHOIX_RETOUR)
                    etat = ETAT_MENU;
                break;

            case ETAT_JEU:
                if (IsKeyPressed(KEY_ESCAPE)) {
                    /* on dessine quand meme cette image : sinon l'ecran de
                     * pause verrait encore la touche Echap appuyee */
                    dessinerJeu(&sim, dt);
                    etat = ETAT_PAUSE;
                    break;
                }
                lireClavier(&sim);
                attente += dt * 1000.0f;
                while (attente >= DELAI && sim.enCours) {
                    jouerTour(&sim);
                    attente -= DELAI;
                }
                dessinerJeu(&sim, dt);
                if (!sim.enCours) {
                    viderClavier();
                    etat = ETAT_FIN;
                }
                break;

            case ETAT_PAUSE:
                choix = dessinerPause(&sim, dt);
                if (choix == CHOIX_REPRENDRE) {
                    viderClavier();
                    etat = ETAT_JEU;
                } else if (choix == CHOIX_REJOUER) {
                    nouvellePartie(&sim, &reglages);
                    attente = 0;
                    etat = ETAT_JEU;
                } else if (choix == CHOIX_MENU) {
                    etat = ETAT_MENU;
                } else if (choix == CHOIX_QUITTER) {
                    etat = ETAT_QUITTER;
                }
                break;

            case ETAT_FIN:
                choix = dessinerFin(&sim, dt);
                if (choix == CHOIX_REJOUER) {
                    nouvellePartie(&sim, &reglages);
                    attente = 0;
                    etat = ETAT_JEU;
                } else if (choix == CHOIX_MENU) {
                    etat = ETAT_MENU;
                } else if (choix == CHOIX_QUITTER) {
                    etat = ETAT_QUITTER;
                }
                break;

            default:
                etat = ETAT_QUITTER;
                break;
        }
    }

    fermerFenetre();
    return 0;
}

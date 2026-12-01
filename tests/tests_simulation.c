/*
 * tests_simulation.c
 * Tests unitaires du module simulation (aucun affichage console requis).
 * Compilation : make test
 */
#include <stdio.h>
#include <stdlib.h>
#include "../src/simulation.h"

static int nbTests = 0, nbEchecs = 0;

#define VERIFIER(cond, msg) do {                                   \
        nbTests++;                                                 \
        if (!(cond)) { nbEchecs++; printf("ECHEC : %s\n", msg); }  \
    } while (0)

/* Simulation vide (que des cases libres), centre en (5, 5). */
static void simulationVide(Simulation *sim)
{
    int l, c;
    initialiserSimulation(sim, 0);
    for (l = 0; l < HAUTEUR; l++)
        for (c = 0; c < LARGEUR; c++) {
            sim->grille[l][c] = LIBRE;
            sim->connu[l][c] = 0;
        }
    sim->centre.ligne = 5;
    sim->centre.colonne = 5;
    sim->grille[5][5] = CENTRE;
    sim->drone.pos = sim->centre;
    sim->robot.pos = sim->centre;
}

/* Deplace le robot sans attendre la lenteur due a la charge. */
static void bougerRobot(Simulation *sim, int dl, int dc)
{
    sim->robot.attenteDeplacement = 0;
    deplacerRobot(sim, dl, dc);
}

static void testInitialisation(void)
{
    Simulation sim;
    initialiserSimulation(&sim, 0);
    VERIFIER(sim.grille[sim.centre.ligne][sim.centre.colonne] == CENTRE,
             "le centre est sur une case CENTRE");
    VERIFIER(sim.drone.pos.ligne == sim.centre.ligne
             && sim.drone.pos.colonne == sim.centre.colonne,
             "le drone demarre sur le centre");
    VERIFIER(sim.robot.pos.ligne == sim.centre.ligne
             && sim.robot.pos.colonne == sim.centre.colonne,
             "le robot demarre sur le centre");
    VERIFIER(sim.nbCollectes == 0 && sim.nbTours == 0 && sim.enCours == 1,
             "compteurs a 0 et simulation en cours");
    VERIFIER(sim.drone.batterie == BATTERIE_MAX
             && sim.robot.batterie == BATTERIE_MAX, "batteries pleines");
}

static void testDeplacer(void)
{
    Simulation sim;
    Position p;
    simulationVide(&sim);

    p.ligne = 0; p.colonne = 0;
    VERIFIER(deplacer(&sim, &p, -1, 0) == 0 && p.ligne == 0,
             "refus de sortir par le haut");
    VERIFIER(deplacer(&sim, &p, 0, -1) == 0 && p.colonne == 0,
             "refus de sortir par la gauche");
    p.ligne = HAUTEUR - 1; p.colonne = LARGEUR - 1;
    VERIFIER(deplacer(&sim, &p, 1, 0) == 0, "refus de sortir par le bas");
    VERIFIER(deplacer(&sim, &p, 0, 1) == 0, "refus de sortir par la droite");

    p.ligne = 3; p.colonne = 3;
    sim.grille[2][3] = OBSTACLE;
    VERIFIER(deplacer(&sim, &p, -1, 0) == 0 && p.ligne == 3,
             "refus d'aller sur un obstacle");
    VERIFIER(deplacer(&sim, &p, 1, 0) == 1 && p.ligne == 4,
             "deplacement sur une case libre");
}

static void testDetection(void)
{
    Simulation sim;
    simulationVide(&sim);
    sim.drone.pos.ligne = 10; sim.drone.pos.colonne = 10;

    placerDechet(&sim, 11, 11);   /* voisin en diagonale */
    placerDechet(&sim, 12, 10);   /* a 2 cases : hors de portee */
    detecterDechets(&sim);
    VERIFIER(sim.connu[11][11] == 1, "dechet voisin detecte");
    VERIFIER(sim.connu[12][10] == 0, "dechet a 2 cases non detecte");
    VERIFIER(sim.nbDetectes == 1, "un seul dechet compte");
    detecterDechets(&sim);
    VERIFIER(sim.nbDetectes == 1, "un dechet n'est pas compte deux fois");

    /* drone dans un coin : pas de sortie de tableau */
    sim.drone.pos.ligne = 0; sim.drone.pos.colonne = 0;
    placerDechet(&sim, 1, 1);
    detecterDechets(&sim);
    VERIFIER(sim.connu[1][1] == 1, "detection depuis un coin");
}

static void testApparition(void)
{
    Simulation sim;
    int i;
    simulationVide(&sim);

    VERIFIER(placerDechet(&sim, sim.robot.pos.ligne, sim.robot.pos.colonne) == 0,
             "pas de dechet sous le robot");
    VERIFIER(placerDechet(&sim, 5, 5) == 0, "pas de dechet sur le centre");
    sim.grille[0][0] = OBSTACLE;
    VERIFIER(placerDechet(&sim, 0, 0) == 0, "pas de dechet sur un obstacle");

    for (i = 0; i < 2000; i++)
        faireApparaitreDechet(&sim);
    VERIFIER(sim.nbPresents > 40 && sim.nbPresents < 170,
             "environ 5 % d'apparitions sur 2000 tours");
}

static void testRobot(void)
{
    Simulation sim;
    int i;
    simulationVide(&sim);

    /* dechet non detecte : pas de ramassage */
    placerDechet(&sim, 5, 6);
    bougerRobot(&sim, 0, 1);
    VERIFIER(sim.robot.charge == 0 && sim.grille[5][6] == DECHET,
             "un dechet non detecte n'est pas ramasse");

    /* dechet detecte : ramassage */
    bougerRobot(&sim, 0, -1);
    sim.connu[5][6] = 1;
    bougerRobot(&sim, 0, 1);
    VERIFIER(sim.robot.charge == 1 && sim.grille[5][6] == LIBRE
             && sim.nbPresents == 0, "dechet detecte ramasse");

    /* capacite maximale */
    for (i = 0; i < CAPACITE_ROBOT; i++) {
        placerDechet(&sim, 6 + i, 6);
        sim.connu[6 + i][6] = 1;
    }
    for (i = 0; i < CAPACITE_ROBOT; i++)
        bougerRobot(&sim, 1, 0);
    VERIFIER(sim.robot.charge == CAPACITE_ROBOT, "robot plein");
    VERIFIER(sim.grille[5 + CAPACITE_ROBOT][6] == DECHET
             && sim.evenement == EVT_ROBOT_PLEIN,
             "le robot plein laisse le dernier dechet");

    /* depot au centre */
    sim.robot.pos.ligne = 5; sim.robot.pos.colonne = 4;
    bougerRobot(&sim, 0, 1);
    VERIFIER(sim.nbCollectes == CAPACITE_ROBOT + 0 && sim.robot.charge == 0
             && sim.evenement == EVT_DEPOT, "depot au centre");
}

static void testFin(void)
{
    Simulation sim;
    simulationVide(&sim);

    verifierFin(&sim);
    VERIFIER(sim.enCours == 1, "la simulation continue au debut");

    sim.nbCollectes = OBJECTIF_COLLECTE;
    verifierFin(&sim);
    VERIFIER(sim.enCours == 0 && sim.raisonFin == FIN_OBJECTIF, "objectif atteint");

    simulationVide(&sim);
    sim.nbTours = TOURS_MAX;
    verifierFin(&sim);
    VERIFIER(sim.enCours == 0 && sim.raisonFin == FIN_TOURS, "TOURS_MAX atteint");

    simulationVide(&sim);
    arreterSimulation(&sim);
    VERIFIER(sim.enCours == 0 && sim.raisonFin == FIN_UTILISATEUR, "arret par X");
}

static void testBatterie(void)
{
    Simulation sim;
    int b = 5;
    simulationVide(&sim);

    VERIFIER(consommerBatterie(&b, 3) == 1 && b == 2, "consommation");
    VERIFIER(consommerBatterie(&b, 3) == 0 && b == 2, "batterie insuffisante");

    sim.drone.batterie = 0;
    sim.drone.pos.ligne = 10; sim.drone.pos.colonne = 10;
    deplacerDrone(&sim, 0, 1);
    VERIFIER(sim.drone.pos.colonne == 10 && sim.evenement == EVT_BATTERIE_VIDE,
             "drone immobilise a 0 de batterie");

    sim.robot.charge = 1;
    sim.robot.batterie = BATTERIE_MAX / 2;
    sim.robot.pos.ligne = 10; sim.robot.pos.colonne = 10;
    deplacerRobot(&sim, 0, 1);
    VERIFIER(sim.robot.batterie == BATTERIE_MAX / 2 - COUT_ROBOT_VIDE - COUT_PAR_DECHET,
             "le robot charge consomme plus");
    sim.robot.charge = 3;
    VERIFIER(coutDeplacementRobot(&sim.robot) == COUT_ROBOT_VIDE + 3 * COUT_PAR_DECHET,
             "le cout augmente avec chaque dechet");
    sim.robot.attenteDeplacement = 0;
    sim.robot.pos.colonne = 10;
    deplacerRobot(&sim, 0, 1);
    deplacerRobot(&sim, 0, 1);
    VERIFIER(sim.robot.pos.colonne == 11 && sim.robot.attenteDeplacement == 3 * LENTEUR_PAR_DECHET,
             "robot plein : il doit attendre avant de rebouger");
    while (sim.robot.attenteDeplacement > 0)
        mettreAJourFil(&sim);
    deplacerRobot(&sim, 0, 1);
    VERIFIER(sim.robot.pos.colonne == 12, "le robot repart apres l'attente");
    sim.robot.charge = 1;

    sim.drone.pos = sim.centre;
    sim.drone.batterie = BATTERIE_MAX - 5;
    rechargerEngins(&sim);
    VERIFIER(sim.drone.batterie == BATTERIE_MAX,
             "recharge sur le centre, plafonnee a BATTERIE_MAX");

    sim.grille[12][12] = STATION;
    sim.robot.pos.ligne = 12; sim.robot.pos.colonne = 12;
    sim.robot.batterie = 0;
    rechargerEngins(&sim);
    VERIFIER(sim.robot.batterie == RECHARGE, "recharge sur une station");

    sim.robot.pos.ligne = 13; sim.robot.batterie = 0;
    verifierFin(&sim);
    VERIFIER(sim.enCours == 0 && sim.raisonFin == FIN_PANNE,
             "panne du robot hors station");
}

static void testRetourAuto(void)
{
    Simulation sim;
    int i, dl, dc;
    Position p;
    simulationVide(&sim);           /* centre en (5, 5), aucune station */

    p.ligne = 5; p.colonne = 9;
    VERIFIER(directionVersStation(&sim, p, &dl, &dc) == 1 && dl == 0 && dc == -1,
             "chemin le plus court vers le centre");
    sim.grille[5][8] = OBSTACLE;
    VERIFIER(directionVersStation(&sim, p, &dl, &dc) == 1 && dc == 0,
             "le chemin contourne l'obstacle");
    VERIFIER(directionVersStation(&sim, sim.centre, &dl, &dc) == 0,
             "deja sur une station");

    /* batterie basse : le robot rentre seul, sans que le joueur bouge */
    sim.robot.pos.ligne = 5; sim.robot.pos.colonne = 12;
    sim.robot.batterie = BATTERIE_MAX * (SEUIL_AUTO - 1) / 100;
    gererRetourAuto(&sim);
    VERIFIER(sim.robot.retourAuto == 1, "retour automatique declenche");
    p = sim.robot.pos;
    deplacerRobot(&sim, 1, 0);
    VERIFIER(sim.robot.pos.ligne == p.ligne && sim.evenement == EVT_RETOUR_AUTO,
             "le joueur ne pilote pas pendant le retour");
    for (i = 0; i < 30 && !estStation(&sim, sim.robot.pos); i++)
        gererRetourAuto(&sim);
    VERIFIER(estStation(&sim, sim.robot.pos), "le robot arrive au centre");
    for (i = 0; i < 100 && sim.robot.retourAuto; i++) {
        rechargerEngins(&sim);
        gererRetourAuto(&sim);
    }
    VERIFIER(sim.robot.retourAuto == 0 && sim.robot.batterie == BATTERIE_MAX,
             "batterie pleine : le joueur reprend la main");
}

static void testFil(void)
{
    Simulation sim;
    simulationVide(&sim);
    sim.robot.pos.ligne = 10; sim.robot.pos.colonne = 10;
    placerDechet(&sim, 18, 35);
    sim.connu[18][35] = 1;

    VERIFIER(lancerFil(&sim) == 0 && sim.evenement == EVT_FIL_BLOQUE,
             "fil bloque avant SEUIL_FIL dechets");

    sim.nbCollectes = SEUIL_FIL;
    VERIFIER(lancerFil(&sim) == 1, "fil lance sur un dechet lointain");
    VERIFIER(sim.grille[18][35] == LIBRE && sim.robot.charge == 1
             && sim.robot.pos.colonne == 10, "dechet recupere sans bouger");
    VERIFIER(sim.robot.batterie == BATTERIE_MAX - COUT_FIL, "le fil consomme de la batterie");

    placerDechet(&sim, 2, 2);
    sim.connu[2][2] = 1;
    VERIFIER(lancerFil(&sim) == 0 && sim.evenement == EVT_FIL_ATTENTE,
             "attente entre deux lancers");
    while (sim.robot.attenteFil > 0)
        mettreAJourFil(&sim);
    VERIFIER(lancerFil(&sim) == 1, "nouveau lancer apres l'attente");

    placerDechet(&sim, 3, 3);       /* pas detecte */
    while (sim.robot.attenteFil > 0)
        mettreAJourFil(&sim);
    VERIFIER(lancerFil(&sim) == 0 && sim.evenement == EVT_FIL_SANS_CIBLE,
             "pas de lancer sur un dechet non detecte");
}

static void testGeneration(void)
{
    Simulation sim;
    int essai, l, c;

    for (essai = 0; essai < 50; essai++) {
        int nbObstacles = 0, nbCentres = 0, nbStations = 0;
        initialiserSimulation(&sim, 1);
        for (l = 0; l < HAUTEUR; l++)
            for (c = 0; c < LARGEUR; c++) {
                if (sim.grille[l][c] == OBSTACLE) nbObstacles++;
                if (sim.grille[l][c] == CENTRE) nbCentres++;
                if (sim.grille[l][c] == STATION) nbStations++;
            }
        if (nbCentres != 1 || nbStations != NB_STATIONS
            || nbObstacles > HAUTEUR * LARGEUR * (TAUX_OBSTACLES + 10) / 100) {
            VERIFIER(0, "reserve generee incorrecte");
            return;
        }
    }
    VERIFIER(1, "50 reserves generees correctes");
}

int main(void)
{
    srand(42);
    testInitialisation();
    testDeplacer();
    testDetection();
    testApparition();
    testRobot();
    testFin();
    testBatterie();
    testRetourAuto();
    testFil();
    testGeneration();

    printf("%d tests, %d echec(s)\n", nbTests, nbEchecs);
    return nbEchecs == 0 ? 0 : 1;
}

/*
 * simulation.c
 * Module simulation : regles et traitement des donnees de la simulation.
 * Aucun printf, aucune lecture clavier ici : l'IHM (affichage.c, main.c)
 * peut etre changee sans modifier ce fichier.
 */
#include <stdlib.h>
#include "simulation.h"

/* Carte fixe de la simulation de base.
 * Obstacles : '#' = foret, '~' = plan d'eau, '^' = rochers, '=' = barriere.
 * 'C' = centre de collecte, 'S' = station de recharge, '.' = case libre.
 * Chaque ligne contient exactement LARGEUR caracteres. */
static const char CARTE_FIXE[HAUTEUR][LARGEUR + 1] = {
    "........................................",
    "..####..............~~~~........^^^.....",
    ".#####.##.........~~~~~~~.......^^^^....",
    "..######.........~~~~~~~~~.......^^.....",
    "...###............~~~~~~~...............",
    "........S..........~~~~.................",
    "...............................####.....",
    "....^^...........=========...#######....",
    "...^^^^......................######.....",
    "...^^^..........C.............####......",
    "....^...................................",
    "........=.......................~~~.....",
    "........=.....###...............~~~~S...",
    "........=...######...............~~.....",
    "........=...#######.............##......",
    "..~~~...=....####..............####.....",
    ".~~~~~..........................#####...",
    "..~~~...........=========.......###.....",
    "........................................",
    "........................................"
};

/* ------------------------------------------------------------------ */
/* Initialisation                                                       */
/* ------------------------------------------------------------------ */

/* Remplit la grille a partir d'une carte texte et memorise le centre. */
void chargerCarte(Simulation *sim, const char carte[HAUTEUR][LARGEUR + 1])
{
    int l, c;
    for (l = 0; l < HAUTEUR; l++) {
        for (c = 0; c < LARGEUR; c++) {
            sim->connu[l][c] = 0;
            sim->decor[l][c] = DECOR_AUCUN;
            switch (carte[l][c]) {
                case '#':
                    sim->grille[l][c] = OBSTACLE;
                    sim->decor[l][c] = DECOR_FORET;
                    break;
                case '~':
                    sim->grille[l][c] = OBSTACLE;
                    sim->decor[l][c] = DECOR_EAU;
                    break;
                case '^':
                    sim->grille[l][c] = OBSTACLE;
                    sim->decor[l][c] = DECOR_ROCHER;
                    break;
                case '=':
                    sim->grille[l][c] = OBSTACLE;
                    sim->decor[l][c] = DECOR_BARRIERE;
                    break;
                case 'C':
                    sim->grille[l][c] = CENTRE;
                    sim->centre.ligne = l;
                    sim->centre.colonne = c;
                    break;
                case 'S':
                    sim->grille[l][c] = STATION;
                    break;
                default:
                    sim->grille[l][c] = LIBRE;
                    break;
            }
        }
    }
}

/* Charge la carte (fixe ou aleatoire), place drone et robot sur le centre
 * et remet tous les compteurs a 0. */
void initialiserSimulation(Simulation *sim, int carteAleatoire)
{
    if (carteAleatoire) {
        genererReserve(sim);
    } else {
        chargerCarte(sim, CARTE_FIXE);
    }

    sim->drone.pos = sim->centre;
    sim->drone.nbDeplacements = 0;
    sim->drone.batterie = BATTERIE_MAX;
    sim->drone.retourAuto = 0;

    sim->robot.pos = sim->centre;
    sim->robot.charge = 0;
    sim->robot.nbDeplacements = 0;
    sim->robot.batterie = BATTERIE_MAX;
    sim->robot.retourAuto = 0;
    sim->robot.attenteDeplacement = 0;
    sim->robot.attenteFil = 0;
    sim->robot.animFil = 0;
    sim->robot.cibleFil = sim->centre;

    sim->nbPresents = 0;
    sim->nbDetectes = 0;
    sim->nbCollectes = 0;
    sim->nbTours = 0;
    sim->enCours = 1;
    sim->raisonFin = FIN_AUCUNE;
    sim->evenement = EVT_AUCUN;
}

/* ------------------------------------------------------------------ */
/* Extension 1 : generation "aleatoire" de la reserve                   */
/* ------------------------------------------------------------------ */

/* Tire une case libre au hasard. Retourne 1 si trouvee, 0 sinon. */
static int tirerCaseLibre(const Simulation *sim, Position *p)
{
    int essai;
    for (essai = 0; essai < HAUTEUR * LARGEUR; essai++) {
        int l = rand() % HAUTEUR;
        int c = rand() % LARGEUR;
        if (sim->grille[l][c] == LIBRE) {
            p->ligne = l;
            p->colonne = c;
            return 1;
        }
    }
    return 0;
}

/* Marque dans atteint[][] toutes les cases non-obstacles accessibles
 * depuis depart (parcours de proche en proche avec une file).
 * Retourne le nombre de cases atteintes. */
static int propagerDepuis(const Simulation *sim, Position depart,
                          int atteint[HAUTEUR][LARGEUR])
{
    static Position file[HAUTEUR * LARGEUR];
    int debut = 0, fin = 0, nb = 0;
    int l, c, k;
    int dl[4] = { -1, 1, 0, 0 };
    int dc[4] = { 0, 0, -1, 1 };

    for (l = 0; l < HAUTEUR; l++)
        for (c = 0; c < LARGEUR; c++)
            atteint[l][c] = 0;

    atteint[depart.ligne][depart.colonne] = 1;
    file[fin++] = depart;
    nb = 1;

    while (debut < fin) {
        Position p = file[debut++];
        for (k = 0; k < 4; k++) {
            int nl = p.ligne + dl[k];
            int nc = p.colonne + dc[k];
            if (estDansGrille(nl, nc) && !atteint[nl][nc]
                && sim->grille[nl][nc] != OBSTACLE) {
                atteint[nl][nc] = 1;
                file[fin].ligne = nl;
                file[fin].colonne = nc;
                fin++;
                nb++;
            }
        }
    }
    return nb;
}

/* Cree une nouvelle reserve : zones d'obstacles, centre, stations.
 * Recommence tant que trop de cases libres sont inaccessibles. */
void genererReserve(Simulation *sim)
{
    int atteint[HAUTEUR][LARGEUR];
    int l, c, g, s;
    int nbObstaclesMax = HAUTEUR * LARGEUR * TAUX_OBSTACLES / 100;
    int tailleZone = nbObstaclesMax / NB_GRAINES;
    int valide = 0;

    while (!valide) {
        int nbObstacles = 0;
        int nbLibres, nbAtteintes;

        /* 1. toutes les cases a LIBRE */
        for (l = 0; l < HAUTEUR; l++)
            for (c = 0; c < LARGEUR; c++) {
                sim->grille[l][c] = LIBRE;
                sim->connu[l][c] = 0;
                sim->decor[l][c] = DECOR_AUCUN;
            }

        /* 2. graines + agrandissement par marche aleatoire */
        for (g = 0; g < NB_GRAINES && nbObstacles < nbObstaclesMax; g++) {
            int pl = rand() % HAUTEUR;
            int pc = rand() % LARGEUR;
            int pas;
            /* chaque zone a son type : foret, plan d'eau ou rochers */
            TypeDecor typeZone = (TypeDecor)(DECOR_FORET + rand() % 3);
            for (pas = 0; pas < tailleZone * 2
                          && nbObstacles < nbObstaclesMax; pas++) {
                if (sim->grille[pl][pc] == LIBRE) {
                    sim->grille[pl][pc] = OBSTACLE;
                    sim->decor[pl][pc] = typeZone;
                    nbObstacles++;
                }
                /* case voisine tiree au hasard, en restant dans la grille */
                {
                    int nl = pl + rand() % 3 - 1;
                    int nc = pc + rand() % 3 - 1;
                    if (estDansGrille(nl, nc)) {
                        pl = nl;
                        pc = nc;
                    }
                }
            }
        }

        /* 3. quelques barrieres (segments droits) */
        for (g = 0; g < NB_BARRIERES; g++) {
            int pl = rand() % HAUTEUR;
            int pc = rand() % LARGEUR;
            int horizontal = rand() % 2;
            int longueur = 4 + rand() % 6;
            int k;
            for (k = 0; k < longueur; k++) {
                int bl = horizontal ? pl : pl + k;
                int bc = horizontal ? pc + k : pc;
                if (estDansGrille(bl, bc) && sim->grille[bl][bc] == LIBRE) {
                    sim->grille[bl][bc] = OBSTACLE;
                    sim->decor[bl][bc] = DECOR_BARRIERE;
                    nbObstacles++;
                }
            }
        }

        /* 4. centre de collecte sur une case libre */
        if (!tirerCaseLibre(sim, &sim->centre))
            continue;
        sim->grille[sim->centre.ligne][sim->centre.colonne] = CENTRE;

        /* 5. verification : le centre n'est pas enferme */
        nbLibres = HAUTEUR * LARGEUR - nbObstacles;
        nbAtteintes = propagerDepuis(sim, sim->centre, atteint);
        if (nbAtteintes * 100 < nbLibres * TAUX_ACCESSIBLE)
            continue;            /* trop de cases inaccessibles : on refait */

        /* les petites enclaves restantes deviennent des obstacles */
        for (l = 0; l < HAUTEUR; l++)
            for (c = 0; c < LARGEUR; c++)
                if (!atteint[l][c] && sim->grille[l][c] != OBSTACLE) {
                    sim->grille[l][c] = OBSTACLE;
                    sim->decor[l][c] = DECOR_FORET;
                }

        /* stations de recharge (extension 2) */
        for (s = 0; s < NB_STATIONS; s++) {
            Position p;
            if (tirerCaseLibre(sim, &p))
                sim->grille[p.ligne][p.colonne] = STATION;
        }
        valide = 1;
    }
}

/* ------------------------------------------------------------------ */
/* Deplacements                                                         */
/* ------------------------------------------------------------------ */

/* Retourne 1 si (l, c) est une case de la grille. */
int estDansGrille(int l, int c)
{
    return l >= 0 && l < HAUTEUR && c >= 0 && c < LARGEUR;
}

/* Deplace pos d'une case (dl, dc valent -1, 0 ou 1) si c'est possible.
 * Retourne 1 si le deplacement a eu lieu, 0 s'il est refuse
 * (sortie de grille ou obstacle). */
int deplacer(const Simulation *sim, Position *pos, int dl, int dc)
{
    int nl = pos->ligne + dl;
    int nc = pos->colonne + dc;

    if (!estDansGrille(nl, nc))
        return 0;
    if (sim->grille[nl][nc] == OBSTACLE)
        return 0;

    pos->ligne = nl;
    pos->colonne = nc;
    return 1;
}

/* Deplace le drone d'une case. Le retour automatique (gratuit) ne
 * consomme pas de batterie. */
static void avancerDrone(Simulation *sim, int dl, int dc, int gratuit)
{
    if (!gratuit && sim->drone.batterie < COUT_DRONE) {
        sim->evenement = EVT_BATTERIE_VIDE;
        return;
    }
    if (deplacer(sim, &sim->drone.pos, dl, dc)) {
        sim->drone.nbDeplacements++;
        if (!gratuit) {
            consommerBatterie(&sim->drone.batterie, COUT_DRONE);
            sim->evenement = EVT_AUCUN;
        }
    } else if (!gratuit) {
        sim->evenement = EVT_BLOQUE;
    }
}

/* Deplace le robot d'une case, puis ramasse ou depose. */
static void avancerRobot(Simulation *sim, int dl, int dc, int gratuit)
{
    int cout = coutDeplacementRobot(&sim->robot);

    if (!gratuit && sim->robot.batterie < cout) {
        sim->evenement = EVT_BATTERIE_VIDE;
        return;
    }
    if (deplacer(sim, &sim->robot.pos, dl, dc)) {
        sim->robot.nbDeplacements++;
        if (!gratuit) {
            consommerBatterie(&sim->robot.batterie, cout);
            /* plus le robot est charge, plus il est lent */
            sim->robot.attenteDeplacement = sim->robot.charge * LENTEUR_PAR_DECHET;
            sim->evenement = EVT_AUCUN;
        }
        gererRobot(sim);
    } else if (!gratuit) {
        sim->evenement = EVT_BLOQUE;
    }
}

/* Deplacement du drone demande par le joueur (refuse pendant le retour
 * automatique a la station). */
void deplacerDrone(Simulation *sim, int dl, int dc)
{
    if (sim->drone.retourAuto) {
        sim->evenement = EVT_RETOUR_AUTO;
        return;
    }
    avancerDrone(sim, dl, dc, 0);
}

/* Deplacement du robot demande par le joueur. */
void deplacerRobot(Simulation *sim, int dl, int dc)
{
    if (sim->robot.retourAuto) {
        sim->evenement = EVT_RETOUR_AUTO;
        return;
    }
    if (sim->robot.attenteDeplacement > 0)
        return;            /* robot charge : il n'a pas fini son pas */
    avancerRobot(sim, dl, dc, 0);
}

/* ------------------------------------------------------------------ */
/* Regles de la simulation                                              */
/* ------------------------------------------------------------------ */

/* Marque comme connus les dechets sur la case du drone et ses 8 voisines. */
void detecterDechets(Simulation *sim)
{
    int i, j;
    for (i = -1; i <= 1; i++) {
        for (j = -1; j <= 1; j++) {
            int l = sim->drone.pos.ligne + i;
            int c = sim->drone.pos.colonne + j;
            if (estDansGrille(l, c)
                && sim->grille[l][c] == DECHET && sim->connu[l][c] == 0) {
                sim->connu[l][c] = 1;
                sim->nbDetectes++;
            }
        }
    }
}

/* Pose un dechet (non detecte) en (l, c) si la case est libre et sans robot.
 * Retourne 1 si le dechet a ete pose. */
int placerDechet(Simulation *sim, int l, int c)
{
    if (!estDansGrille(l, c) || sim->grille[l][c] != LIBRE)
        return 0;
    if (l == sim->robot.pos.ligne && c == sim->robot.pos.colonne)
        return 0;

    sim->grille[l][c] = DECHET;
    sim->connu[l][c] = 0;
    sim->nbPresents++;
    return 1;
}

/* Avec une probabilite de PROBA_APPARITION %, fait apparaitre un dechet
 * sur une case libre tiree au hasard (NB_ESSAIS_MAX essais au plus). */
void faireApparaitreDechet(Simulation *sim)
{
    int essai;

    if (rand() % 100 >= PROBA_APPARITION)
        return;

    for (essai = 0; essai < NB_ESSAIS_MAX; essai++) {
        if (placerDechet(sim, rand() % HAUTEUR, rand() % LARGEUR))
            return;
    }
}

/* Appele apres chaque deplacement du robot :
 * ramassage d'un dechet detecte, ou depot du chargement au centre. */
void gererRobot(Simulation *sim)
{
    int l = sim->robot.pos.ligne;
    int c = sim->robot.pos.colonne;

    if (sim->grille[l][c] == DECHET && sim->connu[l][c] == 1) {
        if (sim->robot.charge < CAPACITE_ROBOT) {
            sim->grille[l][c] = LIBRE;
            sim->connu[l][c] = 0;
            sim->robot.charge++;
            sim->nbPresents--;
            sim->evenement = EVT_RAMASSAGE;
        } else {
            sim->evenement = EVT_ROBOT_PLEIN;
        }
    } else if (sim->grille[l][c] == CENTRE && sim->robot.charge > 0) {
        sim->nbCollectes += sim->robot.charge;
        sim->robot.charge = 0;
        sim->evenement = EVT_DEPOT;
    }
}

/* Arrete la simulation si l'objectif, TOURS_MAX ou une panne est atteint. */
void verifierFin(Simulation *sim)
{
    if (!sim->enCours)
        return;

    if (sim->nbCollectes >= OBJECTIF_COLLECTE) {
        sim->enCours = 0;
        sim->raisonFin = FIN_OBJECTIF;
    } else if (sim->nbTours >= TOURS_MAX) {
        sim->enCours = 0;
        sim->raisonFin = FIN_TOURS;
    } else if (sim->robot.batterie < coutDeplacementRobot(&sim->robot) && !sim->robot.retourAuto
               && !estStation(sim, sim->robot.pos)) {
        sim->enCours = 0;
        sim->raisonFin = FIN_PANNE;
    }
}

/* Arret demande par l'utilisateur. */
void arreterSimulation(Simulation *sim)
{
    sim->enCours = 0;
    sim->raisonFin = FIN_UTILISATEUR;
}

/* Nombre de dechets detectes mais pas encore ramasses. */
int compterDechetsARamasser(const Simulation *sim)
{
    int l, c, nb = 0;
    for (l = 0; l < HAUTEUR; l++)
        for (c = 0; c < LARGEUR; c++)
            if (sim->grille[l][c] == DECHET && sim->connu[l][c])
                nb++;
    return nb;
}

/* ------------------------------------------------------------------ */
/* Extension 2 : batterie et stations de recharge                       */
/* ------------------------------------------------------------------ */

/* Retire cout points a la batterie. Retourne 0 si la batterie est
 * insuffisante (rien n'est retire), 1 sinon. */
int consommerBatterie(int *batterie, int cout)
{
    if (*batterie < cout)
        return 0;
    *batterie -= cout;
    return 1;
}

/* Retourne 1 si pos est une station de recharge (le centre en est une). */
int estStation(const Simulation *sim, Position pos)
{
    TypeCase t = sim->grille[pos.ligne][pos.colonne];
    return t == STATION || t == CENTRE;
}

/* Recharge de RECHARGE points chaque engin pose sur une station. */
void rechargerEngins(Simulation *sim)
{
    if (estStation(sim, sim->drone.pos)) {
        sim->drone.batterie += RECHARGE;
        if (sim->drone.batterie > BATTERIE_MAX)
            sim->drone.batterie = BATTERIE_MAX;
    }
    if (estStation(sim, sim->robot.pos)) {
        sim->robot.batterie += RECHARGE;
        if (sim->robot.batterie > BATTERIE_MAX)
            sim->robot.batterie = BATTERIE_MAX;
    }
}

/* Cout d'un deplacement du robot : il augmente avec sa charge. */
int coutDeplacementRobot(const Robot *robot)
{
    return COUT_ROBOT_VIDE + robot->charge * COUT_PAR_DECHET;
}

/* Niveau de batterie en pourcentage (0 a 100). */
int pourcentageBatterie(int batterie)
{
    return batterie * 100 / BATTERIE_MAX;
}

/* ------------------------------------------------------------------ */
/* Extension 3 : retour automatique a la station la plus proche         */
/* ------------------------------------------------------------------ */

/* Cherche le plus court chemin de depart vers la station (ou le centre)
 * la plus proche, par un parcours en largeur. Range dans dl, dc le
 * premier pas a faire. Retourne 0 si aucune station n'est accessible
 * (ou si depart est deja une station). */
int directionVersStation(const Simulation *sim, Position depart, int *dl, int *dc)
{
    static Position file[HAUTEUR * LARGEUR];
    static Position parent[HAUTEUR][LARGEUR];
    int vu[HAUTEUR][LARGEUR];
    int ddl[4] = { -1, 1, 0, 0 };
    int ddc[4] = { 0, 0, -1, 1 };
    int debut = 0, fin = 0, l, c, k;

    if (estStation(sim, depart))
        return 0;

    for (l = 0; l < HAUTEUR; l++)
        for (c = 0; c < LARGEUR; c++)
            vu[l][c] = 0;
    vu[depart.ligne][depart.colonne] = 1;
    file[fin++] = depart;

    while (debut < fin) {
        Position p = file[debut++];
        if (estStation(sim, p)) {
            /* on remonte le chemin jusqu'a la case voisine du depart */
            while (parent[p.ligne][p.colonne].ligne != depart.ligne
                   || parent[p.ligne][p.colonne].colonne != depart.colonne)
                p = parent[p.ligne][p.colonne];
            *dl = p.ligne - depart.ligne;
            *dc = p.colonne - depart.colonne;
            return 1;
        }
        for (k = 0; k < 4; k++) {
            int nl = p.ligne + ddl[k];
            int nc = p.colonne + ddc[k];
            if (estDansGrille(nl, nc) && !vu[nl][nc]
                && sim->grille[nl][nc] != OBSTACLE) {
                vu[nl][nc] = 1;
                parent[nl][nc] = p;
                file[fin].ligne = nl;
                file[fin].colonne = nc;
                fin++;
            }
        }
    }
    return 0;
}

/* A appeler a chaque tour. Sous SEUIL_AUTO %, un engin passe en retour
 * automatique : il avance seul d'une case par tour vers la station la
 * plus proche (sans consommer de batterie), se recharge, puis le joueur
 * reprend la main quand la batterie est pleine. */
void gererRetourAuto(Simulation *sim)
{
    int dl, dc;

    /* drone */
    if (!sim->drone.retourAuto
        && pourcentageBatterie(sim->drone.batterie) < SEUIL_AUTO
        && !estStation(sim, sim->drone.pos)) {
        sim->drone.retourAuto = 1;
        sim->evenement = EVT_RETOUR_AUTO;
    }
    if (sim->drone.retourAuto) {
        if (estStation(sim, sim->drone.pos)) {
            if (sim->drone.batterie >= BATTERIE_MAX)
                sim->drone.retourAuto = 0;      /* le joueur reprend la main */
        } else if (directionVersStation(sim, sim->drone.pos, &dl, &dc)) {
            avancerDrone(sim, dl, dc, 1);
        } else {
            sim->drone.retourAuto = 0;          /* aucune station accessible */
        }
    }

    /* robot */
    if (!sim->robot.retourAuto
        && pourcentageBatterie(sim->robot.batterie) < SEUIL_AUTO
        && !estStation(sim, sim->robot.pos)) {
        sim->robot.retourAuto = 1;
        sim->evenement = EVT_RETOUR_AUTO;
    }
    if (sim->robot.retourAuto) {
        if (estStation(sim, sim->robot.pos)) {
            if (sim->robot.batterie >= BATTERIE_MAX)
                sim->robot.retourAuto = 0;
        } else if (directionVersStation(sim, sim->robot.pos, &dl, &dc)) {
            avancerRobot(sim, dl, dc, 1);
        } else {
            sim->robot.retourAuto = 0;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Extension 4 : fil de recuperation du robot                           */
/* ------------------------------------------------------------------ */

/* Le fil est disponible a partir de SEUIL_FIL dechets collectes. */
int filDebloque(const Simulation *sim)
{
    return sim->nbCollectes >= SEUIL_FIL;
}

/* Le robot lance son fil sur le dechet detecte le plus proche, ou qu'il
 * soit dans la reserve, et le recupere sans se deplacer.
 * Retourne 1 si un dechet a ete attrape. */
int lancerFil(Simulation *sim)
{
    int l, c, meilleur = -1;
    Position cible = sim->robot.pos;

    if (!filDebloque(sim)) {
        sim->evenement = EVT_FIL_BLOQUE;
        return 0;
    }
    if (sim->robot.retourAuto) {
        sim->evenement = EVT_RETOUR_AUTO;
        return 0;
    }
    if (sim->robot.attenteFil > 0) {
        sim->evenement = EVT_FIL_ATTENTE;
        return 0;
    }
    if (sim->robot.charge >= CAPACITE_ROBOT) {
        sim->evenement = EVT_ROBOT_PLEIN;
        return 0;
    }
    if (sim->robot.batterie < COUT_FIL) {
        sim->evenement = EVT_BATTERIE_VIDE;
        return 0;
    }

    /* dechet detecte le plus proche (distance au carre) */
    for (l = 0; l < HAUTEUR; l++) {
        for (c = 0; c < LARGEUR; c++) {
            if (sim->grille[l][c] == DECHET && sim->connu[l][c]) {
                int d = (l - sim->robot.pos.ligne) * (l - sim->robot.pos.ligne)
                      + (c - sim->robot.pos.colonne) * (c - sim->robot.pos.colonne);
                if (meilleur < 0 || d < meilleur) {
                    meilleur = d;
                    cible.ligne = l;
                    cible.colonne = c;
                }
            }
        }
    }
    if (meilleur < 0) {
        sim->evenement = EVT_FIL_SANS_CIBLE;
        return 0;
    }

    sim->grille[cible.ligne][cible.colonne] = LIBRE;
    sim->connu[cible.ligne][cible.colonne] = 0;
    sim->nbPresents--;
    sim->robot.charge++;
    consommerBatterie(&sim->robot.batterie, COUT_FIL);
    sim->robot.attenteFil = ATTENTE_FIL;
    sim->robot.animFil = DUREE_ANIM_FIL;
    sim->robot.cibleFil = cible;
    sim->evenement = EVT_FIL;
    return 1;
}

/* A appeler a chaque tour : fait avancer les compteurs du fil. */
void mettreAJourFil(Simulation *sim)
{
    if (sim->robot.attenteDeplacement > 0)
        sim->robot.attenteDeplacement--;
    if (sim->robot.attenteFil > 0)
        sim->robot.attenteFil--;
    if (sim->robot.animFil > 0)
        sim->robot.animFil--;
}

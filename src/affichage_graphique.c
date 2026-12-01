/*
 * affichage_graphique.c
 * Affichage graphique d'EcoBots avec la bibliotheque raylib.
 *
 * Principe de raylib : a chaque image (60 par seconde), on efface l'ecran
 * puis on redessine tout entre BeginDrawing() et EndDrawing().
 * Ici, tout est dessine avec des formes simples (rectangles, cercles,
 * triangles, lignes) : aucune image externe n'est necessaire.
 *
 * On dessine d'abord sur un ecran "virtuel" de ECRAN_LARGEUR x
 * ECRAN_HAUTEUR pixels (une RenderTexture2D), puis cet ecran est agrandi
 * pour remplir la fenetre, quelle que soit sa taille.
 *
 * Ce module ne modifie jamais la simulation (const Simulation *).
 */
#include <math.h>
#include <stdio.h>
#include "raylib.h"
#include "affichage_graphique.h"

/* Position de la grille et du panneau sur l'ecran virtuel */
#define GRILLE_X     24
#define GRILLE_Y     84
#define PANNEAU_X   (GRILLE_X + LARGEUR * TAILLE_CASE + 24)
#define PANNEAU_Y    GRILLE_Y
#define PANNEAU_L   (ECRAN_LARGEUR - PANNEAU_X - 24)
#define PANNEAU_H   (HAUTEUR * TAILLE_CASE)

/* Couleurs du jeu */
#define C_FOND        (Color){ 18, 28, 24, 255 }
#define C_HERBE       (Color){ 92, 164, 72, 255 }
#define C_SOUS_BOIS   (Color){ 52, 112, 50, 255 }
#define C_EAU         (Color){ 46, 116, 196, 255 }
#define C_EAU_CLAIRE  (Color){ 120, 180, 235, 255 }
#define C_SABLE       (Color){ 222, 204, 150, 255 }
#define C_BOIS        (Color){ 125, 82, 45, 255 }
#define C_BOIS_CLAIR  (Color){ 170, 120, 70, 255 }
#define C_ROCHE       (Color){ 128, 128, 134, 255 }
#define C_PANNEAU     (Color){ 24, 34, 44, 235 }
#define C_TEXTE       (Color){ 230, 236, 240, 255 }
#define C_TEXTE_DOUX  (Color){ 150, 165, 175, 255 }
#define C_ACCENT      (Color){ 96, 200, 120, 255 }

/* Ecran virtuel et position lissee des engins (pour des deplacements
 * fluides a l'ecran : uniquement de l'affichage). */
static RenderTexture2D ecran;
static Vector2 droneAffiche, robotAffiche;
static int positionsInitialisees = 0;

/* ------------------------------------------------------------------ */
/* Outils                                                               */
/* ------------------------------------------------------------------ */

/* Nombre pseudo-aleatoire fixe pour une case : donne un peu de variete
 * (teinte de l'herbe, forme des arbres) sans changer d'une image a
 * l'autre. */
static int hachage(int l, int c)
{
    unsigned int h = (unsigned int)(l * 73856093) ^ (unsigned int)(c * 19349663);
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return (int)(h & 0x7fffffff);
}

/* Coin superieur gauche d'une case a l'ecran */
static float caseX(int c) { return (float)(GRILLE_X + c * TAILLE_CASE); }
static float caseY(int l) { return (float)(GRILLE_Y + l * TAILLE_CASE); }

/* Centre d'une case a l'ecran */
static Vector2 centreCase(Position p)
{
    Vector2 v;
    v.x = caseX(p.colonne) + TAILLE_CASE / 2.0f;
    v.y = caseY(p.ligne) + TAILLE_CASE / 2.0f;
    return v;
}

/* Teinte legerement modifiee d'une couleur */
static Color varier(Color base, int variation)
{
    Color r = base;
    int d = variation % 17 - 8;
    r.r = (unsigned char)(base.r + d < 0 ? 0 : (base.r + d > 255 ? 255 : base.r + d));
    r.g = (unsigned char)(base.g + d < 0 ? 0 : (base.g + d > 255 ? 255 : base.g + d));
    r.b = (unsigned char)(base.b + d < 0 ? 0 : (base.b + d > 255 ? 255 : base.b + d));
    return r;
}

/* Texte centre horizontalement autour de x */
static void texteCentre(const char *texte, int x, int y, int taille, Color couleur)
{
    DrawText(texte, x - MeasureText(texte, taille) / 2, y, taille, couleur);
}

/* Echelle et decalage pour afficher l'ecran virtuel dans la fenetre */
static float echelleFenetre(float *decalX, float *decalY)
{
    float ex = (float)GetScreenWidth() / ECRAN_LARGEUR;
    float ey = (float)GetScreenHeight() / ECRAN_HAUTEUR;
    float e = ex < ey ? ex : ey;
    *decalX = (GetScreenWidth() - ECRAN_LARGEUR * e) / 2.0f;
    *decalY = (GetScreenHeight() - ECRAN_HAUTEUR * e) / 2.0f;
    return e;
}

/* Position de la souris sur l'ecran virtuel */
static Vector2 sourisVirtuelle(void)
{
    float dx, dy;
    float e = echelleFenetre(&dx, &dy);
    Vector2 s = GetMousePosition();
    s.x = (s.x - dx) / e;
    s.y = (s.y - dy) / e;
    return s;
}

/* Copie l'ecran virtuel dans la fenetre (agrandi, sans deformation) */
static void afficherEcranVirtuel(void)
{
    float dx, dy;
    float e = echelleFenetre(&dx, &dy);
    Rectangle source = { 0, 0, (float)ECRAN_LARGEUR, -(float)ECRAN_HAUTEUR };
    Rectangle dest = { dx, dy, ECRAN_LARGEUR * e, ECRAN_HAUTEUR * e };
    Vector2 origine = { 0, 0 };

    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(ecran.texture, source, dest, origine, 0.0f, WHITE);
    EndDrawing();
}

/* ------------------------------------------------------------------ */
/* Fenetre                                                              */
/* ------------------------------------------------------------------ */

void ouvrirFenetre(void)
{
    int largeur, hauteur, moniteur;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(ECRAN_LARGEUR, ECRAN_HAUTEUR, "EcoBots - protection d'une reserve naturelle");
    SetExitKey(KEY_NULL);          /* Echap est gere par le programme */
    SetTargetFPS(60);

    /* fenetre a 90 % de l'ecran si l'ecran est plus petit */
    moniteur = GetCurrentMonitor();
    largeur = GetMonitorWidth(moniteur);
    hauteur = GetMonitorHeight(moniteur);
    if (largeur > 0 && hauteur > 0
        && (largeur < ECRAN_LARGEUR || hauteur < ECRAN_HAUTEUR + 60)) {
        float e = 0.9f * largeur / ECRAN_LARGEUR;
        if (0.85f * hauteur / ECRAN_HAUTEUR < e)
            e = 0.85f * hauteur / ECRAN_HAUTEUR;
        SetWindowSize((int)(ECRAN_LARGEUR * e), (int)(ECRAN_HAUTEUR * e));
        SetWindowPosition((largeur - (int)(ECRAN_LARGEUR * e)) / 2,
                          (hauteur - (int)(ECRAN_HAUTEUR * e)) / 2);
    }

    ecran = LoadRenderTexture(ECRAN_LARGEUR, ECRAN_HAUTEUR);
    SetTextureFilter(ecran.texture, TEXTURE_FILTER_BILINEAR);
}

void fermerFenetre(void)
{
    UnloadRenderTexture(ecran);
    CloseWindow();
}

int fenetreFermee(void)
{
    return WindowShouldClose();
}

/* ------------------------------------------------------------------ */
/* Dessin des cases                                                     */
/* ------------------------------------------------------------------ */

/* Herbe avec quelques brins */
static void dessinerHerbe(int l, int c)
{
    int h = hachage(l, c);
    float x = caseX(c), y = caseY(l);
    Color fonce = varier(C_HERBE, h);
    int i;

    DrawRectangle((int)x, (int)y, TAILLE_CASE, TAILLE_CASE, fonce);
    fonce.r -= 22; fonce.g -= 30; fonce.b -= 18;
    for (i = 0; i < 3; i++) {
        float bx = x + 4 + (h >> (i * 4)) % (TAILLE_CASE - 8);
        float by = y + 6 + (h >> (i * 5 + 2)) % (TAILLE_CASE - 10);
        DrawLineEx((Vector2){ bx, by + 5 }, (Vector2){ bx - 2, by }, 1.5f, fonce);
        DrawLineEx((Vector2){ bx, by + 5 }, (Vector2){ bx + 2, by + 1 }, 1.5f, fonce);
    }
    if (h % 23 == 0)   /* petite fleur de temps en temps */
        DrawCircle((int)x + 8 + h % 16, (int)y + 8 + (h >> 3) % 16, 2,
                   (h % 2) ? (Color){ 250, 230, 90, 255 } : RAYWHITE);
}

/* Arbre vu de dessus : ombre, feuillage, reflet */
static void dessinerArbre(int l, int c)
{
    int h = hachage(l, c);
    float cx = caseX(c) + TAILLE_CASE / 2.0f + (h % 7 - 3);
    float cy = caseY(l) + TAILLE_CASE / 2.0f + ((h >> 3) % 7 - 3);
    float r = 13.0f + (h >> 6) % 5;
    Color feuillage = varier((Color){ 38, 120, 52, 255 }, h >> 2);

    DrawRectangle((int)caseX(c), (int)caseY(l), TAILLE_CASE, TAILLE_CASE,
                  varier(C_SOUS_BOIS, h));
    DrawCircleV((Vector2){ cx + 4, cy + 5 }, r, Fade(BLACK, 0.30f));
    DrawCircleV((Vector2){ cx, cy }, r, ColorBrightness(feuillage, -0.25f));
    DrawCircleV((Vector2){ cx - 2, cy - 2 }, r - 3, feuillage);
    DrawCircleV((Vector2){ cx - 5, cy - 5 }, r / 2.5f, ColorBrightness(feuillage, 0.25f));
}

/* Retourne 1 si la case voisine (l, c) a le meme decor */
static int memeDecor(const Simulation *sim, int l, int c, TypeDecor d)
{
    return estDansGrille(l, c) && sim->grille[l][c] == OBSTACLE
           && sim->decor[l][c] == d;
}

/* Eau animee avec rives de sable */
static void dessinerEau(const Simulation *sim, int l, int c, float temps)
{
    int x = (int)caseX(c), y = (int)caseY(l);
    int i;

    DrawRectangle(x, y, TAILLE_CASE, TAILLE_CASE, C_EAU);
    /* vagues : petites lignes qui ondulent avec le temps */
    for (i = 0; i < 2; i++) {
        float phase = temps * 2.0f + c * 0.8f + l * 1.3f + i * 2.0f;
        float vx = x + 6 + 10 * i + 3 * sinf(phase);
        float vy = y + 9 + 12 * i;
        DrawLineEx((Vector2){ vx, vy }, (Vector2){ vx + 8, vy }, 2.0f,
                   Fade(C_EAU_CLAIRE, 0.45f + 0.25f * sinf(phase)));
    }
    /* rives : bande de sable du cote des cases qui ne sont pas de l'eau */
    if (!memeDecor(sim, l - 1, c, DECOR_EAU)) DrawRectangle(x, y, TAILLE_CASE, 4, C_SABLE);
    if (!memeDecor(sim, l + 1, c, DECOR_EAU)) DrawRectangle(x, y + TAILLE_CASE - 4, TAILLE_CASE, 4, C_SABLE);
    if (!memeDecor(sim, l, c - 1, DECOR_EAU)) DrawRectangle(x, y, 4, TAILLE_CASE, C_SABLE);
    if (!memeDecor(sim, l, c + 1, DECOR_EAU)) DrawRectangle(x + TAILLE_CASE - 4, y, 4, TAILLE_CASE, C_SABLE);
}

/* Rochers : deux ou trois blocs gris avec ombre et reflet */
static void dessinerRocher(int l, int c)
{
    int h = hachage(l, c);
    float x = caseX(c), y = caseY(l);
    int i, nb = 2 + h % 2;

    dessinerHerbe(l, c);
    for (i = 0; i < nb; i++) {
        float rx = x + 9 + (h >> (i * 3)) % 14;
        float ry = y + 10 + (h >> (i * 4 + 1)) % 12;
        float r = 6.0f + (h >> (i * 2 + 5)) % 5;
        Color roche = varier(C_ROCHE, h >> i);
        DrawCircleV((Vector2){ rx + 3, ry + 3 }, r, Fade(BLACK, 0.30f));
        DrawCircleV((Vector2){ rx, ry }, r, ColorBrightness(roche, -0.2f));
        DrawCircleV((Vector2){ rx - 1, ry - 1 }, r - 1.5f, roche);
        DrawCircleV((Vector2){ rx - r / 3, ry - r / 3 }, r / 3, ColorBrightness(roche, 0.35f));
    }
}

/* Barriere en bois : poteaux et deux traverses, orientee selon ses
 * voisines (horizontale ou verticale). */
static void dessinerBarriere(const Simulation *sim, int l, int c)
{
    float x = caseX(c), y = caseY(l);
    float m = TAILLE_CASE / 2.0f;
    int horizontal = memeDecor(sim, l, c - 1, DECOR_BARRIERE)
                     || memeDecor(sim, l, c + 1, DECOR_BARRIERE)
                     || !(memeDecor(sim, l - 1, c, DECOR_BARRIERE)
                          || memeDecor(sim, l + 1, c, DECOR_BARRIERE));

    dessinerHerbe(l, c);
    if (horizontal) {
        DrawRectangle((int)x, (int)(y + m - 5) + 3, TAILLE_CASE, 3, Fade(BLACK, 0.25f));
        DrawRectangle((int)x, (int)(y + m + 3) + 3, TAILLE_CASE, 3, Fade(BLACK, 0.25f));
        DrawRectangle((int)x, (int)(y + m - 6), TAILLE_CASE, 4, C_BOIS_CLAIR);
        DrawRectangle((int)x, (int)(y + m + 2), TAILLE_CASE, 4, C_BOIS_CLAIR);
        DrawRectangle((int)(x + 2), (int)(y + m - 9), 6, 18, C_BOIS);
        DrawRectangle((int)(x + TAILLE_CASE - 8), (int)(y + m - 9), 6, 18, C_BOIS);
    } else {
        DrawRectangle((int)(x + m - 5) + 3, (int)y, 3, TAILLE_CASE, Fade(BLACK, 0.25f));
        DrawRectangle((int)(x + m - 6), (int)y, 4, TAILLE_CASE, C_BOIS_CLAIR);
        DrawRectangle((int)(x + m + 2), (int)y, 4, TAILLE_CASE, C_BOIS_CLAIR);
        DrawRectangle((int)(x + m - 9), (int)(y + 2), 18, 6, C_BOIS);
        DrawRectangle((int)(x + m - 9), (int)(y + TAILLE_CASE - 8), 18, 6, C_BOIS);
    }
}

/* Centre de collecte : batiment avec toit et symbole de recyclage */
static void dessinerCentre(int l, int c, float temps)
{
    float x = caseX(c), y = caseY(l);
    Vector2 m = { x + TAILLE_CASE / 2.0f, y + TAILLE_CASE / 2.0f };

    DrawCircleV(m, 26 + 3 * sinf(temps * 3), Fade((Color){ 255, 90, 70, 255 }, 0.18f));
    DrawRectangle((int)x - 4, (int)y - 4, TAILLE_CASE + 8, TAILLE_CASE + 8, (Color){ 160, 160, 150, 255 });
    DrawRectangle((int)x + 1, (int)y + 1, TAILLE_CASE + 6, TAILLE_CASE + 6, Fade(BLACK, 0.3f));
    DrawRectangleRounded((Rectangle){ x - 1, y - 1, TAILLE_CASE + 2, TAILLE_CASE + 2 }, 0.2f, 6,
                         (Color){ 200, 70, 55, 255 });
    DrawRectangle((int)x + 3, (int)y + 3, TAILLE_CASE - 6, 6, (Color){ 230, 110, 90, 255 });
    /* trois fleches en triangle (symbole de recyclage simplifie) */
    DrawTriangle((Vector2){ m.x, m.y - 9 }, (Vector2){ m.x - 9, m.y + 7 },
                 (Vector2){ m.x + 9, m.y + 7 }, RAYWHITE);
    DrawTriangle((Vector2){ m.x, m.y - 3 }, (Vector2){ m.x - 4, m.y + 4 },
                 (Vector2){ m.x + 4, m.y + 4 }, (Color){ 200, 70, 55, 255 });
    texteCentre("CENTRE", (int)m.x, (int)y - 18, 10, RAYWHITE);
}

/* Station de recharge : socle sombre et eclair jaune qui pulse */
static void dessinerStation(int l, int c, float temps)
{
    float x = caseX(c), y = caseY(l);
    Vector2 m = { x + TAILLE_CASE / 2.0f, y + TAILLE_CASE / 2.0f };
    float pulse = 0.5f + 0.5f * sinf(temps * 4);

    dessinerHerbe(l, c);
    DrawCircleV(m, 18 + 2 * pulse, Fade((Color){ 255, 220, 60, 255 }, 0.15f + 0.15f * pulse));
    DrawRectangleRounded((Rectangle){ x + 3, y + 3, TAILLE_CASE - 6, TAILLE_CASE - 6 }, 0.3f, 6,
                         (Color){ 40, 48, 60, 255 });
    DrawRectangleRoundedLinesEx((Rectangle){ x + 3, y + 3, TAILLE_CASE - 6, TAILLE_CASE - 6 }, 0.3f, 6,
                                2.0f, (Color){ 255, 220, 60, 255 });
    /* eclair */
    DrawTriangle((Vector2){ m.x + 3, m.y - 10 }, (Vector2){ m.x - 6, m.y + 2 },
                 (Vector2){ m.x + 1, m.y + 2 }, (Color){ 255, 220, 60, 255 });
    DrawTriangle((Vector2){ m.x - 1, m.y - 2 }, (Vector2){ m.x - 3, m.y + 10 },
                 (Vector2){ m.x + 6, m.y - 2 }, (Color){ 255, 220, 60, 255 });
}

/* Dechet detecte : bouteille, canette ou sac, avec un cercle d'alerte */
static void dessinerDechet(int l, int c, float temps)
{
    int h = hachage(l, c);
    float x = caseX(c), y = caseY(l);
    Vector2 m = { x + TAILLE_CASE / 2.0f, y + TAILLE_CASE / 2.0f };
    float pulse = 0.5f + 0.5f * sinf(temps * 5 + h);

    dessinerHerbe(l, c);
    DrawRing(m, 11 + 2 * pulse, 13 + 2 * pulse, 0, 360, 24, Fade((Color){ 255, 70, 60, 255 }, 0.7f));
    DrawEllipse((int)m.x + 2, (int)m.y + 6, 8, 3, Fade(BLACK, 0.3f));
    switch (h % 3) {
        case 0:   /* bouteille en plastique */
            DrawRectangleRounded((Rectangle){ m.x - 3, m.y - 6, 7, 13 }, 0.5f, 4, (Color){ 90, 170, 230, 230 });
            DrawRectangle((int)m.x - 1, (int)m.y - 9, 3, 3, (Color){ 30, 90, 200, 255 });
            DrawRectangle((int)m.x - 2, (int)m.y - 3, 1, 7, Fade(WHITE, 0.6f));
            break;
        case 1:   /* canette */
            DrawRectangleRounded((Rectangle){ m.x - 4, m.y - 6, 8, 12 }, 0.3f, 4, (Color){ 210, 40, 40, 255 });
            DrawRectangle((int)m.x - 4, (int)m.y - 6, 8, 2, LIGHTGRAY);
            DrawRectangle((int)m.x - 4, (int)m.y - 1, 8, 2, RAYWHITE);
            break;
        default:  /* sac plastique */
            DrawCircleV((Vector2){ m.x, m.y + 1 }, 6, (Color){ 235, 235, 230, 255 });
            DrawCircleV((Vector2){ m.x - 2, m.y - 1 }, 3, WHITE);
            DrawTriangle((Vector2){ m.x, m.y - 9 }, (Vector2){ m.x - 3, m.y - 4 },
                         (Vector2){ m.x + 3, m.y - 4 }, (Color){ 215, 215, 210, 255 });
            break;
    }
}

/* ------------------------------------------------------------------ */
/* Dessin des engins                                                    */
/* ------------------------------------------------------------------ */

/* Robot de collecte vu de dessus : chenilles, carrosserie, benne */
static void dessinerRobot(Vector2 p, int charge, float temps)
{
    int i;
    float vibration = sinf(temps * 30) * 0.4f;

    DrawEllipse((int)p.x + 3, (int)p.y + 5, 15, 13, Fade(BLACK, 0.35f));
    /* chenilles */
    DrawRectangleRounded((Rectangle){ p.x - 14, p.y - 12, 6, 24 }, 0.4f, 4, (Color){ 40, 40, 44, 255 });
    DrawRectangleRounded((Rectangle){ p.x + 8, p.y - 12, 6, 24 }, 0.4f, 4, (Color){ 40, 40, 44, 255 });
    for (i = 0; i < 5; i++) {
        DrawLine((int)p.x - 14, (int)(p.y - 10 + i * 5 + vibration), (int)p.x - 8,
                 (int)(p.y - 10 + i * 5 + vibration), (Color){ 90, 90, 95, 255 });
        DrawLine((int)p.x + 8, (int)(p.y - 10 + i * 5 + vibration), (int)p.x + 14,
                 (int)(p.y - 10 + i * 5 + vibration), (Color){ 90, 90, 95, 255 });
    }
    /* carrosserie */
    DrawRectangleRounded((Rectangle){ p.x - 9, p.y - 11, 18, 22 }, 0.35f, 6, (Color){ 240, 180, 30, 255 });
    DrawRectangleRounded((Rectangle){ p.x - 6, p.y - 10, 12, 6 }, 0.4f, 4, (Color){ 60, 90, 120, 255 });
    DrawRectangle((int)p.x - 5, (int)p.y - 9, 4, 2, Fade(WHITE, 0.6f));
    /* benne : une case par dechet transporte */
    for (i = 0; i < CAPACITE_ROBOT; i++) {
        Color case_benne = (i < charge) ? (Color){ 70, 200, 90, 255 } : (Color){ 120, 90, 20, 255 };
        DrawRectangle((int)p.x - 7 + i * 5, (int)p.y + 1, 4, 7, case_benne);
    }
}

/* Drone vu de dessus : ombre au sol, 4 bras, helices qui tournent */
static void dessinerDrone(Vector2 p, float temps)
{
    int i;
    float flottement = 2.0f * sinf(temps * 3);
    Vector2 corps = { p.x, p.y - 6 + flottement };

    /* l'ombre reste au sol, le drone vole un peu au-dessus */
    DrawEllipse((int)p.x + 6, (int)p.y + 8, 13, 6, Fade(BLACK, 0.25f));
    for (i = 0; i < 4; i++) {
        float angle = PI / 4 + i * PI / 2;
        Vector2 bout = { corps.x + 12 * cosf(angle), corps.y + 12 * sinf(angle) };
        float a = temps * 25 + i;
        DrawLineEx(corps, bout, 3.0f, (Color){ 50, 55, 60, 255 });
        DrawCircleV(bout, 7, Fade((Color){ 200, 220, 230, 255 }, 0.35f));
        DrawLineEx((Vector2){ bout.x - 7 * cosf(a), bout.y - 7 * sinf(a) },
                   (Vector2){ bout.x + 7 * cosf(a), bout.y + 7 * sinf(a) }, 2.0f,
                   (Color){ 230, 240, 245, 220 });
        DrawCircleV(bout, 2, (Color){ 30, 30, 30, 255 });
    }
    DrawCircleV(corps, 7, (Color){ 40, 44, 52, 255 });
    DrawCircleV(corps, 5, (Color){ 60, 200, 230, 255 });
    DrawCircleV((Vector2){ corps.x - 1.5f, corps.y - 1.5f }, 2, Fade(WHITE, 0.8f));
}

/* ------------------------------------------------------------------ */
/* Panneau d'informations                                               */
/* ------------------------------------------------------------------ */

/* Barre de progression avec titre et valeur */
static void barre(int x, int y, int l, float ratio, Color couleur)
{
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;
    DrawRectangleRounded((Rectangle){ (float)x, (float)y, (float)l, 14 }, 0.5f, 6, (Color){ 50, 62, 74, 255 });
    if (ratio > 0)
        DrawRectangleRounded((Rectangle){ (float)x, (float)y, l * ratio, 14 }, 0.5f, 6, couleur);
}

/* Jauge de batterie : verte, orange, puis rouge clignotante sous l'alerte */
static void jaugeBatterie(int x, int y, int l, const char *nom, int niveau, int retourAuto, float temps)
{
    int batterie = pourcentageBatterie(niveau);
    Color c = (batterie >= 50) ? C_ACCENT
            : (batterie >= SEUIL_ALERTE) ? (Color){ 240, 170, 50, 255 }
            : (Color){ 235, 70, 60, 255 };
    char texte[32];

    DrawText(nom, x, y, 18, C_TEXTE);
    if (retourAuto) {
        int lt = MeasureText("RETOUR AUTO", 14);
        DrawRectangleRounded((Rectangle){ (float)x + 66, (float)y - 1, (float)lt + 14, 20 }, 0.5f, 6,
                             (Color){ 60, 200, 230, 255 });
        DrawText("RETOUR AUTO", x + 73, y + 3, 14, (Color){ 20, 30, 40, 255 });
    }
    sprintf(texte, "%d %%", batterie);
    DrawText(texte, x + l - MeasureText(texte, 18), y, 18, c);
    if (batterie < SEUIL_ALERTE && fmodf(temps, 0.8f) < 0.4f)
        c = Fade(c, 0.4f);
    barre(x, y + 24, l, batterie / 100.0f, c);
}

/* Message du dernier evenement */
static const char *texteEvenement(int evenement, Color *couleur)
{
    *couleur = C_TEXTE_DOUX;
    switch (evenement) {
        case EVT_RAMASSAGE:     *couleur = C_ACCENT; return "Dechet ramasse !";
        case EVT_ROBOT_PLEIN:   *couleur = (Color){ 240, 170, 50, 255 }; return "Robot plein : au centre !";
        case EVT_DEPOT:         *couleur = C_ACCENT; return "Depot au centre reussi";
        case EVT_BLOQUE:        *couleur = (Color){ 240, 170, 50, 255 }; return "Passage bloque";
        case EVT_BATTERIE_VIDE: *couleur = (Color){ 235, 70, 60, 255 }; return "Batterie vide : rechargez";
        case EVT_RETOUR_AUTO:   *couleur = (Color){ 60, 200, 230, 255 }; return "Retour auto a la recharge";
        case EVT_FIL:           *couleur = (Color){ 60, 200, 230, 255 }; return "Attrape avec le fil !";
        case EVT_FIL_BLOQUE:    *couleur = C_TEXTE_DOUX; return "Fil : 10 dechets requis";
        case EVT_FIL_ATTENTE:   *couleur = (Color){ 240, 170, 50, 255 }; return "Fil en recharge";
        case EVT_FIL_SANS_CIBLE:*couleur = (Color){ 240, 170, 50, 255 }; return "Aucun dechet repere";
        default:                return "Pilotez le drone";
    }
}

static void dessinerPanneau(const Simulation *sim, float temps)
{
    int x = PANNEAU_X + 18, y = PANNEAU_Y + 16, l = PANNEAU_L - 36;
    int i;
    char texte[64];
    Color couleurMsg;
    const char *msg;

    DrawRectangleRounded((Rectangle){ PANNEAU_X, PANNEAU_Y, PANNEAU_L, PANNEAU_H }, 0.04f, 8, C_PANNEAU);

    /* mission */
    DrawText("MISSION", x, y, 14, C_TEXTE_DOUX);
    sprintf(texte, "%d / %d dechets", sim->nbCollectes, OBJECTIF_COLLECTE);
    DrawText(texte, x, y + 20, 22, C_TEXTE);
    barre(x, y + 50, l, sim->nbCollectes / (float)OBJECTIF_COLLECTE, C_ACCENT);

    /* statistiques */
    y += 84;
    DrawText("RESERVE", x, y, 14, C_TEXTE_DOUX);
    sprintf(texte, "Detectes : %d", sim->nbDetectes);
    DrawText(texte, x, y + 22, 18, C_TEXTE);
    sprintf(texte, "A ramasser : %d", compterDechetsARamasser(sim));
    DrawText(texte, x, y + 46, 18, C_TEXTE);

    /* batteries */
    y += 84;
    DrawText("BATTERIES", x, y, 14, C_TEXTE_DOUX);
    jaugeBatterie(x, y + 22, l, "Drone", sim->drone.batterie, sim->drone.retourAuto, temps);
    jaugeBatterie(x, y + 70, l, "Robot", sim->robot.batterie, sim->robot.retourAuto, temps);

    /* benne du robot */
    y += 126;
    DrawText("BENNE DU ROBOT", x, y, 14, C_TEXTE_DOUX);
    for (i = 0; i < CAPACITE_ROBOT; i++) {
        Rectangle r = { (float)(x + i * 56), (float)(y + 22), 48, 30 };
        DrawRectangleRounded(r, 0.3f, 6, (i < sim->robot.charge) ? C_ACCENT : (Color){ 50, 62, 74, 255 });
    }

    /* fil de recuperation (extension 4) */
    y += 64;
    if (!filDebloque(sim)) {
        sprintf(texte, "FIL (F) : %d / %d dechets", sim->nbCollectes, SEUIL_FIL);
        DrawText(texte, x, y, 16, C_TEXTE_DOUX);
        barre(x, y + 22, l, sim->nbCollectes / (float)SEUIL_FIL, (Color){ 120, 130, 140, 255 });
    } else if (sim->robot.attenteFil > 0) {
        DrawText("FIL (F) : recharge...", x, y, 16, (Color){ 240, 170, 50, 255 });
        barre(x, y + 22, l, 1.0f - sim->robot.attenteFil / (float)ATTENTE_FIL,
              (Color){ 240, 170, 50, 255 });
    } else {
        DrawText("FIL (F) : PRET !", x, y, 16, (Color){ 60, 200, 230, 255 });
        barre(x, y + 22, l, 1.0f, (Color){ 60, 200, 230, 255 });
    }

    /* evenement */
    y += 48;
    msg = texteEvenement(sim->evenement, &couleurMsg);
    DrawRectangleRounded((Rectangle){ (float)x - 6, (float)y, (float)l + 12, 36 }, 0.3f, 6, (Color){ 36, 48, 60, 255 });
    DrawText(msg, x + 4, y + 10, 16, couleurMsg);

    /* commandes */
    y += 54;
    DrawText("COMMANDES", x, y, 14, C_TEXTE_DOUX);
    DrawText("Drone : Z Q S D ou fleches", x, y + 22, 16, C_TEXTE);
    DrawText("Robot : I J K L    Fil : F", x, y + 44, 16, C_TEXTE);
    DrawText("Quitter : X ou Echap", x, y + 66, 16, C_TEXTE);

    /* legende */
    y += 96;
    DrawText("LEGENDE", x, y, 14, C_TEXTE_DOUX);
    DrawRectangle(x, y + 22, 14, 14, (Color){ 200, 70, 55, 255 });
    DrawText("Centre", x + 22, y + 21, 16, C_TEXTE);
    DrawRectangle(x + 120, y + 22, 14, 14, (Color){ 255, 220, 60, 255 });
    DrawText("Recharge", x + 142, y + 21, 16, C_TEXTE);
    DrawCircle(x + 7, y + 53, 7, (Color){ 255, 70, 60, 255 });
    DrawText("Dechet repere", x + 22, y + 45, 16, C_TEXTE);
}

/* ------------------------------------------------------------------ */
/* Ecrans                                                               */
/* ------------------------------------------------------------------ */

/* Bouton du menu ; retourne 1 s'il est clique */
static int bouton(Rectangle r, const char *titre, const char *detail, Vector2 souris)
{
    int survole = CheckCollisionPointRec(souris, r);
    DrawRectangleRounded((Rectangle){ r.x + 4, r.y + 6, r.width, r.height }, 0.25f, 8, Fade(BLACK, 0.35f));
    DrawRectangleRounded(r, 0.25f, 8, survole ? (Color){ 70, 160, 95, 255 } : (Color){ 36, 56, 48, 255 });
    DrawRectangleRoundedLinesEx(r, 0.25f, 8, 2.0f, C_ACCENT);
    texteCentre(titre, (int)(r.x + r.width / 2), (int)r.y + 22, 30, C_TEXTE);
    texteCentre(detail, (int)(r.x + r.width / 2), (int)r.y + 62, 16, C_TEXTE_DOUX);
    return survole && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

int dessinerMenu(void)
{
    Vector2 souris = sourisVirtuelle();
    int choix = MENU_RIEN;
    int l, c;

    BeginTextureMode(ecran);
    /* fond : prairie et arbres decoratifs */
    for (l = 0; l < ECRAN_HAUTEUR / TAILLE_CASE + 1; l++)
        for (c = 0; c < ECRAN_LARGEUR / TAILLE_CASE + 1; c++)
            DrawRectangle(c * TAILLE_CASE, l * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE,
                          varier((Color){ 60, 120, 60, 255 }, hachage(l, c)));
    for (c = 0; c < 40; c++) {
        int h = hachage(99, c);
        float x = (float)(h % ECRAN_LARGEUR), y = (float)((h >> 11) % ECRAN_HAUTEUR);
        DrawCircleV((Vector2){ x + 5, y + 6 }, 22, Fade(BLACK, 0.25f));
        DrawCircleV((Vector2){ x, y }, 22, varier((Color){ 34, 100, 46, 255 }, h));
    }
    DrawRectangle(0, 0, ECRAN_LARGEUR, ECRAN_HAUTEUR, Fade(BLACK, 0.45f));


    texteCentre("EcoBots", ECRAN_LARGEUR / 2, 120, 90, C_TEXTE);
    texteCentre("Protection d'une reserve naturelle", ECRAN_LARGEUR / 2, 220, 28, C_ACCENT);
    texteCentre("Le drone repere les dechets, le robot les ramasse et les rapporte au centre.",
                ECRAN_LARGEUR / 2, 270, 20, C_TEXTE_DOUX);

    if (bouton((Rectangle){ ECRAN_LARGEUR / 2.0f - 320, 340, 300, 100 }, "Carte fixe",
               "touche 1", souris))
        choix = MENU_CARTE_FIXE;
    if (bouton((Rectangle){ ECRAN_LARGEUR / 2.0f + 20, 340, 300, 100 }, "Carte aleatoire",
               "touche 2", souris))
        choix = MENU_ALEATOIRE;

    {
        char objectif[96];
        sprintf(objectif, "Objectif : collecter %d dechets avant %d tours.",
                OBJECTIF_COLLECTE, TOURS_MAX);
        texteCentre(objectif, ECRAN_LARGEUR / 2, 490, 22, C_TEXTE);
    }
    texteCentre("Drone : Z Q S D ou fleches     Robot : I J K L     Fil : F     Quitter : Echap",
                ECRAN_LARGEUR / 2, 530, 20, C_TEXTE_DOUX);
    EndTextureMode();

    afficherEcranVirtuel();
    return choix;
}

/* Dessine la reserve, les engins, la barre du haut et le panneau */
static void dessinerScene(const Simulation *sim, float dt)
{
    float temps = (float)GetTime();
    float lissage = 1.0f - expf(-dt * 16.0f);
    Vector2 cibleDrone = centreCase(sim->drone.pos);
    Vector2 cibleRobot = centreCase(sim->robot.pos);
    int l, c;
    char texte[64];

    /* deplacement fluide des engins vers leur case */
    if (!positionsInitialisees) {
        droneAffiche = cibleDrone;
        robotAffiche = cibleRobot;
        positionsInitialisees = 1;
    }
    droneAffiche.x += (cibleDrone.x - droneAffiche.x) * lissage;
    droneAffiche.y += (cibleDrone.y - droneAffiche.y) * lissage;
    robotAffiche.x += (cibleRobot.x - robotAffiche.x) * lissage;
    robotAffiche.y += (cibleRobot.y - robotAffiche.y) * lissage;

    ClearBackground(C_FOND);

    /* barre du haut */
    DrawText("EcoBots", GRILLE_X, 18, 44, C_TEXTE);
    DrawText("Protection d'une reserve naturelle", GRILLE_X + 200, 34, 20, C_ACCENT);
    sprintf(texte, "Tour %d / %d", sim->nbTours, TOURS_MAX);
    DrawText(texte, GRILLE_X + LARGEUR * TAILLE_CASE - MeasureText(texte, 24), 30, 24, C_TEXTE);

    /* cadre de la reserve */
    DrawRectangle(GRILLE_X - 6, GRILLE_Y - 6, LARGEUR * TAILLE_CASE + 12,
                  HAUTEUR * TAILLE_CASE + 12, (Color){ 70, 52, 34, 255 });

    /* cases */
    for (l = 0; l < HAUTEUR; l++) {
        for (c = 0; c < LARGEUR; c++) {
            switch (sim->grille[l][c]) {
                case OBSTACLE:
                    switch (sim->decor[l][c]) {
                        case DECOR_EAU:      dessinerEau(sim, l, c, temps); break;
                        case DECOR_ROCHER:   dessinerRocher(l, c);          break;
                        case DECOR_BARRIERE: dessinerBarriere(sim, l, c);   break;
                        default:             dessinerArbre(l, c);           break;
                    }
                    break;
                case STATION:
                    dessinerStation(l, c, temps);
                    break;
                case DECHET:
                    if (sim->connu[l][c])
                        dessinerDechet(l, c, temps);
                    else
                        dessinerHerbe(l, c);   /* dechet pas encore detecte */
                    break;
                default:
                    dessinerHerbe(l, c);
                    break;
            }
        }
    }
    /* le centre deborde sur les cases voisines : on le dessine apres */
    dessinerCentre(sim->centre.ligne, sim->centre.colonne, temps);

    /* zone de detection du drone (sa case et les 8 voisines) */
    {
        Rectangle zone = { droneAffiche.x - 1.5f * TAILLE_CASE, droneAffiche.y - 1.5f * TAILLE_CASE,
                           3.0f * TAILLE_CASE, 3.0f * TAILLE_CASE };
        float finX = zone.x + zone.width, finY = zone.y + zone.height;
        /* on ne deborde pas de la grille quand le drone est au bord */
        if (zone.x < GRILLE_X) zone.x = GRILLE_X;
        if (zone.y < GRILLE_Y) zone.y = GRILLE_Y;
        if (finX > GRILLE_X + LARGEUR * TAILLE_CASE) finX = GRILLE_X + LARGEUR * TAILLE_CASE;
        if (finY > GRILLE_Y + HAUTEUR * TAILLE_CASE) finY = GRILLE_Y + HAUTEUR * TAILLE_CASE;
        zone.width = finX - zone.x;
        zone.height = finY - zone.y;
        DrawRectangleRec(zone, Fade((Color){ 120, 220, 255, 255 }, 0.12f));
        DrawRectangleLinesEx(zone, 2.0f, Fade((Color){ 120, 220, 255, 255 }, 0.6f));
    }

    /* fil lance par le robot (extension 4) : une corde avec un crochet */
    if (sim->robot.animFil > 0) {
        Vector2 cible = centreCase(sim->robot.cibleFil);
        float alpha = sim->robot.animFil / (float)DUREE_ANIM_FIL;
        DrawLineEx(robotAffiche, cible, 4.0f, Fade((Color){ 60, 40, 20, 255 }, alpha));
        DrawLineEx(robotAffiche, cible, 2.0f, Fade((Color){ 230, 200, 120, 255 }, alpha));
        DrawRing(cible, 7, 10, 0, 360, 20, Fade((Color){ 60, 200, 230, 255 }, alpha));
    }

    dessinerRobot(robotAffiche, sim->robot.charge, temps);
    dessinerDrone(droneAffiche, temps);

    /* etiquette au-dessus d'un engin en retour automatique (extension 3) */
    if (sim->robot.retourAuto)
        texteCentre("AUTO", (int)robotAffiche.x, (int)robotAffiche.y - 30, 14,
                    (Color){ 60, 200, 230, 255 });
    if (sim->drone.retourAuto)
        texteCentre("AUTO", (int)droneAffiche.x, (int)droneAffiche.y - 36, 14,
                    (Color){ 60, 200, 230, 255 });

    dessinerPanneau(sim, temps);
}

void dessinerJeu(const Simulation *sim, float dt)
{
    BeginTextureMode(ecran);
    dessinerScene(sim, dt);
    EndTextureMode();
    afficherEcranVirtuel();
}

/* Ecran de fin : la reserve reste visible, avec le bilan par-dessus */
void dessinerFin(const Simulation *sim, float dt)
{
    int x = ECRAN_LARGEUR / 2, y = 190;
    char texte[96];
    const char *titre;
    Color couleur = C_TEXTE;

    switch (sim->raisonFin) {
        case FIN_OBJECTIF: titre = "Mission accomplie !"; couleur = C_ACCENT; break;
        case FIN_TOURS:    titre = "Temps ecoule";        couleur = (Color){ 240, 170, 50, 255 }; break;
        case FIN_PANNE:    titre = "Robot en panne";      couleur = (Color){ 235, 70, 60, 255 }; break;
        default:           titre = "Simulation arretee";  break;
    }

    BeginTextureMode(ecran);
    dessinerScene(sim, dt);
    DrawRectangle(0, 0, ECRAN_LARGEUR, ECRAN_HAUTEUR, Fade(BLACK, 0.6f));
    DrawRectangleRounded((Rectangle){ x - 300.0f, y - 50.0f, 600, 440 }, 0.08f, 8, C_PANNEAU);
    texteCentre(titre, x, y - 20, 44, couleur);

    sprintf(texte, "Dechets collectes : %d / %d", sim->nbCollectes, OBJECTIF_COLLECTE);
    texteCentre(texte, x, y + 60, 24, C_TEXTE);
    sprintf(texte, "Dechets detectes : %d", sim->nbDetectes);
    texteCentre(texte, x, y + 100, 22, C_TEXTE_DOUX);
    sprintf(texte, "Dechets restants : %d (dont %d dans le robot)",
            sim->nbPresents, sim->robot.charge);
    texteCentre(texte, x, y + 134, 22, C_TEXTE_DOUX);
    sprintf(texte, "Tours joues : %d", sim->nbTours);
    texteCentre(texte, x, y + 168, 22, C_TEXTE_DOUX);
    sprintf(texte, "Deplacements : drone %d, robot %d",
            sim->drone.nbDeplacements, sim->robot.nbDeplacements);
    texteCentre(texte, x, y + 202, 22, C_TEXTE_DOUX);

    texteCentre("Appuyez sur Entree ou Echap pour quitter", x, y + 300, 20, C_ACCENT);
    EndTextureMode();
    afficherEcranVirtuel();
}

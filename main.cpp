#include <SDL2/SDL.h>     // On inclut la bibliothèque SDL2 pour tout ce qui est fenêtre, rendu, événements, etc.
#include <stdio.h>        // Pour les entrées/sorties standard (printf, fopen, fscanf, fprintf…)
#include <stdlib.h>       // Pour rand, srand, malloc éventuel, etc.
#include <string.h>       // Pour memset, strlen, snprintf…
#include <time.h>         // Pour récupérer l’heure actuelle et l’utiliser comme graine du random
#include <stdbool.h>      // Pour avoir les types bool, true, false
#include <stdint.h>       // Pour les types entiers à taille fixe (uint8_t par exemple)




// Dimensions logiques de la grille de Tetris : 10 cases de large, 20 de haut
#define LARGEUR_GRILLE    10
#define HAUTEUR_GRILLE    20
// Taille en pixels d’un bloc (une case)
#define TAILLE_BLOC       30
// Largeur totale de la fenêtre : largeur de la grille + la zone de droite (sidebar) de 6 blocs
#define LARGEUR_ECRAN     (LARGEUR_GRILLE * TAILLE_BLOC + 6 * TAILLE_BLOC)


// Hauteur du bandeau supérieur (zone titre / HUD) en pixels
#define HAUTEUR_BANDEAU   60
// Hauteur totale de la fenêtre : hauteur de la grille + bandeau du haut
#define HAUTEUR_ECRAN     (HAUTEUR_GRILLE * TAILLE_BLOC + HAUTEUR_BANDEAU)


// Fréquence d’images cible (pour limiter le CPU et avoir un rendu régulier)
#define FPS 60


// Structure qui représente une pièce en cours de chute
typedef struct {
    int x, y;                         // Position de la pièce sur la grille (en cases, pas en pixels)
    int rotation;                     // Indice de rotation (0,1,2,3)
    int type;                         // Type de pièce (0 à 6, correspond aux formes I,O,T,S,Z,J,L)
    const int (*forme)[4][4];         // Pointeur vers le tableau 4x4x4 contenant les rotations de cette pièce
    SDL_Color couleur;                // Couleur de la pièce à l’écran
} Piece;


// Tableau des couleurs pour chacun des 7 types de pièces (en RGBA)
static const SDL_Color couleurs_pieces[7] = {
    {  0, 240, 240, 255}, // I
    {240, 240,   0, 255}, // O
    {160,   0, 240, 255}, // T
    {  0, 200,   0, 255}, // S
    {240,   0,   0, 255}, // Z
    {  0,  80, 240, 255}, // J
    {255, 140,   0, 255}  // L
};


// Chaque forme est décrite comme 4 rotations, chacune étant une matrice 4x4 de 0/1
// 1 = bloc présent, 0 = vide


// Forme I, 4 rotations possibles
static const int forme_I[4][4][4] = {
    {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
    {{0,0,1,0},{0,0,1,0},{0,0,1,0},{0,0,1,0}},
    {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,0,0},{0,1,0,0},{0,1,0,0}}
};


// Forme O (carré), rotations toutes identiques
static const int forme_O[4][4][4] = {
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}}
};


// Forme T
static const int forme_T[4][4][4] = {
    {{0,1,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,1,0},{0,1,0,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,1,0},{0,1,0,0},{0,0,0,0}},
    {{0,1,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}}
};


// Forme S
static const int forme_S[4][4][4] = {
    {{0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,0,0}},
    {{0,0,0,0},{0,1,1,0},{1,1,0,0},{0,0,0,0}},
    {{1,0,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}}
};


// Forme Z
static const int forme_Z[4][4][4] = {
    {{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,0,1,0},{0,1,1,0},{0,1,0,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,0,0},{0,1,1,0},{0,0,0,0}},
    {{0,1,0,0},{1,1,0,0},{1,0,0,0},{0,0,0,0}}
};


// Forme J
static const int forme_J[4][4][4] = {
    {{1,0,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,0,0},{0,1,0,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,1,0},{0,0,1,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,0,0},{1,1,0,0},{0,0,0,0}}
};


// Forme L
static const int forme_L[4][4][4] = {
    {{0,0,1,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,1,0},{1,0,0,0},{0,0,0,0}},
    {{1,1,0,0},{0,1,0,0},{0,1,0,0},{0,0,0,0}}
};


// Tableau des pointeurs vers les formes : index 0..6 -> forme_I, forme_O, etc.
static const int (*formes[7])[4][4] = {
    forme_I, forme_O, forme_T, forme_S, forme_Z, forme_J, forme_L
};


// Grille de jeu : pour chaque case, un uint8_t qui vaut 0 si vide, sinon (type+1)
static uint8_t grille[HAUTEUR_GRILLE][LARGEUR_GRILLE];


// La pièce actuellement en train de tomber
static Piece piece_courante;
// Type de la prochaine pièce (affichée à droite)
static int type_prochain = 0;


// Variables de scoring
static int score = 0;
static int lignes_effacees = 0;
static int meilleur_score = 0;
// Nom du fichier qui stocke le highscore
static const char *fichier_highscore = "highscore.txt";


// Flags pour l’état de la partie
static bool partie_terminee = false;  // boucle principale à arrêter ?
static bool game_over = false;        // joueur a perdu ?


// Pointeurs SDL pour la fenêtre et le renderer
static SDL_Window   *fenetre = NULL;
static SDL_Renderer *rendu   = NULL;


// Rectangle du bouton "RESET BEST" dans la sidebar
static SDL_Rect btn_reset_best = {0, 0, 0, 0};


// Petit helper : renvoie un entier aléatoire entre min et max inclus
static int alea_entre(int min, int max) {
    return min + rand() % (max - min + 1);
}


// ---- Gestion du highscore sur disque ----
// Charge le highscore depuis le fichier (si possible)
static void charger_highscore(void) {
    FILE *f = fopen(fichier_highscore, "r");     // On ouvre le fichier en lecture
    if (!f) {                                    // Si le fichier n’existe pas ou erreur...
        meilleur_score = 0;                      // on remet le highscore à 0
        return;
    }
    // On lit un entier dans le fichier, sinon on remet à 0
    if (fscanf(f, "%d", &meilleur_score) != 1)
        meilleur_score = 0;
    fclose(f);                                   // On n’oublie pas de fermer le fichier
}


// Sauvegarde le highscore actuel dans le fichier
static void sauvegarder_highscore(void) {
    // "w" ouvre le fichier en écriture et TRONQUE le contenu (écrase le précédent)
    FILE *f = fopen(fichier_highscore, "w");
    if (!f) return;                              // Si on ne peut pas ouvrir, on abandonne
    fprintf(f, "%d\n", meilleur_score);          // On écrit le meilleur score
    fclose(f);                                   // On ferme proprement
}


// Met à jour le highscore si le score actuel le dépasse
static void maj_highscore_si_battu(void) {
    if (score > meilleur_score) {                // Si on a battu le record
        meilleur_score = score;                  // on le met à jour
        sauvegarder_highscore();                 // et on le écrit sur disque
    }
}


// Remet le highscore à zéro (et écrit ça dans le fichier)
static void reset_highscore(void) {
    meilleur_score = 0;
    sauvegarder_highscore();
}


// Calcule le bounding box (min/max x,y) d’une forme 4x4 (utile pour centrer)
static void shape_bounds_4x4(const int shape[4][4],
                             int *minx, int *miny, int *maxx, int *maxy)
{
    int mnx = 4, mny = 4;   // valeurs initiales grandes
    int mxx = -1, mxy = -1; // valeurs initiales petites
    // On parcourt chaque cellule 4x4
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            if (shape[y][x]) {        // si bloc présent
                if (x < mnx) mnx = x; // on met à jour les min/max
                if (y < mny) mny = y;
                if (x > mxx) mxx = x;
                if (y > mxy) mxy = y;
            }
        }
    }
    // Si aucune case n’était occupée (par sécurité), on renvoie un truc trivial
    if (mxx < 0) { mnx = mny = 0; mxx = mxy = 0; }
    *minx = mnx; *miny = mny;
    *maxx = mxx; *maxy = mxy;
}


// Teste si une pièce placée à (x,y) avec la rotation donnée entre en collision
// soit avec les murs, soit avec le bas, soit avec des blocs déjà posés.
static bool collision(int x, int y, int rotation) {
    const int (*forme)[4] = piece_courante.forme[rotation]; // forme 4x4 de la rotation
    // On balaie les 4x4 blocs de la forme
    for (int by = 0; by < 4; by++) {
        for (int bx = 0; bx < 4; bx++) {
            if (forme[by][bx]) {                  // si bloc présent
                int gx = x + bx;                  // coordonnée sur la grille en x
                int gy = y + by;                  // coordonnée sur la grille en y
                // Si on sort de la grille (gauche/droite/bas), c’est une collision
                if (gx < 0 || gx >= LARGEUR_GRILLE || gy >= HAUTEUR_GRILLE)
                    return true;
                // Si on est dans la grille (gy>=0) et qu’il y a déjà un bloc
                if (gy >= 0 && grille[gy][gx] != 0)
                    return true;
            }
        }
    }
    return false;                                  // sinon pas de collision détectée
}


// Pose définitivement la pièce courante dans la grille (quand elle ne peut plus descendre)
static void poser_piece(void) {
    const int (*forme)[4] = piece_courante.forme[piece_courante.rotation];
    uint8_t cell = (uint8_t)(piece_courante.type + 1); // type+1 pour stocker dans la grille
    for (int by = 0; by < 4; by++) {
        for (int bx = 0; bx < 4; bx++) {
            if (forme[by][bx]) {
                int gx = piece_courante.x + bx;
                int gy = piece_courante.y + by;
                // On vérifie qu’on est bien dans la grille avant d’écrire
                if (gy >= 0 && gx >= 0 && gx < LARGEUR_GRILLE && gy < HAUTEUR_GRILLE)
                    grille[gy][gx] = cell;
            }
        }
    }
}


// Parcourt la grille, supprime les lignes pleines et compresse vers le bas.
// Renvoie le nombre de lignes effacées.
static int effacer_lignes(void) {
    int effacees = 0;                         // compteur de lignes virées
    int dest = HAUTEUR_GRILLE - 1;            // index de la ligne destination (qui descend)


    // On part du bas (src) et on remonte
    for (int src = HAUTEUR_GRILLE - 1; src >= 0; src--) {
        bool pleine = true;                   // on suppose la ligne pleine
        for (int x = 0; x < LARGEUR_GRILLE; x++) {
            if (grille[src][x] == 0) {       // si on trouve un trou
                pleine = false;
                break;
            }
        }
        if (pleine) {
            effacees++;                      // on incrémente le nombre de lignes effacées
        } else {
            // Ligne non pleine : on la remonte en bas si besoin
            if (src != dest) {
                for (int x = 0; x < LARGEUR_GRILLE; x++)
                    grille[dest][x] = grille[src][x];
            }
            dest--;                          // on remonte la destination
        }
    }


    // Toutes les lignes au-dessus de dest doivent être vidées (remplies de 0)
    for (int y = 0; y <= dest; y++)
        for (int x = 0; x < LARGEUR_GRILLE; x++)
            grille[y][x] = 0;


    return effacees;                         // on renvoie combien de lignes sont tombées
}


// Met à jour le score en fonction du nombre de lignes effacées d’un coup
static void mettre_a_jour_score(int effacees) {
    // Barème classique Tetris : 1,2,3,4 lignes -> 40, 100, 300, 1200
    static const int points[] = {0, 40, 100, 300, 1200};
    if (effacees > 0 && effacees <= 4) {
        score += points[effacees];           // on ajoute les points
        lignes_effacees += effacees;         // et on compte les lignes totales
    }
}


// Essaie de faire tourner la pièce en testant plusieurs petits décalages (wall kicks)
static bool tenter_rotation_avec_kicks(int dir) {
    int oldr = piece_courante.rotation;      // rotation actuelle
    int nr = (oldr + dir) % 4;               // nouvelle rotation (dir = +1 ou -1)
    if (nr < 0) nr += 4;                     // on ramène dans [0,3]


    // Série de offsets (kicks) à tester pour placer la pièce sans collision
    static const int kicks[][2] = {
        { 0,  0},
        {-1,  0}, { 1,  0},
        {-2,  0}, { 2,  0},
        { 0, -1},
        {-1, -1}, { 1, -1},
        { 0, -2}
    };


    // On parcourt tous ces décalages possibles
    for (size_t i = 0; i < sizeof(kicks)/sizeof(kicks[0]); i++) {
        int nx = piece_courante.x + kicks[i][0];
        int ny = piece_courante.y + kicks[i][1];
        // Si aucune collision à cette position avec la nouvelle rotation
        if (!collision(nx, ny, nr)) {
            piece_courante.x = nx;           // on accepte la rotation
            piece_courante.y = ny;
            piece_courante.rotation = nr;
            return true;
        }
    }
    return false;                            // rotation impossible
}


// Initialise la pièce courante à partir de type_prochain et génère le prochain type
static void initialiser_piece(void) {
    piece_courante.type  = type_prochain;             // la pièce en cours prend ce type
    piece_courante.forme = formes[piece_courante.type]; // et récupère le tableau de formes


    type_prochain = alea_entre(0, 6);                 // on tire aléatoirement la prochaine


    piece_courante.rotation = 0;                      // on commence toujours en rotation 0
    piece_courante.couleur  = couleurs_pieces[piece_courante.type]; // couleur associée


    // On récupère la forme actuelle pour calculer les bornes
    const int (*sh)[4] = piece_courante.forme[piece_courante.rotation];
    int minx, miny, maxx, maxy;
    shape_bounds_4x4(sh, &minx, &miny, &maxx, &maxy); // bounding box du 4x4


    // Largeur en blocs de la pièce
    int pw = (maxx - minx + 1);
    // On centre la pièce horizontalement dans la grille
    piece_courante.x = (LARGEUR_GRILLE - pw) / 2 - minx;
    // On la met au-dessus de la grille si besoin (y négatif possible)
    piece_courante.y = -miny;
}


// Remet le jeu à zéro (nouvelle partie)
static void reset_game(void) {
    memset(grille, 0, sizeof(grille));      // on vide complètement la grille
    score = 0;                              // score remis à 0
    lignes_effacees = 0;                    // compte de lignes remis à 0
    game_over = false;                      // on n’est plus en game over


    type_prochain = alea_entre(0, 6);       // premier type aléatoire
    initialiser_piece();                    // et on spawn la première pièce


    SDL_SetWindowTitle(fenetre, "Tetris");  // titre de la fenêtre remis proprement
}


// Initialise SDL, crée la fenêtre, le renderer, et prépare le jeu
static bool initialiser_sdl_et_jeu(void) {
    // Initialisation de SDL, uniquement la partie vidéo
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        return false;


    // Création de la fenêtre centrée, avec la taille calculée
    fenetre = SDL_CreateWindow(
        "Tetris",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        LARGEUR_ECRAN, HAUTEUR_ECRAN,
        SDL_WINDOW_SHOWN
    );
    if (!fenetre)
        return false;


    // Création du renderer accéléré avec VSYNC
    rendu = SDL_CreateRenderer(
        fenetre, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!rendu)
        return false;


    // On active le mode de mélange (alpha) pour les transparences
    SDL_SetRenderDrawBlendMode(rendu, SDL_BLENDMODE_BLEND);


    // On initialise le générateur aléatoire avec l’heure actuelle
    srand((unsigned)time(NULL));


    // On charge le highscore depuis le fichier puis on lance une nouvelle partie
    charger_highscore();
    reset_game();
    return true;
}


// ---- Dessin des chiffres façon afficheur 7 segments pour le score ----


// Dessine une « capsule » (rectangle avec extrémités arrondies approximatives)
static void draw_segment_capsule(SDL_Renderer *r, int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;   // sécurité : si dimension invalide, on ne dessine pas


    if (w >= h) {
        // Capsule horizontale : milieu rectangulaire + deux caps carrés aux extrémités
        SDL_Rect mid  = { x + h/2,     y,       w - h, h };
        SDL_Rect capL = { x,           y,       h,     h };
        SDL_Rect capR = { x + w - h,   y,       h,     h };
        if (mid.w > 0) SDL_RenderFillRect(r, &mid);
        SDL_RenderFillRect(r, &capL);
        SDL_RenderFillRect(r, &capR);
    } else {
        // Capsule verticale : même principe mais tourné
        SDL_Rect mid  = { x,       y + w/2, w, h - w };
        SDL_Rect capT = { x,       y,       w, w     };
        SDL_Rect capB = { x,       y + h - w, w, w   };
        if (mid.h > 0) SDL_RenderFillRect(r, &mid);
        SDL_RenderFillRect(r, &capT);
        SDL_RenderFillRect(r, &capB);
    }
}


// Clamp d’un entier entre lo et hi
static int clampi(int v, int lo, int hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}


// Dessine une capsule plus petite à l’intérieur (pour faire un effet de bord)
static void draw_capsule_inset(SDL_Renderer *r,
                               int x, int y, int w, int h, int inset)
{
    int nx = x + inset, ny = y + inset;         // nouvelle position
    int nw = w - 2 * inset, nh = h - 2 * inset; // nouvelle taille
    if (nw <= 0 || nh <= 0) return;             // si ça devient négatif : on abandonne
    draw_segment_capsule(r, nx, ny, nw, nh);
}


// Dessine un segment du 7-seg, soit allumé (is_on=1) soit éteint (is_on=0)
static void draw_one_segment(SDL_Renderer *r, int is_on,
                             int x, int y, int w, int h, int scale,
                             SDL_Color on, SDL_Color off)
{
    SDL_Color off2 = off;        // couleur de base pour "éteint" légèrement transparente
    off2.a = 110;


    if (!is_on) {
        // Segment éteint : on dessine une capsule plus sombre
        SDL_SetRenderDrawColor(r, off2.r, off2.g, off2.b, off2.a);
        draw_segment_capsule(r, x, y, w, h);


        // On dessine un cœur encore plus transparent pour donner un peu de relief
        SDL_Color off_inner = off2;
        off_inner.a = 40;
        SDL_SetRenderDrawColor(r, off_inner.r, off_inner.g, off_inner.b, off_inner.a);
        draw_capsule_inset(r, x, y, w, h, SDL_max(1, scale));
        return;                 // et on s’arrête là
    }


    // Segment allumé : on commence par une sorte de halo autour
    SDL_Color glow = on;
    glow.a = 55;
    SDL_SetRenderDrawColor(r, glow.r, glow.g, glow.b, glow.a);
    draw_segment_capsule(r,
                         x - 2*scale, y - 2*scale,
                         w + 4*scale, h + 4*scale);


    // Puis on dessine le segment principal
    SDL_SetRenderDrawColor(r, on.r, on.g, on.b, on.a);
    draw_segment_capsule(r, x, y, w, h);


    // Puis un cœur plus clair pour simuler une intensité lumineuse
    SDL_Color core = (SDL_Color){
        (Uint8)clampi(on.r + 40, 0, 255),
        (Uint8)clampi(on.g + 40, 0, 255),
        (Uint8)clampi(on.b + 40, 0, 255),
        220
    };
    SDL_SetRenderDrawColor(r, core.r, core.g, core.b, core.a);
    draw_capsule_inset(r, x, y, w, h, SDL_max(1, 2*scale));


    // Et un dernier highlight blanc très transparent
    SDL_Color hi = (SDL_Color){255, 255, 255, 35};
    SDL_SetRenderDrawColor(r, hi.r, hi.g, hi.b, hi.a);
    draw_capsule_inset(r, x, y, w, h, SDL_max(1, 3*scale));
}


// Calcule la largeur en pixels d’un digit 7 segments pour un scale donné
static int digit_width_7seg(int scale) {
    int t   = 3 * scale;   // épaisseur du segment
    int L   = 14 * scale;  // longueur horizontale
    int gap = 2 * scale;   // petit gap
    return (t + L + gap + t); // total : segment gauche + milieu + gap + segment droit
}


// Idem pour la hauteur d’un digit 7 segments
static int digit_height_7seg(int scale) {
    int t   = 3 * scale;   // épaisseur du segment
    int H   = 16 * scale;  // hauteur d’un segment vertical
    int gap = 2 * scale;   // gaps inter-segments
    return (2*H + t + 2*gap + t);
}


// Dessine un chiffre 0..9 en 7 segments
static void draw_digit_7seg(SDL_Renderer *r, int digit,
                             int x, int y, int scale,
                             SDL_Color on, SDL_Color off)
{
    // Table de bits pour chaque chiffre : a,b,c,d,e,f,g (7 segments)
    // 1 = segment allumé
    static const unsigned char map[10] = {
        0b1111110, // 0
        0b0110000, // 1
        0b1101101, // 2
        0b1111001, // 3
        0b0110011, // 4
        0b1011011, // 5
        0b1011111, // 6
        0b1110000, // 7
        0b1111111, // 8
        0b1111011  // 9
    };


    int t   = 3 * scale;
    int L   = 14 * scale;
    int H   = 16 * scale;
    int gap = 2 * scale;
    unsigned char m = map[digit]; // pattern du chiffre demandé


    // On dessine chaque segment (positions codées à la main, oui c’est du bricolage graphique)
    // segment a (haut horizontal)
    draw_one_segment(r, (m & 0b1000000) != 0,
                     x + t,              y,
                     L, t, scale, on, off);
    // segment b (haut droite vertical)
    draw_one_segment(r, (m & 0b0100000) != 0,
                     x + t + L + gap,   y + t + gap,
                     t, H - t, scale, on, off);
    // segment c (bas droite vertical)
    draw_one_segment(r, (m & 0b0010000) != 0,
                     x + t + L + gap,   y + H + t + gap,
                     t, H - t, scale, on, off);
    // segment d (bas horizontal)
    draw_one_segment(r, (m & 0b0001000) != 0,
                     x + t,             y + 2*H + t + 2*gap,
                     L, t, scale, on, off);
    // segment e (bas gauche vertical)
    draw_one_segment(r, (m & 0b0000100) != 0,
                     x,                 y + H + t + gap,
                     t, H - t, scale, on, off);
    // segment f (haut gauche vertical)
    draw_one_segment(r, (m & 0b0000010) != 0,
                     x,                 y + t + gap,
                     t, H - t, scale, on, off);
    // segment g (milieu horizontal)
    draw_one_segment(r, (m & 0b0000001) != 0,
                     x + t,             y + H + gap,
                     L, t, scale, on, off);
}


// Dessine un nombre entier centré dans une zone, en 7 segments
static void draw_number_7seg_centered(SDL_Renderer *r, int value,
                                      int zone_x, int zone_y, int zone_w,
                                      int scale, SDL_Color on, SDL_Color off)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", value);   // on convertit la valeur en chaîne


    int spacing = 6 * scale;                  // espace entre digits
    int dw = digit_width_7seg(scale);         // largeur d’un digit
    int len = (int)strlen(buf);               // nombre de chiffres
    int total_w = len * dw + (len - 1) * spacing; // largeur totale du nombre
    int start_x = zone_x + (zone_w - total_w) / 2; // on centre dans la zone


    // On dessine chaque caractère si c’est bien un chiffre
    for (int i = 0; i < len; i++) {
        int d = buf[i] - '0';
        if (d >= 0 && d <= 9)
            draw_digit_7seg(r, d,
                            start_x + i * (dw + spacing),
                            zone_y, scale, on, off);
    }
}


// ---- Police bitmap 5x7 (petite police maison) ----


// Un glyphe : caractère + 7 lignes de 5 bits
typedef struct {
    char    ch;       // caractère représenté
    uint8_t rows[7];  // bitmap 5 bits par ligne (du bit 4 au bit 0)
} Glyph5x7;


// Table des glyphes disponibles : quelques lettres, chiffres, et symboles nécessaires
static const Glyph5x7 font5x7[] = {
    {'A',{0b01110,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}},
    {'B',{0b11110,0b10001,0b10001,0b11110,0b10001,0b10001,0b11110}},
    {'C',{0b01110,0b10001,0b10000,0b10000,0b10000,0b10001,0b01110}},
    {'D',{0b11110,0b10001,0b10001,0b10001,0b10001,0b10001,0b11110}},
    {'E',{0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b11111}},
    {'G',{0b01110,0b10001,0b10000,0b10111,0b10001,0b10001,0b01110}},
    {'H',{0b10001,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}},
    {'I',{0b01110,0b00100,0b00100,0b00100,0b00100,0b00100,0b01110}},
    {'L',{0b10000,0b10000,0b10000,0b10000,0b10000,0b10000,0b11111}},
    {'M',{0b10001,0b11011,0b10101,0b10101,0b10001,0b10001,0b10001}},
    {'N',{0b10001,0b11001,0b10101,0b10011,0b10001,0b10001,0b10001}},
    {'O',{0b01110,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}},
    {'P',{0b11110,0b10001,0b10001,0b11110,0b10000,0b10000,0b10000}},
    {'Q',{0b01110,0b10001,0b10001,0b10001,0b10101,0b10010,0b01101}},
    {'R',{0b11110,0b10001,0b10001,0b11110,0b10100,0b10010,0b10001}},
    {'S',{0b01111,0b10000,0b10000,0b01110,0b00001,0b00001,0b11110}},
    {'T',{0b11111,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100}},
    {'U',{0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}},
    {'V',{0b10001,0b10001,0b10001,0b10001,0b01010,0b01010,0b00100}},


    {'0',{0b01110,0b10001,0b10011,0b10101,0b11001,0b10001,0b01110}},
    {'1',{0b00100,0b01100,0b00100,0b00100,0b00100,0b00100,0b01110}},
    {'2',{0b01110,0b10001,0b00001,0b00010,0b00100,0b01000,0b11111}},
    {'3',{0b11110,0b00001,0b00001,0b01110,0b00001,0b00001,0b11110}},
    {'4',{0b00010,0b00110,0b01010,0b10010,0b11111,0b00010,0b00010}},
    {'5',{0b11111,0b10000,0b10000,0b11110,0b00001,0b00001,0b11110}},
    {'6',{0b01110,0b10000,0b10000,0b11110,0b10001,0b10001,0b01110}},
    {'7',{0b11111,0b00001,0b00010,0b00100,0b01000,0b01000,0b01000}},
    {'8',{0b01110,0b10001,0b10001,0b01110,0b10001,0b10001,0b01110}},
    {'9',{0b01110,0b10001,0b10001,0b01111,0b00001,0b00001,0b01110}},


    {'e',{0b00000,0b00000,0b01110,0b10001,0b11111,0b10000,0b01110}},
    {'t',{0b00100,0b00100,0b11111,0b00100,0b00100,0b00100,0b00011}},
    {'r',{0b00000,0b00000,0b10110,0b11001,0b10000,0b10000,0b10000}},
    {'i',{0b00100,0b00000,0b01100,0b00100,0b00100,0b00100,0b01110}},
    {'s',{0b00000,0b00000,0b01111,0b10000,0b01110,0b00001,0b11110}},


    {':',{0b00000,0b00100,0b00100,0b00000,0b00100,0b00100,0b00000}},
    {'/',{0b00001,0b00010,0b00100,0b01000,0b10000,0b00000,0b00000}},
    {' ',{0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b00000}},
};


// Cherche un glyphe 5x7 pour un caractère donné
static const Glyph5x7* get_glyph5x7(char c) {
    for (size_t i = 0; i < sizeof(font5x7)/sizeof(font5x7[0]); i++)
        if (font5x7[i].ch == c)
            return &font5x7[i];
    return NULL; // pas trouvé : on ne sait pas dessiner ce caractère
}


// Dessine un caractère 5x7 à l’écran, avec un facteur d’échelle
static void draw_char5x7(SDL_Renderer *r, char c,
                         int x, int y, int scale, SDL_Color col)
{
    const Glyph5x7 *g = get_glyph5x7(c);  // on récupère la définition du glyphe
    if (!g) return;                       // si absent, on abandonne


    SDL_SetRenderDrawColor(r, col.r, col.g, col.b, col.a); // couleur du texte


    // On parcourt chaque ligne (7) et chaque bit (5)
    for (int row = 0; row < 7; row++) {
        for (int colBit = 0; colBit < 5; colBit++) {
            int bit = (g->rows[row] >> (4 - colBit)) & 1; // bit 4 = colonne 0
            if (bit) {
                SDL_Rect px = {
                    x + colBit * scale,
                    y + row    * scale,
                    scale, scale
                };
                SDL_RenderFillRect(r, &px); // on dessine un petit carré pour chaque pixel allumé
            }
        }
    }
}


// Dessine une chaîne de caractères en 5x7
static void draw_text5x7(SDL_Renderer *r, const char *txt,
                         int x, int y, int scale, SDL_Color col)
{
    int cursor = x;                       // position x courante
    for (size_t i = 0; txt[i] != '\0'; i++) {
        draw_char5x7(r, txt[i], cursor, y, scale, col); // on dessine chaque caractère
        cursor += (5 + 1) * scale;                      // avance de 5 colonnes + 1 espace
    }
}


// Largeur en pixels d’un texte 5x7 pour un certain scale
static int text_width_5x7(const char *txt, int scale) {
    return (int)strlen(txt) * (5 + 1) * scale;
}


// Fonction qui gère tout l’affichage de la frame
static void afficher(void) {
    // On efface l’écran avec un fond noir complet
    SDL_SetRenderDrawColor(rendu, 0, 0, 0, 255);
    SDL_RenderClear(rendu);


    int offY = HAUTEUR_BANDEAU;                 // offset vertical pour la grille (sous le bandeau)
    int hauteur_jeu_px = HAUTEUR_ECRAN - HAUTEUR_BANDEAU; // hauteur de la zone de jeu


    // Bandeau supérieur (titre)
    SDL_Rect bandeau = { 0, 0, LARGEUR_ECRAN, HAUTEUR_BANDEAU };
    SDL_SetRenderDrawColor(rendu, 0, 0, 0, 255);
    SDL_RenderFillRect(rendu, &bandeau);


    // Titre "Tetris" centré
    const char *titre = "Tetris";
    int scaleTitre = 4;
    int titre_w = text_width_5x7(titre, scaleTitre); // largeur du texte
    int titre_x = (LARGEUR_ECRAN - titre_w) / 2;      // centre horizontal
    int titre_y = (HAUTEUR_BANDEAU - 7 * scaleTitre) / 2; // centré verticalement dans le bandeau
    SDL_Color titre_col = (SDL_Color){255, 255, 255, 255};
    draw_text5x7(rendu, titre, titre_x, titre_y, scaleTitre, titre_col);


    // Rectangles de la zone de jeu (gauche) et de la sidebar (droite)
    SDL_Rect zone_jeu  = {
        0, offY,
        LARGEUR_GRILLE * TAILLE_BLOC,
        hauteur_jeu_px
    };
    SDL_Rect zone_side = {
        LARGEUR_GRILLE * TAILLE_BLOC, offY,
        LARGEUR_ECRAN - LARGEUR_GRILLE * TAILLE_BLOC,
        hauteur_jeu_px
    };


    // Fond de la zone de jeu : gris foncé
    SDL_SetRenderDrawColor(rendu, 30, 30, 30, 255);
    SDL_RenderFillRect(rendu, &zone_jeu);


    // Fond de la sidebar : noir
    SDL_SetRenderDrawColor(rendu, 0, 0, 0, 255);
    SDL_RenderFillRect(rendu, &zone_side);


    // Ligne de grille : lignes fines sur la zone de jeu (pure déco)
    SDL_SetRenderDrawColor(rendu, 0, 0, 0, 255);
    for (int y = 0; y < HAUTEUR_GRILLE; y++) {
        for (int x = 0; x < LARGEUR_GRILLE; x++) {
            SDL_Rect r = {
                x * TAILLE_BLOC,
                y * TAILLE_BLOC + offY,
                TAILLE_BLOC,
                TAILLE_BLOC
            };
            SDL_RenderDrawRect(rendu, &r);
        }
    }


    // Dessin des blocs déjà posés dans la grille
    for (int y = 0; y < HAUTEUR_GRILLE; y++) {
        for (int x = 0; x < LARGEUR_GRILLE; x++) {
            uint8_t v = grille[y][x]; // valeur de la cellule
            if (v) {
                int type = (int)v - 1;             // v = type+1, on remet sur 0..6
                SDL_Color c = couleurs_pieces[type];
                SDL_SetRenderDrawColor(rendu, c.r, c.g, c.b, c.a);
                SDL_Rect r = {
                    x * TAILLE_BLOC,
                    y * TAILLE_BLOC + offY,
                    TAILLE_BLOC - 1,
                    TAILLE_BLOC - 1
                };
                SDL_RenderFillRect(rendu, &r);
            }
        }
    }


    // Dessin de la pièce courante (si on n’est pas en game over)
    if (!game_over) {
        const int (*forme)[4] = piece_courante.forme[piece_courante.rotation];
        SDL_SetRenderDrawColor(
            rendu,
            piece_courante.couleur.r,
            piece_courante.couleur.g,
            piece_courante.couleur.b,
            piece_courante.couleur.a
        );


        // On parcourt les 4x4 de la pièce et on dessine les blocs présents
        for (int by = 0; by < 4; by++) {
            for (int bx = 0; bx < 4; bx++) {
                if (forme[by][bx]) {
                    int gx = piece_courante.x + bx;
                    int gy = piece_courante.y + by;
                    if (gy < 0) continue;  // si au-dessus de la grille, on ne dessine pas encore
                    SDL_Rect r = {
                        gx * TAILLE_BLOC,
                        gy * TAILLE_BLOC + offY,
                        TAILLE_BLOC - 1,
                        TAILLE_BLOC - 1
                    };
                    SDL_RenderFillRect(rendu, &r);
                }
            }
        }
    }


    // Coordonnées de base de la sidebar
    int sidebar_x = LARGEUR_GRILLE * TAILLE_BLOC;
    int sidebar_w = LARGEUR_ECRAN - sidebar_x;


    // Zone pour le "next piece" : un carré 4x4 blocs à peu près centré
    int x0 = sidebar_x + (sidebar_w - 4 * TAILLE_BLOC) / 2;
    int y0 = offY + 1 * TAILLE_BLOC;


    // Cadre autour du next piece
    SDL_SetRenderDrawColor(rendu, 200, 200, 200, 255);
    SDL_Rect cadre = {
        x0 - 5,
        y0 - 5,
        4 * TAILLE_BLOC + 10,
        4 * TAILLE_BLOC + 10
    };
    SDL_RenderDrawRect(rendu, &cadre);


    // On récupère la forme de la prochaine pièce, rotation 0
    const int (*forme_next)[4] = formes[type_prochain][0];
    int minx, miny, maxx, maxy;
    shape_bounds_4x4(forme_next, &minx, &miny, &maxx, &maxy);


    int box_px   = 4 * TAILLE_BLOC;                        // taille du carré d’affichage
    int piece_w  = (maxx - minx + 1) * TAILLE_BLOC;        // largeur de la pièce
    int piece_h  = (maxy - miny + 1) * TAILLE_BLOC;        // hauteur de la pièce


    // On calcule où dessiner la pièce pour la centrer dans la boîte
    int draw_x = x0 + (box_px - piece_w) / 2 - minx * TAILLE_BLOC;
    int draw_y = y0 + (box_px - piece_h) / 2 - miny * TAILLE_BLOC;


    SDL_Color next_c = couleurs_pieces[type_prochain];
    SDL_SetRenderDrawColor(rendu, next_c.r, next_c.g, next_c.b, next_c.a);


    // Dessin de la prochaine pièce dans la boîte
    for (int by = 0; by < 4; by++) {
        for (int bx = 0; bx < 4; bx++) {
            if (forme_next[by][bx]) {
                SDL_Rect r = {
                    draw_x + bx * TAILLE_BLOC,
                    draw_y + by * TAILLE_BLOC,
                    TAILLE_BLOC - 1,
                    TAILLE_BLOC - 1
                };
                SDL_RenderFillRect(rendu, &r);
            }
        }
    }


    // --- Panels dans la sidebar (score / lignes / best puis commandes) ---


    int panel_x = sidebar_x + 5;                // un peu de marge à gauche
    int panel_w = sidebar_w - 10;               // marge à droite aussi


    int y_after_preview = y0 + 4 * TAILLE_BLOC + 1 * TAILLE_BLOC; // sous le next piece
    int gap_panels = 10;                        // petit espace entre les panels


    int score_panel_h    = 5 * TAILLE_BLOC;     // hauteur du panel score
    int commands_panel_h = 3 * TAILLE_BLOC;     // hauteur du panel commandes


    int score_panel_y    = y_after_preview;
    int commands_panel_y = score_panel_y + score_panel_h + gap_panels;


    SDL_Rect score_panel = { panel_x, score_panel_y, panel_w, score_panel_h };
    SDL_Rect commands_panel = { panel_x, commands_panel_y, panel_w, commands_panel_h };


    SDL_Color ui = (SDL_Color){220, 220, 230, 255}; // couleur de texte UI
    int pad = 10;                                   // padding interne


    // Panel SCORE + LIGNES + BEST + bouton reset
    SDL_SetRenderDrawColor(rendu, 15, 15, 18, 255);
    SDL_RenderFillRect(rendu, &score_panel);
    SDL_SetRenderDrawColor(rendu, 80, 80, 90, 255);
    SDL_RenderDrawRect(rendu, &score_panel);


    int tx = score_panel.x + pad;   // texte à l’intérieur du panel
    int ty = score_panel.y + pad;


    int seg_scale = 1;
    SDL_Color on  = (SDL_Color){ 80, 180, 255, 255}; // couleur segments allumés
    SDL_Color off = (SDL_Color){  8,  20,  35, 255}; // couleur segments éteints


    // Label SCORE:
    draw_text5x7(rendu, "SCORE:", tx, ty, 2, ui);
    ty += (7 + 3) * 2 + 6;  // on décale le y après ce texte


    // Score en 7 segments centré dans le panel
    draw_number_7seg_centered(
        rendu, score,
        score_panel.x, ty, score_panel.w,
        seg_scale, on, off
    );
    ty += digit_height_7seg(seg_scale) + 10; // on décale sous le chiffre


    // LIGNES: <valeur>
    const char *labL = "LIGNES:";
    draw_text5x7(rendu, labL, tx, ty, 1, ui);


    char buf_lignes[32];
    snprintf(buf_lignes, sizeof(buf_lignes), "%d", lignes_effacees);
    int x_valL = tx + text_width_5x7(labL, 1) + 10;
    draw_text5x7(rendu, buf_lignes, x_valL, ty, 1, ui);


    ty += (7 + 4); // on descend un peu


    // BEST: <valeur>
    const char *labB = "BEST:";
    draw_text5x7(rendu, labB, tx, ty, 1, ui);


    char buf_best[32];
    snprintf(buf_best, sizeof(buf_best), "%d", meilleur_score);
    int x_valB = tx + text_width_5x7(labB, 1) + 10;
    draw_text5x7(rendu, buf_best, x_valB, ty, 1, ui);


    // Bouton RESET BEST en bas du panel score
    int btn_h   = 22;
    btn_reset_best.x = score_panel.x + 10;
    btn_reset_best.w = score_panel.w - 20;
    btn_reset_best.h = btn_h;
    btn_reset_best.y = score_panel.y + score_panel.h - btn_h - 10;


    // Visuel du bouton : fond + contour
    SDL_SetRenderDrawColor(rendu, 40, 40, 50, 255);
    SDL_RenderFillRect(rendu, &btn_reset_best);
    SDL_SetRenderDrawColor(rendu, 120, 120, 140, 255);
    SDL_RenderDrawRect(rendu, &btn_reset_best);


    // Texte "RESET BEST" centré sur le bouton
    const char *btn_txt = "RESET BEST";
    int btn_scale = 1;
    int btn_txt_w = text_width_5x7(btn_txt, btn_scale);
    int btn_txt_x = btn_reset_best.x + (btn_reset_best.w - btn_txt_w) / 2;
    int btn_txt_y = btn_reset_best.y + (btn_reset_best.h - 7 * btn_scale) / 2;
    draw_text5x7(rendu, btn_txt, btn_txt_x, btn_txt_y, btn_scale, ui);


    // Panel COMMANDES : rappel des touches au joueur
    SDL_SetRenderDrawColor(rendu, 15, 15, 18, 255);
    SDL_RenderFillRect(rendu, &commands_panel);
    SDL_SetRenderDrawColor(rendu, 80, 80, 90, 255);
    SDL_RenderDrawRect(rendu, &commands_panel);


    int tx2 = commands_panel.x + pad;
    int ty2 = commands_panel.y + pad;


    int s = 1;                       // scale de la police
    int line = (7 + 3) * s;          // hauteur d’une ligne de texte


    draw_text5x7(rendu, "COMMANDES:",           tx2, ty2, s, ui); ty2 += line;
    draw_text5x7(rendu, "GAUCHE/DROITE: BOUGER",tx2, ty2, s, ui); ty2 += line;
    draw_text5x7(rendu, "BAS: DESCENDRE",       tx2, ty2, s, ui); ty2 += line;
    draw_text5x7(rendu, "HAUT: ROTATION",       tx2, ty2, s, ui); ty2 += line;
    draw_text5x7(rendu, "ESPACE: DROP",        tx2, ty2, s, ui);


    // Si la partie est en game over, on affiche un overlay sombre avec un message
    if (game_over) {
        SDL_SetRenderDrawColor(rendu, 0, 0, 0, 180);
        SDL_Rect ov = { 0, 0, LARGEUR_ECRAN, HAUTEUR_ECRAN };
        SDL_RenderFillRect(rendu, &ov);


        SDL_Color white = (SDL_Color){255, 255, 255, 255};


        const char *t1 = "PERDU";
        const char *t2 = "ESPACE: REPARTIR";
        const char *t3 = "ECHAP : QUITTER";


        int sc1 = 6, sc2 = 2, sc3 = 2;  // échelles différentes pour le titre et les sous-textes


        int y1 = offY + 5 * TAILLE_BLOC;
        int y2 = y1 + 7 * sc1 + 25;
        int y3 = y2 + 7 * sc2 + 10;


        // On centre chaque ligne horizontalement
        draw_text5x7(rendu, t1,
                     (LARGEUR_ECRAN - text_width_5x7(t1, sc1)) / 2,
                     y1, sc1, white);
        draw_text5x7(rendu, t2,
                     (LARGEUR_ECRAN - text_width_5x7(t2, sc2)) / 2,
                     y2, sc2, white);
        draw_text5x7(rendu, t3,
                     (LARGEUR_ECRAN - text_width_5x7(t3, sc3)) / 2,
                     y3, sc3, white);
    }


    // On envoie tout à l’écran
    SDL_RenderPresent(rendu);
}


// Point d’entrée du programme
int main(int argc, char *argv[]) {
    (void)argc; (void)argv;    // On ignore les arguments de la ligne de commande


    // Initialisation SDL + jeu, si ça échoue on quitte avec code d’erreur
    if (!initialiser_sdl_et_jeu())
        return 1;


    // Durée d’une frame en ms (pour viser les FPS définis)
    Uint32 delai_frame = 1000 / FPS;
    // Intervalle de chute automatique de la pièce (en ms)
    Uint32 intervalle_chute = 500;
    // Prochaine fois où la pièce doit tomber automatiquement
    Uint32 prochaine_chute = SDL_GetTicks() + intervalle_chute;


    SDL_Event evenement;       // structure pour récupérer les événements SDL
    while (!partie_terminee) { // boucle principale du jeu tant qu’on n’a pas décidé de quitter
        Uint32 debut_frame = SDL_GetTicks(); // timestamp du début de frame


        // Boucle de traitement des événements (clavier, souris, fermer la fenêtre…)
        while (SDL_PollEvent(&evenement)) {
            if (evenement.type == SDL_QUIT) {
                // L’utilisateur a fermé la fenêtre
                partie_terminee = true;


            } else if (evenement.type == SDL_MOUSEBUTTONDOWN) {
                // Un bouton de la souris a été cliqué


                if (evenement.button.button == SDL_BUTTON_LEFT) {
                    // On ne s’intéresse qu’au clic gauche
                    SDL_Point p = { evenement.button.x, evenement.button.y }; // coordonnées du clic
                    // On teste si le clic est à l’intérieur du bouton reset
                    // SDL_PointInRect renvoie true si p est dans le SDL_Rect [web:6]
                    if (SDL_PointInRect(&p, &btn_reset_best)) {
                        // Si oui, on remet le highscore à zéro
                        reset_highscore();
                    }
                }


            } else if (evenement.type == SDL_KEYDOWN) {
                // Une touche du clavier vient d’être pressée


                if (game_over) {
                    // Si on est en game over, les touches ont un comportement spécial
                    if (evenement.key.keysym.sym == SDLK_ESCAPE) {
                        // Echap : quitter
                        partie_terminee = true;
                    } else if (evenement.key.keysym.sym == SDLK_SPACE) {
                        // Espace : relancer une partie
                        reset_game();
                        prochaine_chute = SDL_GetTicks() + intervalle_chute;
                    }
                    continue; // on ne traite pas les autres touches dans ce cas
                }


                // Cas normal (pas en game over) : contrôles de Tetris
                switch (evenement.key.keysym.sym) {
                case SDLK_ESCAPE:
                    // Echap : quitter le jeu
                    partie_terminee = true;
                    break;
                case SDLK_LEFT:
                    // Flèche gauche : essayer de déplacer la pièce à gauche
                    if (!collision(piece_courante.x - 1,
                                   piece_courante.y,
                                   piece_courante.rotation))
                        piece_courante.x--;
                    break;
                case SDLK_RIGHT:
                    // Flèche droite : déplacer à droite si possible
                    if (!collision(piece_courante.x + 1,
                                   piece_courante.y,
                                   piece_courante.rotation))
                        piece_courante.x++;
                    break;
                case SDLK_DOWN:
                    // Flèche bas : descente douce (une case vers le bas)
                    if (!collision(piece_courante.x,
                                   piece_courante.y + 1,
                                   piece_courante.rotation))
                        piece_courante.y++;
                    break;
                case SDLK_UP:
                    // Flèche haut : rotation (sens horaire)
                    (void)tenter_rotation_avec_kicks(+1);
                    break;
                case SDLK_SPACE:
                    // Espace : hard drop, on fait tomber la pièce jusqu’à ce qu’elle touche quelque chose
                    while (!collision(piece_courante.x,
                                      piece_courante.y + 1,
                                      piece_courante.rotation))
                        piece_courante.y++;
                    break;
                }
            }
        }


        // Logique de chute automatique (si pas en game over)
        if (!game_over) {
            Uint32 maintenant = SDL_GetTicks();
            if (maintenant >= prochaine_chute) {
                // On programme la prochaine chute
                prochaine_chute = maintenant + intervalle_chute;
                // Si on peut descendre d’une ligne sans collision, on le fait
                if (!collision(piece_courante.x,
                               piece_courante.y + 1,
                               piece_courante.rotation))
                {
                    piece_courante.y++;
                } else {
                    // Sinon, on pose la pièce
                    poser_piece();
                    int c = effacer_lignes();    // on efface les lignes complètes
                    mettre_a_jour_score(c);      // et on met à jour le score


                    // On fait apparaître une nouvelle pièce
                    initialiser_piece();
                    // Si cette nouvelle pièce est déjà en collision, la grille est pleine => game over
                    if (collision(piece_courante.x,
                                  piece_courante.y,
                                  piece_courante.rotation))
                    {
                        game_over = true;
                        // On met à jour le highscore si on a fait un meilleur score
                        maj_highscore_si_battu();
                    }
                }
            }
        }


        // On dessine tout
        afficher();


        // On limite la vitesse de la boucle pour respecter le FPS cible
        Uint32 temps_frame = SDL_GetTicks() - debut_frame;
        if (temps_frame < delai_frame)
            SDL_Delay(delai_frame - temps_frame);
    }


    // Nettoyage SDL avant de quitter
    SDL_DestroyRenderer(rendu);
    SDL_DestroyWindow(fenetre);
    SDL_Quit();
    return 0;
}





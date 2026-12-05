/*
 * arena.c - Arena de Défis Algorithmiques
 * Mini-plateforme interactive en ligne de commande (style LeetCode).
 * Notions utilisées : pointeurs, pointeurs de pointeurs, malloc/realloc/free,
 * liste chaînée, pile (LIFO) et file (FIFO).
 *
 * Interface : couleurs ANSI + animations (glitch, machine à écrire, robot animé).
 * Options : --sans-couleur  --sans-animation  --force (même si la sortie n'est pas un terminal)
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

#define LARGEUR 64
#define TAILLE_TAMPON 256
#define NB_DEFIS 4
#define FICHIER_SCORES "scores.txt"
#define FICHIER_UTILISATEURS "utilisateurs.txt"
#define LONGUEUR_NOM 16
#define NB_SCORES_AFFICHES 10

#define STATUT_NON_TENTE 0
#define STATUT_ECHEC 1
#define STATUT_RESOLU 2

#define LONGUEUR_CODE 4
#define ESSAIS_MAX 10
#define TENTATIVES_ROBOT 3
#define TAILLE_TABLEAU 8
#define ECHANGES_MAX 10
#define LIGNES_BANNIERE 6
#define LIGNES_TABLEAU 7

/* ===================== Codes couleurs ANSI ===================== */

#define RAZ "\033[0m"
#define GRAS "\033[1m"
#define ROUGE "\033[91m"
#define VERT "\033[92m"
#define JAUNE "\033[93m"
#define BLEU "\033[94m"
#define MAGENTA "\033[95m"
#define CYAN "\033[96m"
#define BLANC "\033[97m"
#define GRIS "\033[90m"
#define ORANGE "\033[38;5;208m"
#define ROUGE_GRAS "\033[1;91m"
#define VERT_GRAS "\033[1;92m"
#define JAUNE_GRAS "\033[1;93m"
#define CYAN_GRAS "\033[1;96m"
#define MAGENTA_GRAS "\033[1;95m"

/* Réglages d'affichage (variables globales simples) */
int g_couleurs = 1;
int g_animations = 1;

/* ===================== Structures ===================== */

typedef struct Defi {
    int numero;
    char *titre;
    int pointsMax;
    int statut;
    int tentatives;
} Defi;

/* Historique des actions : pile LIFO (la plus récente en tête) */
typedef struct NoeudAction {
    char *texte;
    struct NoeudAction *suivant;
} NoeudAction;

/* Liste chaînée des scores, triée par points décroissants */
typedef struct NoeudScore {
    char *joueur;
    int defi;
    int points;
    struct NoeudScore *suivant;
} NoeudScore;

/* Profil d'un joueur sauvegardé dans utilisateurs.txt.
 * La liste est triée par total de points décroissant (= le classement). */
typedef struct Utilisateur {
    char *nom;
    int *statuts;     /* un statut par défi (tableau alloué) */
    int *meilleurs;   /* meilleur score par défi (tableau alloué) */
    int parties;
    struct Utilisateur *suivant;
} Utilisateur;

typedef struct Plateforme {
    char *joueur;
    Defi *defis;
    int nbDefis;
    int scoreSession;
    NoeudScore *scores;
    NoeudAction *historique;
    Utilisateur *utilisateurs;
    Utilisateur *actuel;
} Plateforme;

/* Défi 1 : nombres disponibles (liste chaînée) et étapes (pile) */
typedef struct NoeudNombre {
    int valeur;
    struct NoeudNombre *suivant;
} NoeudNombre;

typedef struct EtapeCalcul {
    int a;
    char op;
    int b;
    int resultat;
    struct EtapeCalcul *suivant;
} EtapeCalcul;

/* Défi 2 : historique des essais (liste chaînée) */
typedef struct NoeudEssai {
    int numero;
    int *proposition;
    int bienPlaces;
    int malPlaces;
    struct NoeudEssai *suivant;
} NoeudEssai;

/* Défi 3 : grille dynamique et file de mouvements */
typedef struct Grille {
    char **cases;
    int lignes;
    int colonnes;
} Grille;

typedef struct NoeudMouvement {
    char direction;
    struct NoeudMouvement *suivant;
} NoeudMouvement;

typedef struct FileMouvements {
    NoeudMouvement *tete;
    NoeudMouvement *queue;
    int taille;
} FileMouvements;

/* ===================== Données des défis ===================== */

const int TIRAGES[3][6] = {
    {2, 3, 5, 7, 10, 25},
    {1, 4, 6, 8, 50, 75},
    {3, 6, 9, 10, 25, 100}
};
const int CIBLES[3] = {133, 250, 306};
const char *SOLUTIONS[3] = {
    "25*5=125, 125+10=135, 135-2=133",
    "75*4=300, 300-50=250",
    "100*3=300, 300+6=306"
};

const char *MODELE_ROBOT[7] = {
    "S..#...",
    ".#.#.#.",
    ".#...#.",
    ".####..",
    "......#",
    ".####.#",
    "......E"
};

/* Décor de l'interface */
const char *BANNIERE[LIGNES_BANNIERE] = {
    " █████╗ ██████╗ ███████╗███╗   ██╗ █████╗ ",
    "██╔══██╗██╔══██╗██╔════╝████╗  ██║██╔══██╗",
    "███████║██████╔╝█████╗  ██╔██╗ ██║███████║",
    "██╔══██║██╔══██╗██╔══╝  ██║╚██╗██║██╔══██║",
    "██║  ██║██║  ██║███████╗██║ ╚████║██║  ██║",
    "╚═╝  ╚═╝╚═╝  ╚═╝╚══════╝╚═╝  ╚═══╝╚═╝  ╚═╝"
};
const char *DEGRADE[LIGNES_BANNIERE] = {
    "\033[38;5;51m", "\033[38;5;45m", "\033[38;5;39m",
    "\033[38;5;33m", "\033[38;5;99m", "\033[38;5;129m"
};
const char *GLYPHES[11] = {"▓", "▒", "░", "#", "%", "@", "$", "&", "/", "\\", "█"};
const char *COULEURS_GLITCH[5] = {ROUGE, CYAN, MAGENTA, VERT, BLANC};
const char *ARC_EN_CIEL[6] = {ROUGE, ORANGE, JAUNE, VERT, CYAN, MAGENTA};

/* ===================== Terminal : couleurs, curseur, pauses ===================== */

/* Retourne le code couleur, ou une chaîne vide si les couleurs sont coupées */
const char *coul(const char *code)
{
    if (g_couleurs == 1) {
        return code;
    }
    return "";
}

void attendre_ms(int ms)
{
    if (g_animations == 0) {
        return;
    }
    fflush(stdout);
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec duree;
    duree.tv_sec = ms / 1000;
    duree.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&duree, NULL);
#endif
}

void effacer_ecran(void)
{
    if (g_animations == 1) {
        printf("\033[H\033[2J");
    }
}

void curseur_haut(int n)
{
    if (g_animations == 1) {
        printf("\033[%dA\r", n);
    }
}

void effacer_fin_ligne(void)
{
    if (g_animations == 1) {
        printf("\033[K");
    }
}

void preparer_terminal(int argc, char *argv[])
{
    int i;
    int force = 0;
    int terminal;
#ifdef _WIN32
    HANDLE sortie = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;

    SetConsoleOutputCP(65001);
    if (GetConsoleMode(sortie, &mode)) {
        SetConsoleMode(sortie, mode | 0x0004);
    }
    terminal = _isatty(_fileno(stdout));
#else
    terminal = isatty(STDOUT_FILENO);
#endif
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--force") == 0) {
            force = 1;
        }
    }
    g_couleurs = (terminal || force);
    g_animations = (terminal || force);
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--sans-couleur") == 0) {
            g_couleurs = 0;
        } else if (strcmp(argv[i], "--sans-animation") == 0) {
            g_animations = 0;
        }
    }
    if (getenv("NO_COLOR") != NULL) {
        g_couleurs = 0;
    }
}

/* ===================== Utilitaires ===================== */

void *reserver(size_t taille)
{
    void *zone = malloc(taille);
    if (zone == NULL) {
        printf("Erreur : mémoire insuffisante.\n");
        exit(EXIT_FAILURE);
    }
    return zone;
}

char *copier_chaine(const char *source)
{
    char *copie = reserver(strlen(source) + 1);
    strcpy(copie, source);
    return copie;
}

char *nouveau_tampon(void)
{
    return reserver(TAILLE_TAMPON);
}

int absolu(int n)
{
    if (n < 0) {
        return -n;
    }
    return n;
}

/* Nombre d'octets d'un caractère UTF-8 */
int octets_caractere(const char *p)
{
    unsigned char c = (unsigned char)*p;

    if (c < 0x80) {
        return 1;
    }
    if ((c & 0xE0) == 0xC0) {
        return 2;
    }
    if ((c & 0xF0) == 0xE0) {
        return 3;
    }
    return 4;
}

/* Nombre de caractères affichés (les lettres accentuées UTF-8 comptent pour 1) */
int longueur_affichee(const char *texte)
{
    int n = 0;
    while (*texte != '\0') {
        if (((unsigned char)*texte & 0xC0) != 0x80) {
            n++;
        }
        texte++;
    }
    return n;
}

/* Lit une ligne au clavier. Retourne 0 si la fin de l'entrée est atteinte. */
int lire_ligne(char *tampon, int taille)
{
    int longueur;
    int c;

    fflush(stdout);
    if (fgets(tampon, taille, stdin) == NULL) {
        tampon[0] = '\0';
        return 0;
    }
    longueur = (int)strlen(tampon);
    if (longueur > 0 && tampon[longueur - 1] == '\n') {
        tampon[longueur - 1] = '\0';
    } else {
        while ((c = getchar()) != '\n' && c != EOF) {
        }
    }
    return 1;
}

void pause_entree(void)
{
    char *tampon = nouveau_tampon();
    printf("\n%sAppuyez sur Entrée pour continuer...%s", coul(GRIS), coul(RAZ));
    lire_ligne(tampon, TAILLE_TAMPON);
    free(tampon);
}

/* ===================== Effets visuels ===================== */

/* Affiche un texte en remplaçant au hasard des caractères par des symboles (glitch) */
void imprimer_glitch(const char *texte, int intensite, const char *couleurBase)
{
    const char *p = texte;
    int n;

    printf("%s", coul(couleurBase));
    while (*p != '\0') {
        n = octets_caractere(p);
        if (*p != ' ' && rand() % 100 < intensite) {
            printf("%s%s%s", coul(COULEURS_GLITCH[rand() % 5]), GLYPHES[rand() % 11], coul(couleurBase));
        } else {
            fwrite(p, 1, (size_t)n, stdout);
        }
        p += n;
    }
    printf("%s", coul(RAZ));
}

/* Chaque caractère reçoit une couleur différente qui "tourne" avec le décalage */
void imprimer_arc_en_ciel(const char *texte, int decalage)
{
    const char *p = texte;
    int n;
    int i = 0;

    while (*p != '\0') {
        n = octets_caractere(p);
        printf("%s", coul(ARC_EN_CIEL[(i + decalage) % 6]));
        fwrite(p, 1, (size_t)n, stdout);
        p += n;
        i++;
    }
    printf("%s", coul(RAZ));
}

/* Effet machine à écrire */
void ecrire_lentement(const char *texte, const char *couleur, int ms)
{
    const char *p = texte;
    int n;

    printf("%s", coul(couleur));
    while (*p != '\0') {
        n = octets_caractere(p);
        fwrite(p, 1, (size_t)n, stdout);
        p += n;
        attendre_ms(ms);
    }
    printf("%s\n", coul(RAZ));
}

/* Grande bannière avec effet de glitch qui se stabilise */
void afficher_banniere(void)
{
    int i, k, frame, decalage, intensite;
    int nbFrames = 1;

    if (g_animations == 1) {
        nbFrames = 16;
    }
    printf("\n");
    for (frame = 0; frame < nbFrames; frame++) {
        intensite = 0;
        if (frame < nbFrames - 1) {
            intensite = 50 - frame * 3;
        }
        for (i = 0; i < LIGNES_BANNIERE; i++) {
            decalage = 0;
            if (intensite > 0 && rand() % 3 == 0) {
                decalage = 1 + rand() % 4;
            }
            printf("  ");
            for (k = 0; k < decalage; k++) {
                putchar(' ');
            }
            if (intensite > 0 && rand() % 2 == 0) {
                imprimer_glitch(BANNIERE[i], intensite, DEGRADE[i]);
            } else {
                printf("%s%s%s", coul(DEGRADE[i]), BANNIERE[i], coul(RAZ));
            }
            effacer_fin_ligne();
            printf("\n");
        }
        if (frame < nbFrames - 1) {
            attendre_ms(70);
            curseur_haut(LIGNES_BANNIERE);
        }
    }
}

/* Barre de chargement animée */
void afficher_chargement(const char *texte)
{
    int i, j;

    if (g_animations == 0) {
        return;
    }
    for (i = 0; i <= 24; i++) {
        printf("\r  %s%s%s [", coul(GRIS), texte, coul(RAZ));
        printf("%s", coul(CYAN));
        for (j = 0; j < i; j++) {
            printf("█");
        }
        printf("%s%s", coul(GRIS), "");
        for (j = i; j < 24; j++) {
            printf("░");
        }
        printf("%s] %3d%%", coul(RAZ), i * 100 / 24);
        attendre_ms(35);
    }
    printf("\n");
}

/* Animation de victoire : arc-en-ciel et points qui montent */
void animer_victoire(int points)
{
    int frame;
    int total = 18;

    printf("\n");
    if (g_animations == 0) {
        printf(">>> RÉSOLU ! +%d points\n", points);
        return;
    }
    for (frame = 0; frame < total; frame++) {
        printf("\r  ");
        imprimer_arc_en_ciel("★ ★ ★  R É S O L U  ★ ★ ★", frame);
        printf("   %s+%d pts%s", coul(VERT_GRAS), points * (frame + 1) / total, coul(RAZ));
        effacer_fin_ligne();
        attendre_ms(65);
    }
    printf("\n");
}

/* Animation d'échec : texte rouge qui tremble et se brouille */
void animer_echec(void)
{
    int frame, k, decalage;

    printf("\n");
    if (g_animations == 0) {
        printf(">>> ÉCHEC\n");
        return;
    }
    for (frame = 0; frame < 12; frame++) {
        decalage = rand() % 6;
        printf("\r  ");
        for (k = 0; k < decalage; k++) {
            putchar(' ');
        }
        imprimer_glitch("✖ É C H E C ✖", 70 - frame * 6, ROUGE_GRAS);
        effacer_fin_ligne();
        attendre_ms(70);
    }
    printf("\r  %s✖ É C H E C ✖%s", coul(ROUGE_GRAS), coul(RAZ));
    effacer_fin_ligne();
    printf("\n");
}

/* Défilement façon machine à sous pour révéler la cible */
void animer_cible(int cible)
{
    int i;

    if (g_animations == 1) {
        for (i = 0; i < 14; i++) {
            printf("\r  %sCIBLE : %3d%s", coul(GRIS), 100 + rand() % 900, coul(RAZ));
            attendre_ms(45 + i * 8);
        }
        printf("\r");
    }
    printf("  %sCIBLE : %d%s", coul(JAUNE_GRAS), cible, coul(RAZ));
    effacer_fin_ligne();
    printf("\n");
}

/* ===================== Cadres du terminal ===================== */

void afficher_ligne(char symbole)
{
    int i;

    printf("%s+", coul(CYAN));
    for (i = 0; i < LARGEUR - 2; i++) {
        putchar(symbole);
    }
    printf("+%s\n", coul(RAZ));
}

/* Ligne de cadre : bordures cyan, texte dans la couleur demandée */
void afficher_texte_c(const char *texte, const char *couleur)
{
    int i;
    int reste = LARGEUR - 4 - longueur_affichee(texte);

    printf("%s|%s %s%s%s", coul(CYAN), coul(RAZ), coul(couleur), texte, coul(RAZ));
    for (i = 0; i < reste; i++) {
        putchar(' ');
    }
    printf(" %s|%s\n", coul(CYAN), coul(RAZ));
}

void afficher_texte(const char *texte)
{
    afficher_texte_c(texte, BLANC);
}

/* Titre encadré avec un court effet de glitch */
void afficher_titre(const char *titre)
{
    int i, k;
    int reste = LARGEUR - 4 - longueur_affichee(titre);

    printf("\n");
    afficher_ligne('=');
    if (g_animations == 1) {
        for (i = 0; i < 4; i++) {
            printf("%s|%s ", coul(CYAN), coul(RAZ));
            imprimer_glitch(titre, 50 - i * 14, JAUNE_GRAS);
            for (k = 0; k < reste; k++) {
                putchar(' ');
            }
            printf(" %s|%s\r", coul(CYAN), coul(RAZ));
            attendre_ms(70);
        }
    }
    afficher_texte_c(titre, JAUNE_GRAS);
    afficher_ligne('=');
}

const char *texte_statut(int statut)
{
    switch (statut) {
        case STATUT_RESOLU:
            return "Résolu";
        case STATUT_ECHEC:
            return "Échec";
        default:
            return "Non tenté";
    }
}

const char *couleur_statut(int statut)
{
    switch (statut) {
        case STATUT_RESOLU:
            return VERT_GRAS;
        case STATUT_ECHEC:
            return ROUGE_GRAS;
        default:
            return GRIS;
    }
}

/* ===================== Historique (pile) ===================== */

void empiler_action(Plateforme *p, const char *texte)
{
    NoeudAction *nouveau = reserver(sizeof(NoeudAction));
    nouveau->texte = copier_chaine(texte);
    nouveau->suivant = p->historique;
    p->historique = nouveau;
}

void liberer_historique(NoeudAction **tete)
{
    NoeudAction *courant = *tete;
    NoeudAction *suivant;

    while (courant != NULL) {
        suivant = courant->suivant;
        free(courant->texte);
        free(courant);
        courant = suivant;
    }
    *tete = NULL;
}

void afficher_historique(Plateforme *p)
{
    NoeudAction *courant = p->historique;
    int numero = 0;
    char *ligne = nouveau_tampon();
    const char *couleur;

    afficher_titre("HISTORIQUE DES ACTIONS (récent -> ancien)");
    if (courant == NULL) {
        afficher_texte_c("Aucune action enregistrée pour le moment.", GRIS);
    }
    while (courant != NULL) {
        numero++;
        snprintf(ligne, TAILLE_TAMPON, "%2d. %s", numero, courant->texte);
        couleur = BLANC;
        if (strstr(courant->texte, "RÉSOLU") != NULL) {
            couleur = VERT;
        } else if (strstr(courant->texte, "ÉCHEC") != NULL) {
            couleur = ROUGE;
        }
        afficher_texte_c(ligne, couleur);
        courant = courant->suivant;
    }
    afficher_ligne('=');
    free(ligne);
}

/* ===================== Scores (liste chaînée triée) ===================== */

/* tete est un pointeur vers le pointeur de tête : la tête peut changer */
void inserer_score(NoeudScore **tete, const char *joueur, int defi, int points)
{
    NoeudScore *nouveau = reserver(sizeof(NoeudScore));
    NoeudScore **courant = tete;

    nouveau->joueur = copier_chaine(joueur);
    nouveau->defi = defi;
    nouveau->points = points;
    while (*courant != NULL && (*courant)->points >= points) {
        courant = &(*courant)->suivant;
    }
    nouveau->suivant = *courant;
    *courant = nouveau;
}

void liberer_scores(NoeudScore **tete)
{
    NoeudScore *courant = *tete;
    NoeudScore *suivant;

    while (courant != NULL) {
        suivant = courant->suivant;
        free(courant->joueur);
        free(courant);
        courant = suivant;
    }
    *tete = NULL;
}

/* ===================== Utilisateurs (liste chaînée triée) ===================== */

/* Compare deux noms sans tenir compte des majuscules */
int noms_egaux(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

int total_utilisateur(Utilisateur *u)
{
    int i;
    int total = 0;

    for (i = 0; i < NB_DEFIS; i++) {
        total = total + *(u->meilleurs + i);
    }
    return total;
}

int resolus_utilisateur(Utilisateur *u)
{
    int i;
    int total = 0;

    for (i = 0; i < NB_DEFIS; i++) {
        if (*(u->statuts + i) == STATUT_RESOLU) {
            total++;
        }
    }
    return total;
}

Utilisateur *chercher_utilisateur(Utilisateur *tete, const char *nom)
{
    Utilisateur *courant = tete;

    while (courant != NULL) {
        if (noms_egaux(courant->nom, nom) == 1) {
            return courant;
        }
        courant = courant->suivant;
    }
    return NULL;
}

Utilisateur *nouvel_utilisateur(const char *nom)
{
    Utilisateur *u = reserver(sizeof(Utilisateur));
    int i;

    u->nom = copier_chaine(nom);
    u->statuts = reserver(NB_DEFIS * sizeof(int));
    u->meilleurs = reserver(NB_DEFIS * sizeof(int));
    for (i = 0; i < NB_DEFIS; i++) {
        *(u->statuts + i) = STATUT_NON_TENTE;
        *(u->meilleurs + i) = 0;
    }
    u->parties = 0;
    u->suivant = NULL;
    return u;
}

/* Insère le profil à sa place : total décroissant (à égalité, après les autres) */
void inserer_utilisateur_trie(Utilisateur **tete, Utilisateur *nouveau)
{
    Utilisateur **courant = tete;
    int total = total_utilisateur(nouveau);

    while (*courant != NULL && total_utilisateur(*courant) >= total) {
        courant = &(*courant)->suivant;
    }
    nouveau->suivant = *courant;
    *courant = nouveau;
}

/* Retire le profil de la liste sans le libérer */
void detacher_utilisateur(Utilisateur **tete, Utilisateur *cible)
{
    Utilisateur **courant = tete;

    while (*courant != NULL && *courant != cible) {
        courant = &(*courant)->suivant;
    }
    if (*courant != NULL) {
        *courant = cible->suivant;
        cible->suivant = NULL;
    }
}

/* Retourne le rang (1 = premier) d'un profil dans la liste */
int rang_utilisateur(Utilisateur *tete, Utilisateur *cible)
{
    int rang = 1;

    while (tete != NULL && tete != cible) {
        rang++;
        tete = tete->suivant;
    }
    return rang;
}

int compter_utilisateurs(Utilisateur *tete)
{
    int n = 0;

    while (tete != NULL) {
        n++;
        tete = tete->suivant;
    }
    return n;
}

void liberer_utilisateurs(Utilisateur **tete)
{
    Utilisateur *courant = *tete;
    Utilisateur *suivant;

    while (courant != NULL) {
        suivant = courant->suivant;
        free(courant->nom);
        free(courant->statuts);
        free(courant->meilleurs);
        free(courant);
        courant = suivant;
    }
    *tete = NULL;
}

/* Format d'une ligne : nom;parties;statut1;meilleur1;statut2;meilleur2;... */
void charger_utilisateurs(Plateforme *p)
{
    FILE *fichier = fopen(FICHIER_UTILISATEURS, "r");
    char *ligne;
    char *nom;
    int *v;
    int i;
    Utilisateur *u;

    if (fichier == NULL) {
        return;
    }
    ligne = nouveau_tampon();
    nom = nouveau_tampon();
    v = reserver(9 * sizeof(int));
    while (fgets(ligne, TAILLE_TAMPON, fichier) != NULL) {
        if (sscanf(ligne, "%255[^;];%d;%d;%d;%d;%d;%d;%d;%d;%d", nom, v, v + 1, v + 2,
                   v + 3, v + 4, v + 5, v + 6, v + 7, v + 8) == 10
            && chercher_utilisateur(p->utilisateurs, nom) == NULL) {
            u = nouvel_utilisateur(nom);
            u->parties = *v;
            for (i = 0; i < NB_DEFIS; i++) {
                *(u->statuts + i) = *(v + 1 + 2 * i);
                *(u->meilleurs + i) = *(v + 2 + 2 * i);
            }
            inserer_utilisateur_trie(&p->utilisateurs, u);
        }
    }
    free(v);
    free(nom);
    free(ligne);
    fclose(fichier);
}

void sauvegarder_utilisateurs(Utilisateur *tete)
{
    FILE *fichier = fopen(FICHIER_UTILISATEURS, "w");
    Utilisateur *courant = tete;
    int i;

    if (fichier == NULL) {
        printf("%sImpossible d'écrire le fichier %s.%s\n", coul(ROUGE), FICHIER_UTILISATEURS, coul(RAZ));
        return;
    }
    while (courant != NULL) {
        fprintf(fichier, "%s;%d", courant->nom, courant->parties);
        for (i = 0; i < NB_DEFIS; i++) {
            fprintf(fichier, ";%d;%d", *(courant->statuts + i), *(courant->meilleurs + i));
        }
        fprintf(fichier, "\n");
        courant = courant->suivant;
    }
    fclose(fichier);
}

/* Connecte le joueur : retrouve son profil ou en crée un, restaure ses statuts */
void connecter_utilisateur(Plateforme *p)
{
    Utilisateur *u = chercher_utilisateur(p->utilisateurs, p->joueur);
    int i;

    if (u == NULL) {
        u = nouvel_utilisateur(p->joueur);
        inserer_utilisateur_trie(&p->utilisateurs, u);
        sauvegarder_utilisateurs(p->utilisateurs);
        printf("\n%sNouveau profil créé pour %s. Bonne chance !%s\n", coul(VERT_GRAS), u->nom, coul(RAZ));
    } else {
        printf("\n%sBon retour %s ! Total : %d pts, %d/%d défis résolus, rang n°%d.%s\n",
               coul(VERT_GRAS), u->nom, total_utilisateur(u), resolus_utilisateur(u), NB_DEFIS,
               rang_utilisateur(p->utilisateurs, u), coul(RAZ));
        free(p->joueur);
        p->joueur = copier_chaine(u->nom);
    }
    p->actuel = u;
    for (i = 0; i < p->nbDefis; i++) {
        (p->defis + i)->statut = *(u->statuts + i);
    }
}

/* Enregistre le résultat d'un défi dans le profil, reclasse et sauvegarde */
void mettre_a_jour_utilisateur(Plateforme *p, Defi *d, int reussi, int points)
{
    Utilisateur *u = p->actuel;
    int indice = d->numero - 1;

    if (u == NULL) {
        return;
    }
    u->parties++;
    if (reussi == 1) {
        *(u->statuts + indice) = STATUT_RESOLU;
        if (points > *(u->meilleurs + indice)) {
            if (*(u->meilleurs + indice) > 0) {
                printf("  %sNouveau record personnel : %d pts (avant : %d) !%s\n", coul(JAUNE_GRAS),
                       points, *(u->meilleurs + indice), coul(RAZ));
            }
            *(u->meilleurs + indice) = points;
        }
    } else if (*(u->statuts + indice) != STATUT_RESOLU) {
        *(u->statuts + indice) = STATUT_ECHEC;
    }
    detacher_utilisateur(&p->utilisateurs, u);
    inserer_utilisateur_trie(&p->utilisateurs, u);
    sauvegarder_utilisateurs(p->utilisateurs);
    printf("  %sClassement général : n°%d sur %d joueur(s)  (total : %d pts)%s\n", coul(CYAN_GRAS),
           rang_utilisateur(p->utilisateurs, u), compter_utilisateurs(p->utilisateurs),
           total_utilisateur(u), coul(RAZ));
}

void charger_scores(Plateforme *p)
{
    FILE *fichier = fopen(FICHIER_SCORES, "r");
    char *ligne;
    char *nom;
    int defi;
    int points;

    if (fichier == NULL) {
        return;
    }
    ligne = nouveau_tampon();
    nom = nouveau_tampon();
    while (fgets(ligne, TAILLE_TAMPON, fichier) != NULL) {
        if (sscanf(ligne, "%255[^;];%d;%d", nom, &defi, &points) == 3) {
            inserer_score(&p->scores, nom, defi, points);
        }
    }
    free(nom);
    free(ligne);
    fclose(fichier);
}

void sauvegarder_scores(Plateforme *p)
{
    FILE *fichier = fopen(FICHIER_SCORES, "w");
    NoeudScore *courant = p->scores;
    int compteur = 0;

    if (fichier == NULL) {
        printf("%sImpossible d'écrire le fichier %s.%s\n", coul(ROUGE), FICHIER_SCORES, coul(RAZ));
        return;
    }
    while (courant != NULL && compteur < NB_SCORES_AFFICHES * 2) {
        fprintf(fichier, "%s;%d;%d\n", courant->joueur, courant->defi, courant->points);
        courant = courant->suivant;
        compteur++;
    }
    fclose(fichier);
}

void afficher_classement(Plateforme *p)
{
    NoeudScore *courant = p->scores;
    Utilisateur *joueur = p->utilisateurs;
    int rang = 0;
    char *ligne = nouveau_tampon();
    const char *couleur;

    afficher_titre("CLASSEMENT GÉNÉRAL DES JOUEURS");
    if (joueur == NULL) {
        afficher_texte_c("Aucun joueur enregistré. Résolvez un défi !", GRIS);
    }
    while (joueur != NULL && rang < NB_SCORES_AFFICHES) {
        rang++;
        snprintf(ligne, TAILLE_TAMPON, "%2d. %-*s %d/%d défis  %4d pts%s", rang,
                 LONGUEUR_NOM + (int)strlen(joueur->nom) - longueur_affichee(joueur->nom), joueur->nom,
                 resolus_utilisateur(joueur), NB_DEFIS, total_utilisateur(joueur),
                 joueur == p->actuel ? "  <- vous" : "");
        if (rang == 1) {
            couleur = JAUNE_GRAS;
        } else if (rang == 2) {
            couleur = BLANC;
        } else if (rang == 3) {
            couleur = ORANGE;
        } else {
            couleur = GRIS;
        }
        if (joueur == p->actuel) {
            couleur = VERT_GRAS;
        }
        afficher_texte_c(ligne, couleur);
        attendre_ms(60);
        joueur = joueur->suivant;
    }
    afficher_ligne('-');
    afficher_texte_c("Meilleurs scores individuels", CYAN_GRAS);
    rang = 0;
    if (courant == NULL) {
        afficher_texte_c("Aucun score enregistré.", GRIS);
    }
    while (courant != NULL && rang < 5) {
        rang++;
        snprintf(ligne, TAILLE_TAMPON, "%d. %-*s Défi %d   %3d pts", rang,
                 LONGUEUR_NOM + (int)strlen(courant->joueur) - longueur_affichee(courant->joueur),
                 courant->joueur, courant->defi, courant->points);
        afficher_texte_c(ligne, GRIS);
        courant = courant->suivant;
    }
    afficher_ligne('-');
    snprintf(ligne, TAILLE_TAMPON, "Votre total pour cette session : %d pts", p->scoreSession);
    afficher_texte_c(ligne, VERT_GRAS);
    afficher_ligne('=');
    free(ligne);
}

/* Fin d'un défi : met à jour statut, score, historique */
void terminer_defi(Plateforme *p, Defi *d, int reussi, int points, const char *detail)
{
    char *message = nouveau_tampon();

    if (reussi == 1) {
        d->statut = STATUT_RESOLU;
        inserer_score(&p->scores, p->joueur, d->numero, points);
        p->scoreSession = p->scoreSession + points;
        sauvegarder_scores(p);
        animer_victoire(points);
        printf("  %s%s%s\n", coul(VERT), detail, coul(RAZ));
        mettre_a_jour_utilisateur(p, d, 1, points);
        snprintf(message, TAILLE_TAMPON, "Défi %d (%s) : RÉSOLU, +%d pts (%s)",
                 d->numero, d->titre, points, detail);
    } else {
        if (d->statut != STATUT_RESOLU) {
            d->statut = STATUT_ECHEC;
        }
        animer_echec();
        printf("  %s%s%s\n", coul(ROUGE), detail, coul(RAZ));
        mettre_a_jour_utilisateur(p, d, 0, 0);
        snprintf(message, TAILLE_TAMPON, "Défi %d (%s) : ÉCHEC (%s)",
                 d->numero, d->titre, detail);
    }
    empiler_action(p, message);
    free(message);
}

/* ===================== Énoncés ===================== */

void afficher_enonce(int numero)
{
    switch (numero) {
        case 1:
            afficher_texte_c("DÉFI 1 : LE COMPTE EST BON  (max 40 pts)", CYAN_GRAS);
            afficher_texte("Avec 6 nombres, atteignez la cible grâce à + - * /.");
            afficher_texte("Chaque nombre n'est utilisable qu'une fois ; le résultat");
            afficher_texte("d'une opération redevient disponible. Les soustractions");
            afficher_texte("doivent rester positives, les divisions être exactes.");
            afficher_texte("Saisie : 25 * 5   |   'annuler' = dernière étape");
            afficher_texte("                  |   'abandon' = renoncer");
            break;
        case 2:
            afficher_texte_c("DÉFI 2 : MASTERMIND ALGORITHMIQUE  (max 30 pts)", CYAN_GRAS);
            afficher_texte("Devinez le code secret de 4 chiffres (de 1 à 6,");
            afficher_texte("répétitions possibles) en 10 essais maximum.");
            afficher_texte("● vert = bon chiffre à la bonne position (bien placé).");
            afficher_texte("○ jaune = bon chiffre à une autre position (mal placé).");
            break;
        case 3:
            afficher_texte_c("DÉFI 3 : COURSE DE ROBOTS  (max 50 pts)", CYAN_GRAS);
            afficher_texte("Guidez le robot de S (départ) à E (arrivée).");
            afficher_texte("Séquence : N, S, E, O (Nord, Sud, Est, Ouest).");
            afficher_texte("Un mur ou une sortie de grille arrête le robot.");
            afficher_texte("3 tentatives ; moins de détours = plus de points.");
            break;
        default:
            afficher_texte_c("DÉFI 4 : TRI ULTIME  (max 20 pts)", CYAN_GRAS);
            afficher_texte("Triez le tableau par ordre croissant en utilisant");
            afficher_texte("des échanges (10 maximum). Chaque comparaison et chaque");
            afficher_texte("échange sont comptés : moins d'opérations = plus de points.");
            break;
    }
    afficher_ligne('-');
}

void afficher_regles(void)
{
    int i;
    afficher_titre("RÈGLES ET ÉNONCÉS");
    for (i = 1; i <= NB_DEFIS; i++) {
        afficher_enonce(i);
    }
}

/* ===================== Défi 1 : Le Compte est Bon ===================== */

void ajouter_nombre_fin(NoeudNombre **tete, int valeur)
{
    NoeudNombre *nouveau = reserver(sizeof(NoeudNombre));
    NoeudNombre **courant = tete;

    nouveau->valeur = valeur;
    nouveau->suivant = NULL;
    while (*courant != NULL) {
        courant = &(*courant)->suivant;
    }
    *courant = nouveau;
}

/* Retire une occurrence de valeur ; retourne 1 si trouvée, 0 sinon */
int retirer_nombre(NoeudNombre **tete, int valeur)
{
    NoeudNombre **courant = tete;
    NoeudNombre *a_supprimer;

    while (*courant != NULL) {
        if ((*courant)->valeur == valeur) {
            a_supprimer = *courant;
            *courant = a_supprimer->suivant;
            free(a_supprimer);
            return 1;
        }
        courant = &(*courant)->suivant;
    }
    return 0;
}

void liberer_nombres(NoeudNombre **tete)
{
    NoeudNombre *courant = *tete;
    NoeudNombre *suivant;

    while (courant != NULL) {
        suivant = courant->suivant;
        free(courant);
        courant = suivant;
    }
    *tete = NULL;
}

void afficher_nombres(NoeudNombre *tete)
{
    NoeudNombre *courant = tete;

    while (courant != NULL) {
        printf("%s[%d]%s ", coul(CYAN_GRAS), courant->valeur, coul(RAZ));
        courant = courant->suivant;
    }
    printf("\n");
}

void empiler_etape(EtapeCalcul **pile, int a, char op, int b, int resultat)
{
    EtapeCalcul *nouvelle = reserver(sizeof(EtapeCalcul));
    nouvelle->a = a;
    nouvelle->op = op;
    nouvelle->b = b;
    nouvelle->resultat = resultat;
    nouvelle->suivant = *pile;
    *pile = nouvelle;
}

/* Dépile et retourne l'étape du sommet (à libérer par l'appelant), ou NULL */
EtapeCalcul *depiler_etape(EtapeCalcul **pile)
{
    EtapeCalcul *sommet = *pile;

    if (sommet != NULL) {
        *pile = sommet->suivant;
        sommet->suivant = NULL;
    }
    return sommet;
}

void liberer_etapes(EtapeCalcul **pile)
{
    EtapeCalcul *etape = depiler_etape(pile);

    while (etape != NULL) {
        free(etape);
        etape = depiler_etape(pile);
    }
}

int compter_etapes(EtapeCalcul *pile)
{
    int n = 0;
    while (pile != NULL) {
        n++;
        pile = pile->suivant;
    }
    return n;
}

/* Affichage dans l'ordre chronologique (récursivité simple) */
void afficher_etapes(EtapeCalcul *etape, int *numero)
{
    if (etape == NULL) {
        return;
    }
    afficher_etapes(etape->suivant, numero);
    (*numero)++;
    printf("  %sÉtape %d :%s %d %s%c%s %d = %s%d%s\n", coul(GRIS), *numero, coul(RAZ),
           etape->a, coul(JAUNE_GRAS), etape->op, coul(RAZ), etape->b,
           coul(VERT_GRAS), etape->resultat, coul(RAZ));
}

/* Retourne 0 si l'opération est valide, un code d'erreur sinon */
int calculer(int a, char op, int b, int *resultat)
{
    switch (op) {
        case '+':
            *resultat = a + b;
            return 0;
        case '-':
            if (a - b <= 0) {
                return 2;
            }
            *resultat = a - b;
            return 0;
        case '*':
            *resultat = a * b;
            return 0;
        case '/':
            if (b == 0 || a % b != 0) {
                return 3;
            }
            *resultat = a / b;
            return 0;
        default:
            return 1;
    }
}

void afficher_erreur_calcul(int code)
{
    printf("%s", coul(ROUGE));
    switch (code) {
        case 1:
            printf("Opérateur inconnu : utilisez + - * ou /.");
            break;
        case 2:
            printf("Soustraction refusée : le résultat doit rester positif.");
            break;
        default:
            printf("Division refusée : elle doit être exacte et le diviseur non nul.");
            break;
    }
    printf("%s\n", coul(RAZ));
}

void jouer_compte_est_bon(Plateforme *p, Defi *d)
{
    char *ligne = nouveau_tampon();
    char *message = nouveau_tampon();
    NoeudNombre *nombres = NULL;
    EtapeCalcul *pile = NULL;
    EtapeCalcul *etape;
    int tirage = rand() % 3;
    int cible = CIBLES[tirage];
    int i, a, b, resultat, code, numero;
    int gagne = 0;
    int abandon = 0;
    char op;

    d->tentatives++;
    afficher_titre("LE COMPTE EST BON");
    afficher_enonce(1);
    for (i = 0; i < 6; i++) {
        ajouter_nombre_fin(&nombres, *(*(TIRAGES + tirage) + i));
    }
    printf("\n");
    animer_cible(cible);

    while (gagne == 0 && abandon == 0) {
        printf("\n  %sCible : %d%s\n", coul(JAUNE_GRAS), cible, coul(RAZ));
        printf("  Nombres disponibles : ");
        afficher_nombres(nombres);
        if (pile != NULL) {
            numero = 0;
            afficher_etapes(pile, &numero);
        }
        printf("%sVotre opération >%s ", coul(CYAN_GRAS), coul(RAZ));
        if (lire_ligne(ligne, TAILLE_TAMPON) == 0) {
            abandon = 1;
        } else if (strcmp(ligne, "abandon") == 0) {
            abandon = 1;
        } else if (strcmp(ligne, "annuler") == 0) {
            etape = depiler_etape(&pile);
            if (etape == NULL) {
                printf("%sRien à annuler.%s\n", coul(JAUNE), coul(RAZ));
            } else {
                retirer_nombre(&nombres, etape->resultat);
                ajouter_nombre_fin(&nombres, etape->a);
                ajouter_nombre_fin(&nombres, etape->b);
                printf("%sÉtape annulée : %d %c %d = %d%s\n", coul(JAUNE),
                       etape->a, etape->op, etape->b, etape->resultat, coul(RAZ));
                free(etape);
            }
        } else if (sscanf(ligne, "%d %c %d", &a, &op, &b) == 3) {
            code = calculer(a, op, b, &resultat);
            if (code != 0) {
                afficher_erreur_calcul(code);
            } else if (retirer_nombre(&nombres, a) == 0) {
                printf("%sLe nombre %d n'est pas disponible.%s\n", coul(ROUGE), a, coul(RAZ));
            } else if (retirer_nombre(&nombres, b) == 0) {
                ajouter_nombre_fin(&nombres, a);
                printf("%sLe nombre %d n'est pas disponible.%s\n", coul(ROUGE), b, coul(RAZ));
            } else {
                ajouter_nombre_fin(&nombres, resultat);
                empiler_etape(&pile, a, op, b, resultat);
                printf("%sOK :%s %d %c %d = %s%d%s\n", coul(VERT_GRAS), coul(RAZ),
                       a, op, b, coul(VERT_GRAS), resultat, coul(RAZ));
                snprintf(message, TAILLE_TAMPON, "Compte est bon : %d %c %d = %d", a, op, b, resultat);
                empiler_action(p, message);
                if (resultat == cible) {
                    gagne = 1;
                }
            }
        } else {
            printf("%sSaisie invalide. Exemple : 25 * 5%s\n", coul(ROUGE), coul(RAZ));
        }
    }

    if (gagne == 1) {
        int nbEtapes = compter_etapes(pile);
        int bonus = 15 - 3 * (nbEtapes - 1);
        if (bonus < 0) {
            bonus = 0;
        }
        numero = 0;
        printf("\nSolution trouvée :\n");
        afficher_etapes(pile, &numero);
        snprintf(message, TAILLE_TAMPON, "cible %d en %d étapes", cible, nbEtapes);
        terminer_defi(p, d, 1, 25 + bonus, message);
    } else {
        printf("\n%sUne solution possible : %s%s\n", coul(GRIS), SOLUTIONS[tirage], coul(RAZ));
        terminer_defi(p, d, 0, 0, "Cible non atteinte.");
    }

    liberer_etapes(&pile);
    liberer_nombres(&nombres);
    free(message);
    free(ligne);
}

/* ===================== Défi 2 : Mastermind ===================== */

/* Ajoute un essai à la fin de la liste ; la liste devient propriétaire de proposition */
void ajouter_essai(NoeudEssai **tete, int numero, int *proposition, int bien, int mal)
{
    NoeudEssai *nouveau = reserver(sizeof(NoeudEssai));
    NoeudEssai **courant = tete;

    nouveau->numero = numero;
    nouveau->proposition = proposition;
    nouveau->bienPlaces = bien;
    nouveau->malPlaces = mal;
    nouveau->suivant = NULL;
    while (*courant != NULL) {
        courant = &(*courant)->suivant;
    }
    *courant = nouveau;
}

void liberer_essais(NoeudEssai **tete)
{
    NoeudEssai *courant = *tete;
    NoeudEssai *suivant;

    while (courant != NULL) {
        suivant = courant->suivant;
        free(courant->proposition);
        free(courant);
        courant = suivant;
    }
    *tete = NULL;
}

const char *couleur_chiffre(int chiffre)
{
    return ARC_EN_CIEL[(chiffre - 1) % 6];
}

/* Si animerDernier vaut 1, les pions du dernier essai apparaissent un par un */
void afficher_essais(NoeudEssai *tete, int animerDernier)
{
    NoeudEssai *courant = tete;
    int i, nbPions;
    int delai;

    if (tete == NULL) {
        return;
    }
    printf("\n  %sEssai | Code | Résultat | Bien | Mal%s\n", coul(GRIS), coul(RAZ));
    printf("  %s------+------+----------+------+----%s\n", coul(GRIS), coul(RAZ));
    while (courant != NULL) {
        delai = 0;
        if (animerDernier == 1 && courant->suivant == NULL) {
            delai = 160;
        }
        printf("  %4d  | ", courant->numero);
        for (i = 0; i < LONGUEUR_CODE; i++) {
            printf("%s%d%s", coul(couleur_chiffre(*(courant->proposition + i))),
                   *(courant->proposition + i), coul(RAZ));
        }
        printf(" | ");
        nbPions = 0;
        for (i = 0; i < courant->bienPlaces; i++) {
            printf("%s●%s", coul(VERT_GRAS), coul(RAZ));
            attendre_ms(delai);
            nbPions++;
        }
        for (i = 0; i < courant->malPlaces; i++) {
            printf("%s○%s", coul(JAUNE_GRAS), coul(RAZ));
            attendre_ms(delai);
            nbPions++;
        }
        for (i = nbPions; i < LONGUEUR_CODE; i++) {
            printf("%s·%s", coul(GRIS), coul(RAZ));
        }
        printf("     | %-4d | %d\n", courant->bienPlaces, courant->malPlaces);
        courant = courant->suivant;
    }
}

void evaluer_proposition(int *secret, int *proposition, int taille, int *bien, int *mal)
{
    int *comptesSecret = calloc(10, sizeof(int));
    int *comptesProp = calloc(10, sizeof(int));
    int i, chiffre;

    if (comptesSecret == NULL || comptesProp == NULL) {
        printf("Erreur : mémoire insuffisante.\n");
        exit(EXIT_FAILURE);
    }
    *bien = 0;
    *mal = 0;
    for (i = 0; i < taille; i++) {
        if (*(secret + i) == *(proposition + i)) {
            (*bien)++;
        } else {
            (*(comptesSecret + *(secret + i)))++;
            (*(comptesProp + *(proposition + i)))++;
        }
    }
    for (chiffre = 0; chiffre < 10; chiffre++) {
        if (*(comptesSecret + chiffre) < *(comptesProp + chiffre)) {
            *mal = *mal + *(comptesSecret + chiffre);
        } else {
            *mal = *mal + *(comptesProp + chiffre);
        }
    }
    free(comptesSecret);
    free(comptesProp);
}

int proposition_valide(const char *ligne)
{
    int i;

    if ((int)strlen(ligne) != LONGUEUR_CODE) {
        return 0;
    }
    for (i = 0; i < LONGUEUR_CODE; i++) {
        if (ligne[i] < '1' || ligne[i] > '6') {
            return 0;
        }
    }
    return 1;
}

void jouer_mastermind(Plateforme *p, Defi *d)
{
    char *ligne = nouveau_tampon();
    char *message = nouveau_tampon();
    int *secret = reserver(LONGUEUR_CODE * sizeof(int));
    int *proposition;
    NoeudEssai *essais = NULL;
    int i, bien, mal;
    int nbEssais = 0;
    int gagne = 0;
    int abandon = 0;
    int nouvelEssai = 0;

    d->tentatives++;
    afficher_titre("MASTERMIND ALGORITHMIQUE");
    afficher_enonce(2);
    for (i = 0; i < LONGUEUR_CODE; i++) {
        *(secret + i) = 1 + rand() % 6;
    }

    while (gagne == 0 && abandon == 0 && nbEssais < ESSAIS_MAX) {
        afficher_essais(essais, nouvelEssai);
        nouvelEssai = 0;
        printf("\n%sEssai %d/%d%s - code à %d chiffres (1-6) ou 'abandon' %s>%s ",
               coul(CYAN_GRAS), nbEssais + 1, ESSAIS_MAX, coul(RAZ), LONGUEUR_CODE,
               coul(CYAN_GRAS), coul(RAZ));
        if (lire_ligne(ligne, TAILLE_TAMPON) == 0 || strcmp(ligne, "abandon") == 0) {
            abandon = 1;
        } else if (proposition_valide(ligne) == 0) {
            printf("%sSaisie invalide : tapez exactement %d chiffres entre 1 et 6.%s\n",
                   coul(ROUGE), LONGUEUR_CODE, coul(RAZ));
        } else {
            proposition = reserver(LONGUEUR_CODE * sizeof(int));
            for (i = 0; i < LONGUEUR_CODE; i++) {
                *(proposition + i) = ligne[i] - '0';
            }
            evaluer_proposition(secret, proposition, LONGUEUR_CODE, &bien, &mal);
            nbEssais++;
            ajouter_essai(&essais, nbEssais, proposition, bien, mal);
            nouvelEssai = 1;
            snprintf(message, TAILLE_TAMPON, "Mastermind essai %d : %s -> %d bien, %d mal",
                     nbEssais, ligne, bien, mal);
            empiler_action(p, message);
            if (bien == LONGUEUR_CODE) {
                gagne = 1;
            }
        }
    }
    afficher_essais(essais, nouvelEssai);

    if (gagne == 1) {
        int points = 30 - 2 * (nbEssais - 1);
        if (points < 10) {
            points = 10;
        }
        snprintf(message, TAILLE_TAMPON, "code trouvé en %d essais", nbEssais);
        terminer_defi(p, d, 1, points, message);
    } else {
        printf("\n%sLe code secret était : %s", coul(GRIS), coul(RAZ));
        for (i = 0; i < LONGUEUR_CODE; i++) {
            printf("%s%d%s", coul(couleur_chiffre(*(secret + i))), *(secret + i), coul(RAZ));
            attendre_ms(250);
        }
        printf("\n");
        terminer_defi(p, d, 0, 0, "Code non trouvé.");
    }

    liberer_essais(&essais);
    free(secret);
    free(message);
    free(ligne);
}

/* ===================== Défi 3 : Course de Robots ===================== */

Grille *creer_grille(const char **modele, int lignes, int colonnes)
{
    Grille *g = reserver(sizeof(Grille));
    int i, j;

    g->lignes = lignes;
    g->colonnes = colonnes;
    g->cases = reserver(lignes * sizeof(char *));
    for (i = 0; i < lignes; i++) {
        *(g->cases + i) = reserver(colonnes + 1);
        for (j = 0; j < colonnes; j++) {
            *(*(g->cases + i) + j) = *(*(modele + i) + j);
        }
        *(*(g->cases + i) + colonnes) = '\0';
    }
    return g;
}

void liberer_grille(Grille **g)
{
    int i;

    if (*g == NULL) {
        return;
    }
    for (i = 0; i < (*g)->lignes; i++) {
        free(*((*g)->cases + i));
    }
    free((*g)->cases);
    free(*g);
    *g = NULL;
}

void trouver_case(Grille *g, char symbole, int *ligne, int *colonne)
{
    int i, j;

    for (i = 0; i < g->lignes; i++) {
        for (j = 0; j < g->colonnes; j++) {
            if (*(*(g->cases + i) + j) == symbole) {
                *ligne = i;
                *colonne = j;
                return;
            }
        }
    }
}

/*
 * Affiche la grille (lignes + 1 lignes de terminal).
 * (rl, rc) : position du robot (-1 si aucun) ; (xl, xc) : case en erreur (-1 si aucune).
 */
void afficher_corps(Grille *g, int rl, int rc, int xl, int xc)
{
    int i, j;
    char symbole;

    printf("    ");
    for (j = 0; j < g->colonnes; j++) {
        printf("%s%d %s", coul(GRIS), j + 1, coul(RAZ));
    }
    effacer_fin_ligne();
    printf("\n");
    for (i = 0; i < g->lignes; i++) {
        printf("  %s%d%s ", coul(GRIS), i + 1, coul(RAZ));
        for (j = 0; j < g->colonnes; j++) {
            symbole = *(*(g->cases + i) + j);
            if (i == xl && j == xc) {
                printf("%sX %s", coul(ROUGE_GRAS), coul(RAZ));
            } else if (i == rl && j == rc) {
                printf("%sR %s", coul(JAUNE_GRAS), coul(RAZ));
            } else if (symbole == '#') {
                printf("%s██%s", coul(MAGENTA), coul(RAZ));
            } else if (symbole == 'S') {
                printf("%sS %s", coul(VERT_GRAS), coul(RAZ));
            } else if (symbole == 'E') {
                printf("%sE %s", coul(CYAN_GRAS), coul(RAZ));
            } else if (symbole == '*') {
                printf("%s• %s", coul(VERT), coul(RAZ));
            } else {
                printf("%s· %s", coul(GRIS), coul(RAZ));
            }
        }
        effacer_fin_ligne();
        printf("\n");
    }
}

void afficher_legende(void)
{
    printf("\n  %sS%s départ  %sE%s arrivée  %s██%s mur  %s•%s parcours  %sR%s robot\n",
           coul(VERT_GRAS), coul(RAZ), coul(CYAN_GRAS), coul(RAZ), coul(MAGENTA), coul(RAZ),
           coul(VERT), coul(RAZ), coul(JAUNE_GRAS), coul(RAZ));
}

/* File FIFO de mouvements */
void enfiler_mouvement(FileMouvements *f, char direction)
{
    NoeudMouvement *nouveau = reserver(sizeof(NoeudMouvement));

    nouveau->direction = direction;
    nouveau->suivant = NULL;
    if (f->queue == NULL) {
        f->tete = nouveau;
    } else {
        f->queue->suivant = nouveau;
    }
    f->queue = nouveau;
    f->taille++;
}

/* Retourne 0 si la file est vide, sinon 1 et écrit la direction via le pointeur */
int defiler_mouvement(FileMouvements *f, char *direction)
{
    NoeudMouvement *premier = f->tete;

    if (premier == NULL) {
        return 0;
    }
    *direction = premier->direction;
    f->tete = premier->suivant;
    if (f->tete == NULL) {
        f->queue = NULL;
    }
    free(premier);
    f->taille--;
    return 1;
}

void vider_file(FileMouvements *f)
{
    char direction;
    while (defiler_mouvement(f, &direction) == 1) {
    }
}

/*
 * Retourne 0 si le déplacement est fait, 1 si hors grille, 2 si mur.
 * En cas d'erreur, (xl, xc) reçoit la case fautive.
 */
int deplacer_robot(Grille *g, int *ligne, int *colonne, char direction, int *xl, int *xc)
{
    int nl = *ligne;
    int nc = *colonne;

    switch (direction) {
        case 'N':
            nl--;
            break;
        case 'S':
            nl++;
            break;
        case 'E':
            nc++;
            break;
        default:
            nc--;
            break;
    }
    if (nl < 0 || nl >= g->lignes || nc < 0 || nc >= g->colonnes) {
        *xl = *ligne;
        *xc = *colonne;
        return 1;
    }
    if (*(*(g->cases + nl) + nc) == '#') {
        *xl = nl;
        *xc = nc;
        return 2;
    }
    *ligne = nl;
    *colonne = nc;
    return 0;
}

/* Exécute la file (animée si animer vaut 1) ; retourne 1 si l'arrivée est atteinte */
int executer_mouvements(Grille *g, FileMouvements *f, int animer, int *nbExecutes,
                        int *codeErreur, int *ligneFin, int *colonneFin)
{
    int ligne = 0;
    int colonne = 0;
    int xl = -1;
    int xc = -1;
    int i;
    int arrive = 0;
    char direction;
    char *cellule;

    trouver_case(g, 'S', &ligne, &colonne);
    *nbExecutes = 0;
    *codeErreur = 0;
    if (animer == 1) {
        printf("\n");
        afficher_corps(g, ligne, colonne, -1, -1);
    }
    while (arrive == 0 && defiler_mouvement(f, &direction) == 1) {
        *codeErreur = deplacer_robot(g, &ligne, &colonne, direction, &xl, &xc);
        if (*codeErreur != 0) {
            if (animer == 1) {
                for (i = 0; i < 5; i++) {
                    attendre_ms(130);
                    curseur_haut(g->lignes + 1);
                    if (i % 2 == 0) {
                        afficher_corps(g, ligne, colonne, xl, xc);
                    } else {
                        afficher_corps(g, ligne, colonne, -1, -1);
                    }
                }
            }
            break;
        }
        (*nbExecutes)++;
        cellule = *(g->cases + ligne) + colonne;
        if (*cellule == '.') {
            *cellule = '*';
        }
        if (animer == 1) {
            attendre_ms(230);
            curseur_haut(g->lignes + 1);
            afficher_corps(g, ligne, colonne, -1, -1);
        }
        if (*cellule == 'E') {
            arrive = 1;
        }
    }
    *ligneFin = ligne;
    *colonneFin = colonne;
    if (animer == 0) {
        printf("\n");
        afficher_corps(g, ligne, colonne, -1, -1);
    }
    return arrive;
}

int sequence_valide(char *ligne)
{
    int i;
    int nbMouvements = 0;

    for (i = 0; ligne[i] != '\0'; i++) {
        ligne[i] = (char)toupper((unsigned char)ligne[i]);
        if (ligne[i] == ' ') {
            continue;
        }
        if (ligne[i] != 'N' && ligne[i] != 'S' && ligne[i] != 'E' && ligne[i] != 'O') {
            return 0;
        }
        nbMouvements++;
    }
    return nbMouvements > 0;
}

void jouer_robots(Plateforme *p, Defi *d)
{
    char *ligne = nouveau_tampon();
    char *message = nouveau_tampon();
    Grille *grille = NULL;
    FileMouvements file;
    int essai, i, nbExecutes, codeErreur, saisieOk, ligneFin, colonneFin;
    int lDepart = 0, cDepart = 0, lArrivee = 0, cArrivee = 0, distance;
    int gagne = 0;
    int abandon = 0;
    int nbEssaisFaits = 0;

    d->tentatives++;
    afficher_titre("COURSE DE ROBOTS");
    afficher_enonce(3);

    for (essai = 1; essai <= TENTATIVES_ROBOT && gagne == 0 && abandon == 0; essai++) {
        grille = creer_grille(MODELE_ROBOT, 7, 7);
        trouver_case(grille, 'S', &lDepart, &cDepart);
        trouver_case(grille, 'E', &lArrivee, &cArrivee);
        distance = absolu(lArrivee - lDepart) + absolu(cArrivee - cDepart);
        file.tete = NULL;
        file.queue = NULL;
        file.taille = 0;

        printf("\n%sTentative %d/%d%s\n\n", coul(CYAN_GRAS), essai, TENTATIVES_ROBOT, coul(RAZ));
        afficher_corps(grille, -1, -1, -1, -1);
        afficher_legende();
        printf("\n");

        saisieOk = 0;
        while (saisieOk == 0 && abandon == 0) {
            printf("%sSéquence%s (ex : SSEEN) ou 'abandon' %s>%s ",
                   coul(CYAN_GRAS), coul(RAZ), coul(CYAN_GRAS), coul(RAZ));
            if (lire_ligne(ligne, TAILLE_TAMPON) == 0 || strcmp(ligne, "abandon") == 0) {
                abandon = 1;
            } else if (sequence_valide(ligne) == 0) {
                printf("%sSéquence invalide : utilisez uniquement N, S, E, O.%s\n", coul(ROUGE), coul(RAZ));
            } else {
                saisieOk = 1;
            }
        }

        if (saisieOk == 1) {
            nbEssaisFaits++;
            for (i = 0; ligne[i] != '\0'; i++) {
                if (ligne[i] != ' ') {
                    enfiler_mouvement(&file, ligne[i]);
                }
            }
            gagne = executer_mouvements(grille, &file, g_animations, &nbExecutes,
                                        &codeErreur, &ligneFin, &colonneFin);
            snprintf(message, TAILLE_TAMPON, "Robots tentative %d : %d mouvements exécutés", essai, nbExecutes);
            empiler_action(p, message);
            if (codeErreur == 1) {
                printf("\n%sLe mouvement n°%d fait sortir le robot de la grille !%s\n",
                       coul(ROUGE), nbExecutes + 1, coul(RAZ));
            } else if (codeErreur == 2) {
                printf("\n%sLe mouvement n°%d heurte un mur !%s\n", coul(ROUGE), nbExecutes + 1, coul(RAZ));
            } else if (gagne == 1) {
                printf("\n%sLe robot atteint l'arrivée en %d mouvements.%s\n",
                       coul(VERT), nbExecutes, coul(RAZ));
            } else {
                printf("\n%sLe robot s'arrête sans atteindre l'arrivée.%s\n", coul(JAUNE), coul(RAZ));
            }
            if (gagne == 1) {
                int points = 50 - 2 * (nbExecutes - distance) - 5 * (essai - 1);
                if (points < 10) {
                    points = 10;
                }
                snprintf(message, TAILLE_TAMPON, "arrivée en %d coups, tentative %d", nbExecutes, essai);
                terminer_defi(p, d, 1, points, message);
            }
        }
        vider_file(&file);
        liberer_grille(&grille);
    }

    if (gagne == 0) {
        if (nbEssaisFaits == 0) {
            terminer_defi(p, d, 0, 0, "Défi abandonné.");
        } else {
            terminer_defi(p, d, 0, 0, "Arrivée non atteinte.");
        }
    }
    free(message);
    free(ligne);
}

/* ===================== Défi 4 : Tri Ultime ===================== */

/* Échange par pointeurs, comme dans le cours */
void echanger(int *a, int *b)
{
    int temp = *a;
    *a = *b;
    *b = temp;
}

/* Retourne -1, 0 ou 1 et incrémente le compteur via un pointeur */
int comparer(int *a, int *b, int *nbComparaisons)
{
    (*nbComparaisons)++;
    if (*a < *b) {
        return -1;
    }
    if (*a > *b) {
        return 1;
    }
    return 0;
}

int est_trie(int *tableau, int taille)
{
    int i;
    for (i = 0; i < taille - 1; i++) {
        if (*(tableau + i) > *(tableau + i + 1)) {
            return 0;
        }
    }
    return 1;
}

const char *couleur_valeur(int valeur)
{
    if (valeur <= 10) {
        return BLEU;
    }
    if (valeur <= 20) {
        return CYAN;
    }
    if (valeur <= 30) {
        return VERT;
    }
    if (valeur <= 40) {
        return JAUNE;
    }
    return ROUGE;
}

/* Histogramme en barres (LIGNES_TABLEAU lignes). h1 et h2 : positions surlignées (-1 = aucune) */
void afficher_tableau(int *tableau, int taille, int h1, int h2, const char *couleurSurlignage)
{
    int niveau, i;
    const char *c;

    for (niveau = 5; niveau >= 1; niveau--) {
        printf("  ");
        for (i = 0; i < taille; i++) {
            c = couleur_valeur(*(tableau + i));
            if (i == h1 || i == h2) {
                c = couleurSurlignage;
            }
            if (*(tableau + i) > (niveau - 1) * 10) {
                printf("%s ██ %s", coul(c), coul(RAZ));
            } else {
                printf("    ");
            }
        }
        effacer_fin_ligne();
        printf("\n");
    }
    printf("  ");
    for (i = 0; i < taille; i++) {
        c = BLANC;
        if (i == h1 || i == h2) {
            c = couleurSurlignage;
        }
        printf("%s%3d %s", coul(c), *(tableau + i), coul(RAZ));
    }
    printf("%s  <- valeurs%s", coul(GRIS), coul(RAZ));
    effacer_fin_ligne();
    printf("\n  ");
    for (i = 0; i < taille; i++) {
        printf("%s%3d %s", coul(GRIS), i + 1, coul(RAZ));
    }
    printf("%s  <- positions%s", coul(GRIS), coul(RAZ));
    effacer_fin_ligne();
    printf("\n");
}

void jouer_tri(Plateforme *p, Defi *d)
{
    char *ligne = nouveau_tampon();
    char *message = nouveau_tampon();
    int *tableau = reserver(TAILLE_TABLEAU * sizeof(int));
    int i, i1, i2, choix, resultat, f;
    int nbComparaisons = 0;
    int nbEchanges = 0;
    int gagne = 0;
    int termine = 0;
    int surligne1 = -1;
    int surligne2 = -1;
    int flash = 0;
    const char *couleurSurl = JAUNE_GRAS;
    const char *couleurEchanges;

    d->tentatives++;
    afficher_titre("TRI ULTIME");
    afficher_enonce(4);
    do {
        for (i = 0; i < TAILLE_TABLEAU; i++) {
            *(tableau + i) = 1 + rand() % 50;
        }
    } while (est_trie(tableau, TAILLE_TABLEAU) == 1);

    while (termine == 0) {
        printf("\n");
        afficher_tableau(tableau, TAILLE_TABLEAU, surligne1, surligne2, couleurSurl);
        if (flash == 1 && g_animations == 1) {
            for (f = 0; f < 4; f++) {
                attendre_ms(120);
                curseur_haut(LIGNES_TABLEAU);
                if (f % 2 == 0) {
                    afficher_tableau(tableau, TAILLE_TABLEAU, surligne1, surligne2, GRIS);
                } else {
                    afficher_tableau(tableau, TAILLE_TABLEAU, surligne1, surligne2, couleurSurl);
                }
            }
        }
        flash = 0;
        surligne1 = -1;
        surligne2 = -1;
        if (ECHANGES_MAX - nbEchanges <= 2) {
            couleurEchanges = ROUGE_GRAS;
        } else if (ECHANGES_MAX - nbEchanges <= 5) {
            couleurEchanges = JAUNE_GRAS;
        } else {
            couleurEchanges = VERT_GRAS;
        }
        printf("\n  %sComparaisons : %d%s   %sÉchanges : %d/%d%s\n",
               coul(CYAN_GRAS), nbComparaisons, coul(RAZ),
               coul(couleurEchanges), nbEchanges, ECHANGES_MAX, coul(RAZ));
        printf("  %s1)%s Comparer  %s2)%s Échanger  %s3)%s Vérifier le tri  %s4)%s Abandonner\n%s>%s ",
               coul(CYAN_GRAS), coul(RAZ), coul(CYAN_GRAS), coul(RAZ),
               coul(CYAN_GRAS), coul(RAZ), coul(CYAN_GRAS), coul(RAZ), coul(CYAN_GRAS), coul(RAZ));
        if (lire_ligne(ligne, TAILLE_TAMPON) == 0) {
            termine = 1;
        } else if (sscanf(ligne, "%d", &choix) != 1) {
            printf("%sChoix invalide.%s\n", coul(ROUGE), coul(RAZ));
        } else if (choix == 4) {
            termine = 1;
        } else if (choix == 3) {
            if (est_trie(tableau, TAILLE_TABLEAU) == 1) {
                gagne = 1;
                termine = 1;
            } else {
                printf("%sLe tableau n'est pas encore trié.%s\n", coul(JAUNE), coul(RAZ));
            }
        } else if (choix == 1 || choix == 2) {
            printf("Positions i et j (de 1 à %d, ex : 2 5) %s>%s ", TAILLE_TABLEAU, coul(CYAN_GRAS), coul(RAZ));
            if (lire_ligne(ligne, TAILLE_TAMPON) == 0) {
                termine = 1;
            } else if (sscanf(ligne, "%d %d", &i1, &i2) != 2
                       || i1 < 1 || i1 > TAILLE_TABLEAU || i2 < 1 || i2 > TAILLE_TABLEAU) {
                printf("%sPositions invalides.%s\n", coul(ROUGE), coul(RAZ));
            } else if (choix == 1) {
                resultat = comparer(tableau + i1 - 1, tableau + i2 - 1, &nbComparaisons);
                surligne1 = i1 - 1;
                surligne2 = i2 - 1;
                couleurSurl = JAUNE_GRAS;
                if (resultat < 0) {
                    printf("%sPosition %d < position %d%s\n", coul(JAUNE), i1, i2, coul(RAZ));
                } else if (resultat > 0) {
                    printf("%sPosition %d > position %d%s\n", coul(JAUNE), i1, i2, coul(RAZ));
                } else {
                    printf("%sPosition %d = position %d%s\n", coul(JAUNE), i1, i2, coul(RAZ));
                }
            } else if (i1 == i2) {
                printf("%sChoisissez deux positions différentes.%s\n", coul(ROUGE), coul(RAZ));
            } else {
                echanger(tableau + i1 - 1, tableau + i2 - 1);
                nbEchanges++;
                surligne1 = i1 - 1;
                surligne2 = i2 - 1;
                couleurSurl = MAGENTA_GRAS;
                flash = 1;
                snprintf(message, TAILLE_TAMPON, "Tri : échange des positions %d et %d", i1, i2);
                empiler_action(p, message);
                if (est_trie(tableau, TAILLE_TABLEAU) == 1) {
                    gagne = 1;
                    termine = 1;
                } else if (nbEchanges >= ECHANGES_MAX) {
                    printf("%sLimite d'échanges atteinte !%s\n", coul(ROUGE_GRAS), coul(RAZ));
                    termine = 1;
                }
            }
        } else {
            printf("%sChoix invalide.%s\n", coul(ROUGE), coul(RAZ));
        }
    }
    printf("\n");
    afficher_tableau(tableau, TAILLE_TABLEAU, -1, -1, BLANC);

    if (gagne == 1) {
        int bonusEchanges = (ECHANGES_MAX - nbEchanges) / 2;
        int bonusComparaisons = 0;
        if (bonusEchanges > 5) {
            bonusEchanges = 5;
        }
        if (nbComparaisons <= 12) {
            bonusComparaisons = 5;
        } else if (nbComparaisons <= 25) {
            bonusComparaisons = 2;
        }
        snprintf(message, TAILLE_TAMPON, "%d échanges, %d comparaisons", nbEchanges, nbComparaisons);
        terminer_defi(p, d, 1, 10 + bonusEchanges + bonusComparaisons, message);
    } else {
        terminer_defi(p, d, 0, 0, "Tableau non trié.");
    }
    free(tableau);
    free(message);
    free(ligne);
}

/* ===================== Plateforme et menu ===================== */

void initialiser_defi(Defi *d, int numero, const char *titre, int pointsMax)
{
    d->numero = numero;
    d->titre = copier_chaine(titre);
    d->pointsMax = pointsMax;
    d->statut = STATUT_NON_TENTE;
    d->tentatives = 0;
}

Plateforme *creer_plateforme(const char *joueur)
{
    Plateforme *p = reserver(sizeof(Plateforme));

    p->joueur = copier_chaine(joueur);
    p->nbDefis = NB_DEFIS;
    p->defis = reserver(NB_DEFIS * sizeof(Defi));
    p->scoreSession = 0;
    p->scores = NULL;
    p->historique = NULL;
    p->utilisateurs = NULL;
    p->actuel = NULL;
    initialiser_defi(p->defis, 1, "Le Compte est Bon", 40);
    initialiser_defi(p->defis + 1, 2, "Mastermind Algorithmique", 30);
    initialiser_defi(p->defis + 2, 3, "Course de Robots", 50);
    initialiser_defi(p->defis + 3, 4, "Tri Ultime", 20);
    return p;
}

void liberer_plateforme(Plateforme **p)
{
    int i;

    if (*p == NULL) {
        return;
    }
    for (i = 0; i < (*p)->nbDefis; i++) {
        free(((*p)->defis + i)->titre);
    }
    free((*p)->defis);
    free((*p)->joueur);
    liberer_scores(&(*p)->scores);
    liberer_utilisateurs(&(*p)->utilisateurs);
    liberer_historique(&(*p)->historique);
    free(*p);
    *p = NULL;
}

int compter_resolus(Plateforme *p)
{
    int i;
    int total = 0;

    for (i = 0; i < p->nbDefis; i++) {
        if ((p->defis + i)->statut == STATUT_RESOLU) {
            total++;
        }
    }
    return total;
}

/* Ligne du menu pour un défi, avec l'état coloré à droite */
void afficher_ligne_defi(Defi *d)
{
    char *gauche = nouveau_tampon();
    char *etat = nouveau_tampon();
    int i, reste;

    snprintf(gauche, TAILLE_TAMPON, "%d. %-26s %2d pts   ", d->numero, d->titre, d->pointsMax);
    snprintf(etat, TAILLE_TAMPON, "[%s]", texte_statut(d->statut));
    reste = LARGEUR - 4 - longueur_affichee(gauche) - longueur_affichee(etat);
    printf("%s|%s %s%d.%s %s%-26s%s %2d pts   ", coul(CYAN), coul(RAZ),
           coul(CYAN_GRAS), d->numero, coul(RAZ), coul(BLANC), d->titre, coul(RAZ), d->pointsMax);
    printf("%s%s%s", coul(couleur_statut(d->statut)), etat, coul(RAZ));
    for (i = 0; i < reste; i++) {
        putchar(' ');
    }
    printf(" %s|%s\n", coul(CYAN), coul(RAZ));
    free(etat);
    free(gauche);
}

void afficher_menu(Plateforme *p)
{
    int i;
    int resolus = compter_resolus(p);
    char *ligne = nouveau_tampon();

    effacer_ecran();
    afficher_titre("ARENA DE DÉFIS ALGORITHMIQUES");
    snprintf(ligne, TAILLE_TAMPON, "Joueur : %s | Total %d pts | Session +%d", p->joueur,
             total_utilisateur(p->actuel), p->scoreSession);
    afficher_texte_c(ligne, VERT_GRAS);
    strcpy(ligne, "Progression : ");
    for (i = 0; i < p->nbDefis; i++) {
        if (i < resolus) {
            strcat(ligne, "█");
        } else {
            strcat(ligne, "░");
        }
    }
    snprintf(ligne + strlen(ligne), TAILLE_TAMPON - strlen(ligne), "  %d/%d résolus", resolus, p->nbDefis);
    afficher_texte_c(ligne, CYAN);
    afficher_ligne('-');
    for (i = 0; i < p->nbDefis; i++) {
        afficher_ligne_defi(p->defis + i);
        attendre_ms(40);
    }
    afficher_ligne('-');
    afficher_texte("1-4 : lancer un défi      R : règles et énoncés");
    afficher_texte("C   : classement          H : historique");
    afficher_texte("Q   : quitter");
    afficher_ligne('=');
    printf("%sVotre choix >%s ", coul(CYAN_GRAS), coul(RAZ));
    free(ligne);
}

void lancer_defi(Plateforme *p, int numero)
{
    Defi *d = p->defis + (numero - 1);

    switch (numero) {
        case 1:
            jouer_compte_est_bon(p, d);
            break;
        case 2:
            jouer_mastermind(p, d);
            break;
        case 3:
            jouer_robots(p, d);
            break;
        default:
            jouer_tri(p, d);
            break;
    }
}

void boucle_menu(Plateforme *p)
{
    char *ligne = nouveau_tampon();
    int continuer = 1;

    while (continuer == 1) {
        afficher_menu(p);
        if (lire_ligne(ligne, TAILLE_TAMPON) == 0) {
            break;
        }
        switch (toupper((unsigned char)ligne[0])) {
            case '1':
            case '2':
            case '3':
            case '4':
                effacer_ecran();
                lancer_defi(p, ligne[0] - '0');
                pause_entree();
                break;
            case 'R':
                effacer_ecran();
                afficher_regles();
                pause_entree();
                break;
            case 'C':
                effacer_ecran();
                afficher_classement(p);
                pause_entree();
                break;
            case 'H':
                effacer_ecran();
                afficher_historique(p);
                pause_entree();
                break;
            case 'Q':
                continuer = 0;
                break;
            default:
                printf("%sChoix invalide. Tapez 1-4, R, C, H ou Q.%s\n", coul(ROUGE), coul(RAZ));
                pause_entree();
                break;
        }
    }
    free(ligne);
}

int main(int argc, char *argv[])
{
    Plateforme *plateforme;
    char *nom = nouveau_tampon();
    char *c;

    preparer_terminal(argc, argv);
    srand((unsigned int)time(NULL));

    effacer_ecran();
    afficher_banniere();
    printf("\n  ");
    ecrire_lentement("Arena de Défis Algorithmiques", CYAN_GRAS, 18);
    printf("\n");
    afficher_chargement("Initialisation des défis");
    printf("\n%sEntrez votre nom (%d caractères max, sans ';') >%s ", coul(CYAN_GRAS), LONGUEUR_NOM, coul(RAZ));
    lire_ligne(nom, LONGUEUR_NOM + 1);
    for (c = nom; *c != '\0'; c++) {
        if (*c == ';') {
            *c = '_';
        }
    }
    if (nom[0] == '\0') {
        strcpy(nom, "Joueur");
    }

    plateforme = creer_plateforme(nom);
    free(nom);
    charger_scores(plateforme);
    charger_utilisateurs(plateforme);
    connecter_utilisateur(plateforme);
    pause_entree();
    boucle_menu(plateforme);
    sauvegarder_scores(plateforme);
    sauvegarder_utilisateurs(plateforme->utilisateurs);
    liberer_plateforme(&plateforme);
    printf("\n  ");
    ecrire_lentement("À bientôt dans l'Arena !", MAGENTA_GRAS, 35);
    printf("\n");
    return 0;
}
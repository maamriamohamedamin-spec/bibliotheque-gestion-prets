#include "ui.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#endif

static int g_couleurs = 0;
static int g_stdin_tty = 0;

#ifdef _WIN32
static HANDLE g_console = INVALID_HANDLE_VALUE;
static DWORD g_mode_initial = 0;
static UINT g_cp_initial = 0;
#endif

/* Largeur utile a l'interieur d'un panneau : 100 - 2 marges - 2 bordures - 2 espaces. */
#define PANEAU_L (UI_LARGEUR - 6)

/* ------------------------------------------------------------------ */
/* Initialisation                                                      */
/* ------------------------------------------------------------------ */

void ui_init(int sans_couleur)
{
    int stdout_tty = 0;
    const char *force = getenv("BIBLIO_FORCE_COULEUR");

#ifdef _WIN32
    g_cp_initial = GetConsoleOutputCP();
    SetConsoleOutputCP(65001); /* UTF-8 */
    g_console = GetStdHandle(STD_OUTPUT_HANDLE);
    if (g_console != INVALID_HANDLE_VALUE && GetConsoleMode(g_console, &g_mode_initial)) {
        SetConsoleMode(g_console, g_mode_initial | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    g_stdin_tty = _isatty(_fileno(stdin));
    stdout_tty = _isatty(_fileno(stdout));
#else
    g_stdin_tty = isatty(fileno(stdin));
    stdout_tty = isatty(fileno(stdout));
#endif

    g_couleurs = 0;
    if (!sans_couleur && getenv("NO_COLOR") == NULL) {
        if (stdout_tty || (force != NULL && force[0] != '\0'))
            g_couleurs = 1;
    }
}

void ui_restaurer(void)
{
    if (g_couleurs)
        fputs("\x1b[0m", stdout);
    fflush(stdout);
#ifdef _WIN32
    if (g_console != INVALID_HANDLE_VALUE && g_mode_initial != 0)
        SetConsoleMode(g_console, g_mode_initial);
    if (g_cp_initial != 0)
        SetConsoleOutputCP(g_cp_initial);
#endif
}

int ui_couleurs_actives(void)
{
    return g_couleurs;
}

int ui_interactif(void)
{
    return g_stdin_tty;
}

void ui_effacer_ecran(void)
{
    if (g_couleurs) {
        fputs("\x1b[2J\x1b[H", stdout);
        fflush(stdout);
    }
}

/* ------------------------------------------------------------------ */
/* Styles ANSI (couleurs 24 bits, proches de la charte de l'interface) */
/* ------------------------------------------------------------------ */

static const char *style(int actif, const char *code)
{
    return actif ? code : "";
}

const char *ui_reset(void)      { return style(g_couleurs, "\x1b[0m"); }
const char *ui_gras(void)       { return style(g_couleurs, "\x1b[1m"); }
const char *ui_or(void)         { return style(g_couleurs, "\x1b[38;2;200;162;74m"); }
const char *ui_or_clair(void)   { return style(g_couleurs, "\x1b[38;2;230;195;104m"); }
const char *ui_or_fonce(void)   { return style(g_couleurs, "\x1b[38;2;27;21;3m"); }
const char *ui_texte(void)      { return style(g_couleurs, "\x1b[38;2;232;235;242m"); }
const char *ui_gris(void)       { return style(g_couleurs, "\x1b[38;2;152;162;179m"); }
const char *ui_vert(void)       { return style(g_couleurs, "\x1b[38;2;95;211;148m"); }
const char *ui_jaune(void)      { return style(g_couleurs, "\x1b[38;2;240;185;85m"); }
const char *ui_rouge(void)      { return style(g_couleurs, "\x1b[38;2;255;138;126m"); }
const char *ui_bleu(void)       { return style(g_couleurs, "\x1b[38;2;122;162;247m"); }
const char *ui_violet(void)     { return style(g_couleurs, "\x1b[38;2;182;146;246m"); }
const char *ui_creme(void)      { return style(g_couleurs, "\x1b[38;2;232;220;192m"); }
const char *ui_turquoise(void)  { return style(g_couleurs, "\x1b[38;2;86;196;180m"); }
const char *ui_bord(void)       { return style(g_couleurs, "\x1b[38;2;44;62;99m"); }
const char *ui_fond_navy(void)  { return style(g_couleurs, "\x1b[48;2;15;31;61m"); }
const char *ui_fond_navy2(void) { return style(g_couleurs, "\x1b[48;2;28;52;97m"); }
const char *ui_fond_carte(void) { return style(g_couleurs, "\x1b[48;2;21;29;48m"); }
const char *ui_fond_or(void)    { return style(g_couleurs, "\x1b[48;2;200;162;74m"); }

/* ------------------------------------------------------------------ */
/* Outils texte UTF-8                                                  */
/* ------------------------------------------------------------------ */

int ui_longueur(const char *texte)
{
    int n = 0;
    const unsigned char *p = (const unsigned char *)texte;
    if (texte == NULL)
        return 0;
    while (*p != '\0') {
        if ((*p & 0xC0) != 0x80)
            n++;
        p++;
    }
    return n;
}

void ui_tronquer(const char *src, char *dst, size_t taille, int max_caracteres)
{
    int total = ui_longueur(src);
    const unsigned char *p = (const unsigned char *)src;
    size_t i = 0;

    if (taille == 0)
        return;
    if (max_caracteres <= 0) {
        dst[0] = '\0';
        return;
    }
    if (total <= max_caracteres) {
        while (*p != '\0' && i + 1 < taille)
            dst[i++] = (char)*p++;
        dst[i] = '\0';
        return;
    }
    /* Copie des (max - 1) premiers caracteres puis une ellipse. */
    {
        int restant = max_caracteres - 1;
        while (restant > 0 && *p != '\0') {
            size_t longueur_car = 1;
            if ((*p & 0xE0) == 0xC0) longueur_car = 2;
            else if ((*p & 0xF0) == 0xE0) longueur_car = 3;
            else if ((*p & 0xF8) == 0xF0) longueur_car = 4;
            if (i + longueur_car + 3 >= taille) {
                restant = 0;
                break;
            }
            memcpy(dst + i, p, longueur_car);
            i += longueur_car;
            p += longueur_car;
            restant--;
        }
        memcpy(dst + i, "\xE2\x80\xA6", 3); /* … */
        i += 3;
        dst[i] = '\0';
    }
}

void ui_completer(const char *src, int largeur, int droite, char *dst, size_t taille)
{
    char temp[512];
    int longueur, i = 0;

    if (taille == 0)
        return;
    if (largeur < 0)
        largeur = 0;
    if (largeur > (int)sizeof temp - 1)
        largeur = (int)sizeof temp - 1;
    ui_tronquer(src != NULL ? src : "", temp, sizeof temp, largeur);
    longueur = ui_longueur(temp);

    if (droite) {
        int espaces = largeur - longueur;
        while (espaces-- > 0 && (size_t)i + 1 < taille)
            dst[i++] = ' ';
    }
    {
        size_t l = strlen(temp);
        if (i + l >= taille)
            l = taille - 1 - (size_t)i;
        memcpy(dst + i, temp, l);
        i += (int)l;
    }
    if (!droite) {
        int espaces = largeur - longueur;
        while (espaces-- > 0 && (size_t)i + 1 < taille)
            dst[i++] = ' ';
    }
    dst[i] = '\0';
}

void ui_normaliser(const char *src, char *dst, size_t taille)
{
    const unsigned char *p = (const unsigned char *)src;
    size_t i = 0;

    if (taille == 0)
        return;
    while (*p != '\0' && i + 4 < taille) {
        unsigned char c = *p;
        char remplacement = 0;
        const char *deux = NULL;

        if (c < 0x80) {
            if (c >= 'A' && c <= 'Z')
                c = (unsigned char)(c - 'A' + 'a');
            dst[i++] = (char)c;
            p++;
            continue;
        }
        if (c == 0xC3 && p[1] != '\0') {
            unsigned char s = p[1];
            if ((s >= 0x80 && s <= 0x85) || (s >= 0xA0 && s <= 0xA5)) remplacement = 'a';
            else if ((s >= 0x88 && s <= 0x8B) || (s >= 0xA8 && s <= 0xAB)) remplacement = 'e';
            else if ((s >= 0x8C && s <= 0x8F) || (s >= 0xAC && s <= 0xAF)) remplacement = 'i';
            else if ((s >= 0x92 && s <= 0x96) || (s >= 0xB2 && s <= 0xB6)) remplacement = 'o';
            else if ((s >= 0x99 && s <= 0x9C) || (s >= 0xB9 && s <= 0xBC)) remplacement = 'u';
            else if (s == 0x87 || s == 0xA7) remplacement = 'c';
            else if (s == 0x91 || s == 0xB1) remplacement = 'n';
            else if (s == 0x9F || s == 0xBF) remplacement = 'y';
            if (remplacement != 0) {
                dst[i++] = remplacement;
                p += 2;
                continue;
            }
        }
        if (c == 0xC5 && (p[1] == 0x92 || p[1] == 0x93)) {
            deux = "oe";
            p += 2;
        } else if (c == 0xC5 && p[1] == 0x93 - 1) {
            deux = "ae";
            p += 2;
        } else if (c == 0xE2 && p[1] == 0x80 && (p[2] == 0x98 || p[2] == 0x99)) {
            dst[i++] = '\'';
            p += 3;
            continue;
        }
        if (deux != NULL) {
            dst[i++] = deux[0];
            dst[i++] = deux[1];
            continue;
        }
        /* Caractere non gere : recopie tel quel. */
        dst[i++] = (char)*p++;
    }
    dst[i] = '\0';
}

void ui_formater_euros(double montant, char *buf, size_t taille)
{
    char temp[64];
    char *virgule;
    snprintf(temp, sizeof temp, "%.2f", montant);
    virgule = strchr(temp, '.');
    if (virgule != NULL)
        *virgule = ',';
    snprintf(buf, taille, "%s €", temp);
}

/* ------------------------------------------------------------------ */
/* Habillage : banniere, entete, cartes, sections                      */
/* ------------------------------------------------------------------ */

static void espaces(int n)
{
    while (n-- > 0)
        putchar(' ');
}

/* Ligne de banniere : bord or, fond navy, contenu centre. */
static void banniere_ligne_centre(const char *texte, int gras, const char *couleur)
{
    int l = ui_longueur(texte);
    int gauche = (UI_LARGEUR - 2 - l) / 2;
    int droite = (UI_LARGEUR - 2 - l) - gauche;

    printf("%s║%s", ui_or(), ui_fond_navy());
    espaces(gauche);
    printf("%s%s%s", gras ? ui_gras() : "", couleur, texte);
    printf("%s", ui_fond_navy());
    espaces(droite);
    printf("%s%s║%s\n", ui_reset(), ui_or(), ui_reset());
}

static void banniere_ligne_vide(void)
{
    printf("%s║%s", ui_or(), ui_fond_navy());
    espaces(UI_LARGEUR - 2);
    printf("%s%s║%s\n", ui_reset(), ui_or(), ui_reset());
}

void ui_banniere(void)
{
    static const int largeurs[8] = {4, 3, 5, 3, 4, 5, 3, 4};
    static const int hauteurs[8] = {3, 2, 3, 2, 3, 3, 2, 3};
    static const int couleurs[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    int i, r;

    printf("%s╔", ui_or());
    for (i = 0; i < UI_LARGEUR - 2; i++)
        printf("═");
    printf("╗%s\n", ui_reset());

    banniere_ligne_vide();
    banniere_ligne_centre("E S P A C E   A G E N T   ·   G E S T I O N   D E S   P R Ê T S", 1, ui_or());
    banniere_ligne_vide();
    banniere_ligne_centre("B I B L I O T H È Q U E   M U N I C I P A L E", 1, ui_or_clair());
    banniere_ligne_centre("Application de gestion des prêts de livres", 0, ui_texte());
    banniere_ligne_vide();
    banniere_ligne_centre("« Chaque livre à sa place, chaque retour dans les temps. »", 0, ui_gris());
    banniere_ligne_vide();

    /* Etagere de livres colores (trois rangees). */
    for (r = 0; r < 3; r++) {
        int largeur_etagere = 7;
        int marge;
        for (i = 0; i < 8; i++)
            largeur_etagere += largeurs[i];
        marge = (UI_LARGEUR - 2 - largeur_etagere) / 2;

        printf("%s║%s", ui_or(), ui_fond_navy());
        espaces(marge);
        for (i = 0; i < 8; i++) {
            const char *style_livre = ui_or();
            switch (couleurs[i]) {
            case 0: style_livre = ui_or(); break;
            case 1: style_livre = ui_bleu(); break;
            case 2: style_livre = ui_rouge(); break;
            case 3: style_livre = ui_turquoise(); break;
            case 4: style_livre = ui_creme(); break;
            case 5: style_livre = ui_violet(); break;
            case 6: style_livre = ui_jaune(); break;
            default: style_livre = ui_bleu(); break;
            }
            if (r >= 3 - hauteurs[i]) {
                int k;
                printf("%s", style_livre);
                for (k = 0; k < largeurs[i]; k++)
                    printf("█");
            } else {
                espaces(largeurs[i]);
            }
            if (i < 7)
                putchar(' '); /* le fond navy et la couleur restent actifs */
        }
        printf("%s", ui_fond_navy());
        espaces(UI_LARGEUR - 2 - marge - largeur_etagere);
        printf("%s%s║%s\n", ui_reset(), ui_or(), ui_reset());
    }
    {
        /* Planche de l'etagere. */
        int largeur_planche = 48;
        int marge = (UI_LARGEUR - 2 - largeur_planche) / 2;
        printf("%s║%s", ui_or(), ui_fond_navy());
        espaces(marge);
        printf("%s", ui_or_clair());
        for (i = 0; i < largeur_planche; i++)
            printf("━");
        printf("%s", ui_fond_navy());
        espaces(UI_LARGEUR - 2 - marge - largeur_planche);
        printf("%s%s║%s\n", ui_reset(), ui_or(), ui_reset());
    }
    banniere_ligne_vide();

    printf("%s╚", ui_or());
    for (i = 0; i < UI_LARGEUR - 2; i++)
        printf("═");
    printf("╝%s\n", ui_reset());
}

void ui_entete_compact(void)
{
    char date[64];
    char titre[] = "BIBLIOTHÈQUE MUNICIPALE";
    const char *sous = "Gestion des prêts";
    int gauche, droite, milieu, i;

    date_formater_longue(date_du_jour(), date, sizeof date);
    gauche = 2 + 2 + 1 + ui_longueur(titre) + 5 + ui_longueur(sous);
    droite = ui_longueur(date) + 2;
    milieu = UI_LARGEUR - gauche - droite;
    if (milieu < 0)
        milieu = 0;

    printf("%s  %s▐▌%s %s%s%s%s  ·  %s%s%s", ui_fond_navy(), ui_or(), ui_fond_navy(),
           ui_gras(), ui_or_clair(), titre, ui_fond_navy(), ui_gris(), sous, ui_fond_navy());
    for (i = 0; i < milieu; i++)
        putchar(' ');
    printf("%s%s  %s\n", ui_texte(), date, ui_reset());
    printf("%s", ui_or());
    for (i = 0; i < UI_LARGEUR; i++)
        printf("━");
    printf("%s\n", ui_reset());
}

void ui_section(const char *titre)
{
    int l = ui_longueur(titre);
    int i, reste;

    printf("\n  %s◆%s %s%s%s ", ui_or(), ui_reset(), ui_gras(), titre, ui_reset());
    reste = UI_LARGEUR - 5 - l;
    printf("%s", ui_bord());
    for (i = 0; i < reste; i++)
        printf("─");
    printf("%s\n", ui_reset());
}

void ui_cartes(const char *titres[], const char *valeurs[], const char *legendes[],
               const char *styles[], int nb)
{
    const int largeur = 18;
    int total = nb * largeur + (nb - 1);
    int marge = (UI_LARGEUR - total) / 2;
    int i;

    if (marge < 0)
        marge = 0;
    for (i = 0; i < nb; i++) {
        if (i == 0)
            espaces(marge);
        else
            putchar(' ');
        printf("%s┌", styles[i]);
        for (int k = 0; k < largeur - 2; k++) printf("─");
        printf("┐%s", ui_reset());
    }
    putchar('\n');
    for (i = 0; i < nb; i++) {
        if (i == 0) espaces(marge); else putchar(' ');
        printf("%s│%s", styles[i], ui_reset());
        {
            char centre[64];
            int lg = ui_longueur(titres[i]);
            int gauche = (largeur - 2 - lg) / 2;
            if (gauche < 0) gauche = 0;
            espaces(gauche);
            ui_tronquer(titres[i], centre, sizeof centre, largeur - 2 - gauche);
            printf("%s%s%s%s", ui_gras(), ui_gris(), centre, ui_reset());
            espaces(largeur - 2 - gauche - ui_longueur(centre));
        }
        printf("%s│%s", styles[i], ui_reset());
    }
    putchar('\n');
    for (i = 0; i < nb; i++) {
        int lg, gauche;
        char centre[64];
        if (i == 0) espaces(marge); else putchar(' ');
        printf("%s│%s", styles[i], ui_reset());
        lg = ui_longueur(valeurs[i]);
        gauche = (largeur - 2 - lg) / 2;
        if (gauche < 0) gauche = 0;
        espaces(gauche);
        ui_tronquer(valeurs[i], centre, sizeof centre, largeur - 2 - gauche);
        printf("%s%s%s%s", ui_gras(), styles[i], centre, ui_reset());
        espaces(largeur - 2 - gauche - ui_longueur(centre));
        printf("%s│%s", styles[i], ui_reset());
    }
    putchar('\n');
    for (i = 0; i < nb; i++) {
        int lg, gauche;
        char centre[64];
        if (i == 0) espaces(marge); else putchar(' ');
        printf("%s│%s", styles[i], ui_reset());
        lg = ui_longueur(legendes[i]);
        gauche = (largeur - 2 - lg) / 2;
        if (gauche < 0) gauche = 0;
        espaces(gauche);
        ui_tronquer(legendes[i], centre, sizeof centre, largeur - 2 - gauche);
        printf("%s%s%s", ui_gris(), centre, ui_reset());
        espaces(largeur - 2 - gauche - ui_longueur(centre));
        printf("%s│%s", styles[i], ui_reset());
    }
    putchar('\n');
    for (i = 0; i < nb; i++) {
        if (i == 0) espaces(marge); else putchar(' ');
        printf("%s└", styles[i]);
        for (int k = 0; k < largeur - 2; k++) printf("─");
        printf("┘%s", ui_reset());
    }
    putchar('\n');
}

/* ------------------------------------------------------------------ */
/* Panneaux encadres                                                   */
/* ------------------------------------------------------------------ */

void ui_panneau_debut(const char *titre)
{
    int lt = ui_longueur(titre);
    int reste, k;

    if (titre == NULL)
        titre = "";
    printf("\n  %s┌─%s %s%s%s %s", ui_bord(), ui_reset(), ui_gras(), ui_or_clair(), titre, ui_bord());
    reste = UI_LARGEUR - 7 - lt;
    if (reste < 0) reste = 0;
    for (k = 0; k < reste; k++) printf("─");
    printf("┐%s\n", ui_reset());
}

void ui_panneau_fin(void)
{
    int i;
    printf("  %s└", ui_bord());
    for (i = 0; i < UI_LARGEUR - 4; i++)
        printf("─");
    printf("┘%s\n", ui_reset());
}

void ui_panneau_segments(const char *segments[], const char *styles[], int nb)
{
    int restant = PANEAU_L;
    int i;

    printf("  %s│%s %s", ui_bord(), ui_reset(), ui_texte());
    for (i = 0; i < nb && restant > 0; i++) {
        const char *seg = segments[i];
        const char *sty = styles[i];
        int l = ui_longueur(seg);
        if (l <= restant) {
            printf("%s%s%s", sty, seg, ui_texte());
            restant -= l;
        } else {
            char coupe[512];
            ui_tronquer(seg, coupe, sizeof coupe, restant);
            printf("%s%s%s", sty, coupe, ui_texte());
            restant -= ui_longueur(coupe);
        }
    }
    espaces(restant);
    printf("%s %s│%s\n", ui_reset(), ui_bord(), ui_reset());
}

void ui_panneau_ligne(const char *texte)
{
    const char *segs[1] = {texte};
    const char *styles[1] = {ui_texte()};
    ui_panneau_segments(segs, styles, 1);
}

void ui_panneau_ligne_c(const char *texte, const char *style)
{
    const char *segs[1] = {texte};
    const char *styles[1] = {style};
    ui_panneau_segments(segs, styles, 1);
}

void ui_panneau_cle(const char *cle, const char *valeur)
{
    char pad[256];
    const char *segs[3];
    const char *styles[3];
    ui_completer(cle, 20, 0, pad, sizeof pad);
    segs[0] = pad;
    segs[1] = ": ";
    segs[2] = valeur;
    styles[0] = ui_or();
    styles[1] = ui_gris();
    styles[2] = ui_texte();
    ui_panneau_segments(segs, styles, 3);
}

void ui_panneau_item(const char *numero, const char *libelle, const char *description)
{
    char num[16], lib[128];
    const char *segs[3];

    snprintf(num, sizeof num, "%s.", numero);
    ui_completer(libelle, 39, 0, lib, sizeof lib);
    segs[0] = num;
    segs[1] = lib;
    segs[2] = description != NULL ? description : "";
    printf("  %s│%s %s", ui_bord(), ui_reset(), ui_texte());
    /* Le numero est complete a 3 caracteres pour aligner les libelles. */
    {
        int restant = PANEAU_L;
        char nump[8];
        ui_completer(num, 3, 0, nump, sizeof nump);
        printf("%s%s%s", ui_gras(), ui_or(), nump);
        printf("%s", ui_texte());
        restant -= 3;
        printf("%s%s%s", ui_texte(), lib, ui_texte());
        restant -= 39;
        {
            int l = ui_longueur(segs[2]);
            if (l > restant) {
                char coupe[256];
                ui_tronquer(segs[2], coupe, sizeof coupe, restant);
                printf("%s%s%s", ui_gris(), coupe, ui_texte());
                restant -= ui_longueur(coupe);
            } else {
                printf("%s%s%s", ui_gris(), segs[2], ui_texte());
                restant -= l;
            }
        }
        espaces(restant);
    }
    printf("%s %s│%s\n", ui_reset(), ui_bord(), ui_reset());
}

/* ------------------------------------------------------------------ */
/* Tableaux                                                            */
/* ------------------------------------------------------------------ */

static void tableau_bord(const UiColonne *cols, int nb, const char *gauche, const char *milieu, const char *droite)
{
    int i, k;
    printf("  %s%s", ui_bord(), gauche);
    for (i = 0; i < nb; i++) {
        for (k = 0; k < cols[i].largeur + 2; k++)
            printf("─");
        if (i < nb - 1)
            printf("%s", milieu);
    }
    printf("%s%s\n", droite, ui_reset());
}

void ui_tableau_entete(const UiColonne *cols, int nb)
{
    char temp[256];
    int i;

    tableau_bord(cols, nb, "┌", "┬", "┐");
    printf("  %s│%s ", ui_bord(), ui_reset());
    for (i = 0; i < nb; i++) {
        ui_completer(cols[i].titre, cols[i].largeur, cols[i].droite, temp, sizeof temp);
        printf("%s%s%s", ui_gris(), temp, ui_reset());
        if (i < nb - 1)
            printf(" %s│%s ", ui_bord(), ui_reset());
    }
    printf(" %s│%s\n", ui_bord(), ui_reset());
    tableau_bord(cols, nb, "├", "┼", "┤");
}

void ui_tableau_ligne(const UiColonne *cols, int nb, const char *cellules[], const char *styles[])
{
    char temp[512];
    int i;

    printf("  %s│%s %s", ui_bord(), ui_reset(), ui_texte());
    for (i = 0; i < nb; i++) {
        const char *sty = (styles != NULL && styles[i] != NULL) ? styles[i] : ui_texte();
        ui_completer(cellules[i] != NULL ? cellules[i] : "", cols[i].largeur, cols[i].droite, temp, sizeof temp);
        printf("%s%s%s", sty, temp, ui_texte());
        if (i < nb - 1)
            printf(" %s│%s ", ui_bord(), ui_reset());
    }
    printf(" %s│%s\n", ui_bord(), ui_reset());
}

void ui_tableau_ligne_simple(const UiColonne *cols, int nb, const char *cellules[])
{
    ui_tableau_ligne(cols, nb, cellules, NULL);
}

void ui_tableau_message(const UiColonne *cols, int nb, const char *message)
{
    int largeur = 0, i;
    char temp[512];

    for (i = 0; i < nb; i++)
        largeur += cols[i].largeur + 3;
    largeur -= 3;
    ui_completer(message, largeur, 0, temp, sizeof temp);
    printf("  %s│%s %s%s%s %s│%s\n", ui_bord(), ui_reset(), ui_gris(), temp, ui_reset(), ui_bord(), ui_reset());
}

void ui_tableau_pied(const UiColonne *cols, int nb)
{
    tableau_bord(cols, nb, "└", "┴", "┘");
}

/* ------------------------------------------------------------------ */
/* Messages                                                            */
/* ------------------------------------------------------------------ */

static void message_style(const char *symbole, const char *style, const char *fmt, va_list ap)
{
    printf("  %s%s %s", style, symbole, ui_reset());
    printf("%s", style);
    vprintf(fmt, ap);
    printf("%s\n", ui_reset());
}

void ui_succes(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    message_style("✔", ui_vert(), fmt, ap);
    va_end(ap);
}

void ui_erreur(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    message_style("✖", ui_rouge(), fmt, ap);
    va_end(ap);
}

void ui_avertissement(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    message_style("⚠", ui_jaune(), fmt, ap);
    va_end(ap);
}

void ui_info(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    message_style("▸", ui_gris(), fmt, ap);
    va_end(ap);
}

/* ------------------------------------------------------------------ */
/* Saisies controlees                                                  */
/* ------------------------------------------------------------------ */

static void ui_prompt(const char *invite)
{
    printf("  %s❯%s %s%s%s : ", ui_or(), ui_reset(), ui_gras(), invite, ui_reset());
    fflush(stdout);
}

int ui_lire_ligne(char *buf, size_t taille)
{
    size_t len;
    int c;
    int trop_long = 0;
    char *deb;

    if (taille < 2)
        return 0;
    if (fgets(buf, (int)taille, stdin) == NULL) {
        buf[0] = '\0';
        return 0;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
        if (len > 0 && buf[len - 1] == '\r')
            buf[--len] = '\0';
    } else if (!feof(stdin)) {
        c = getchar();
        if (c == '\n') {
            if (len > 0 && buf[len - 1] == '\r')
                buf[--len] = '\0';
        } else if (c != EOF) {
            trop_long = 1;
            while ((c = getchar()) != '\n' && c != EOF) {
                /* vider le reste de la ligne */
            }
        }
    }
    /* Suppression des espaces de debut et de fin. */
    deb = buf;
    while (*deb == ' ' || *deb == '\t')
        deb++;
    if (deb != buf)
        memmove(buf, deb, strlen(deb) + 1);
    len = strlen(buf);
    while (len > 0 && (buf[len - 1] == ' ' || buf[len - 1] == '\t'))
        buf[--len] = '\0';

    /* Rappel a l'ecran de ce qui a ete saisi, meme quand l'entree
       vient d'un pipe (captures, tests, sessions scriptes). */
    if (!g_stdin_tty) {
        fputs(buf, stdout);
        fputc('\n', stdout);
        fflush(stdout);
    }
    return trop_long ? -1 : 1;
}

int ui_saisir_entier(const char *invite, int min, int max, int *valeur)
{
    for (;;) {
        char buf[64];
        char *fin;
        long v;
        int r;

        ui_prompt(invite);
        r = ui_lire_ligne(buf, sizeof buf);
        if (r == 0)
            return 0;
        if (r < 0 || buf[0] == '\0') {
            ui_erreur("Saisie invalide : entrez un nombre entier entre %d et %d.", min, max);
            continue;
        }
        errno = 0;
        v = strtol(buf, &fin, 10);
        if (errno != 0 || *fin != '\0' || v < min || v > max) {
            ui_erreur("Saisie invalide : entrez un nombre entier entre %d et %d.", min, max);
            continue;
        }
        *valeur = (int)v;
        return 1;
    }
}

int ui_saisir_entier_defaut(const char *invite, int min, int max, int defaut, int *valeur)
{
    for (;;) {
        char buf[64], texte[160];
        char *fin;
        long v;
        int r;

        snprintf(texte, sizeof texte, "%s [%d]", invite, defaut);
        ui_prompt(texte);
        r = ui_lire_ligne(buf, sizeof buf);
        if (r == 0)
            return 0;
        if (r < 0) {
            ui_erreur("Saisie invalide : entrez un nombre entier entre %d et %d.", min, max);
            continue;
        }
        if (buf[0] == '\0') {
            *valeur = defaut;
            return 1;
        }
        errno = 0;
        v = strtol(buf, &fin, 10);
        if (errno != 0 || *fin != '\0' || v < min || v > max) {
            ui_erreur("Saisie invalide : entrez un nombre entier entre %d et %d.", min, max);
            continue;
        }
        *valeur = (int)v;
        return 1;
    }
}

int ui_saisir_decimal_defaut(const char *invite, double min, double max, double defaut, double *valeur)
{
    for (;;) {
        char buf[64], texte[192];
        char *fin;
        double v;
        int r;
        char *p;

        snprintf(texte, sizeof texte, "%s [%.2f]", invite, defaut);
        ui_prompt(texte);
        r = ui_lire_ligne(buf, sizeof buf);
        if (r == 0)
            return 0;
        if (r < 0) {
            ui_erreur("Saisie invalide : entrez un nombre entre %.0f et %.0f.", min, max);
            continue;
        }
        if (buf[0] == '\0') {
            *valeur = defaut;
            return 1;
        }
        for (p = buf; *p != '\0'; p++) {
            if (*p == ',')
                *p = '.';
        }
        errno = 0;
        v = strtod(buf, &fin);
        if (errno != 0 || *fin != '\0' || v < min || v > max) {
            ui_erreur("Saisie invalide : entrez un nombre entre %.0f et %.0f.", min, max);
            continue;
        }
        *valeur = v;
        return 1;
    }
}

int ui_saisir_texte(const char *invite, char *buf, size_t taille, int obligatoire)
{
    for (;;) {
        int r;
        ui_prompt(invite);
        r = ui_lire_ligne(buf, taille);
        if (r == 0)
            return 0;
        if (r < 0) {
            ui_erreur("Texte trop long (%d caractères maximum).", (int)taille - 1);
            continue;
        }
        if (obligatoire && buf[0] == '\0') {
            ui_erreur("Ce champ est obligatoire.");
            continue;
        }
        return 1;
    }
}

int ui_saisir_texte_defaut(const char *invite, char *buf, size_t taille, const char *defaut)
{
    for (;;) {
        char texte[256];
        int r;

        snprintf(texte, sizeof texte, "%s [%s]", invite, defaut);
        ui_prompt(texte);
        r = ui_lire_ligne(buf, taille);
        if (r == 0)
            return 0;
        if (r < 0) {
            ui_erreur("Texte trop long (%d caractères maximum).", (int)taille - 1);
            continue;
        }
        if (buf[0] == '\0') {
            snprintf(buf, taille, "%s", defaut);
            return 1;
        }
        return 1;
    }
}

static int minuscule_ascii(char c)
{
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 'a';
    return c;
}

int ui_confirmer(const char *question)
{
    for (;;) {
        char buf[16];
        int r;
        char *p;

        printf("  %s%s%s %s(o/n)%s : ", ui_gras(), question, ui_reset(), ui_gris(), ui_reset());
        fflush(stdout);
        r = ui_lire_ligne(buf, sizeof buf);
        if (r == 0)
            return 0;
        if (r > 0) {
            for (p = buf; *p != '\0'; p++)
                *p = (char)minuscule_ascii(*p);
            if (strcmp(buf, "o") == 0 || strcmp(buf, "oui") == 0)
                return 1;
            if (strcmp(buf, "n") == 0 || strcmp(buf, "non") == 0)
                return 0;
        }
        ui_erreur("Répondez par o (oui) ou n (non).");
    }
}

void ui_pause(void)
{
    char buf[8];
    if (!g_stdin_tty)
        return;
    printf("  %sAppuyez sur Entrée pour continuer...%s", ui_gris(), ui_reset());
    fflush(stdout);
    ui_lire_ligne(buf, sizeof buf);
}

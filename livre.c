#include "livre.h"
#include "pret.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Livre *g_livres = NULL;
static int g_nb_livres = 0;
static int g_cap_livres = 0;

/* ------------------------------------------------------------------ */
/* Gestion du tableau dynamique                                        */
/* ------------------------------------------------------------------ */

void livre_init(void)
{
    g_livres = NULL;
    g_nb_livres = 0;
    g_cap_livres = 0;
}

void livre_liberer(void)
{
    free(g_livres);
    g_livres = NULL;
    g_nb_livres = 0;
    g_cap_livres = 0;
}

void livre_vider(void)
{
    livre_liberer();
}

int livre_nb(void)
{
    return g_nb_livres;
}

const Livre *livre_get(int indice)
{
    if (indice < 0 || indice >= g_nb_livres)
        return NULL;
    return &g_livres[indice];
}

const Livre *livre_tableau(void)
{
    return g_livres;
}

Livre *livre_trouver(int code)
{
    int i;
    for (i = 0; i < g_nb_livres; i++) {
        if (g_livres[i].code == code)
            return &g_livres[i];
    }
    return NULL;
}

static int livre_reserver(int besoin)
{
    int nouvelle_cap;
    Livre *nouveau;

    if (besoin <= g_cap_livres)
        return 1;
    if (besoin > LIVRE_MAX)
        return 0;
    nouvelle_cap = g_cap_livres > 0 ? g_cap_livres : 16;
    while (nouvelle_cap < besoin)
        nouvelle_cap *= 2;
    if (nouvelle_cap > LIVRE_MAX)
        nouvelle_cap = LIVRE_MAX;
    nouveau = (Livre *)realloc(g_livres, (size_t)nouvelle_cap * sizeof(Livre));
    if (nouveau == NULL)
        return 0;
    g_livres = nouveau;
    g_cap_livres = nouvelle_cap;
    return 1;
}

int livre_charger(const Livre *tab, int n)
{
    int i;

    if (n < 0 || n > LIVRE_MAX)
        return -1;
    livre_vider();
    if (n == 0)
        return 0;
    if (!livre_reserver(n))
        return -1;
    for (i = 0; i < n; i++) {
        g_livres[i] = tab[i];
        g_livres[i].titre[TITRE_MAX - 1] = '\0';
        g_livres[i].auteur[AUTEUR_MAX - 1] = '\0';
        g_livres[i].categorie[CATEGORIE_MAX - 1] = '\0';
        if (g_livres[i].nb_exemplaires < 0)
            g_livres[i].nb_exemplaires = 0;
        g_livres[i].nb_disponibles = g_livres[i].nb_exemplaires;
    }
    g_nb_livres = n;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Regles metier                                                       */
/* ------------------------------------------------------------------ */

int livre_disponibles(const Livre *l)
{
    int disponibles;
    if (l == NULL)
        return 0;
    disponibles = l->nb_exemplaires - pret_actifs_livre(l->code);
    return disponibles > 0 ? disponibles : 0;
}

void livre_synchroniser_disponibles(void)
{
    int i;
    for (i = 0; i < g_nb_livres; i++)
        g_livres[i].nb_disponibles = livre_disponibles(&g_livres[i]);
}

int livre_ajouter(const Livre *l)
{
    if (l == NULL)
        return -2;
    if (livre_trouver(l->code) != NULL)
        return -1;
    if (!livre_reserver(g_nb_livres + 1))
        return -2;
    g_livres[g_nb_livres] = *l;
    g_livres[g_nb_livres].titre[TITRE_MAX - 1] = '\0';
    g_livres[g_nb_livres].auteur[AUTEUR_MAX - 1] = '\0';
    g_livres[g_nb_livres].categorie[CATEGORIE_MAX - 1] = '\0';
    g_livres[g_nb_livres].nb_disponibles = l->nb_exemplaires;
    g_nb_livres++;
    return 0;
}

int livre_modifier(int code, const Livre *modifs)
{
    Livre *l = livre_trouver(code);
    if (l == NULL || modifs == NULL)
        return -1;
    if (modifs->nb_exemplaires < pret_actifs_livre(code))
        return -2;
    snprintf(l->titre, sizeof l->titre, "%s", modifs->titre);
    snprintf(l->auteur, sizeof l->auteur, "%s", modifs->auteur);
    snprintf(l->categorie, sizeof l->categorie, "%s", modifs->categorie);
    l->annee = modifs->annee;
    l->nb_exemplaires = modifs->nb_exemplaires;
    l->nb_disponibles = livre_disponibles(l);
    return 0;
}

int livre_supprimer(int code)
{
    int i;
    for (i = 0; i < g_nb_livres; i++) {
        if (g_livres[i].code == code) {
            if (pret_actifs_livre(code) > 0)
                return -2;
            memmove(&g_livres[i], &g_livres[i + 1], (size_t)(g_nb_livres - i - 1) * sizeof(Livre));
            g_nb_livres--;
            return 0;
        }
    }
    return -1;
}

int livre_rechercher(const char *terme, int *codes, int max)
{
    char cle[128], titre[160], auteur[160], categorie[160], code_txt[32];
    char ensemble[1024];
    int i, n = 0;

    ui_normaliser(terme != NULL ? terme : "", cle, sizeof cle);
    for (i = 0; i < g_nb_livres && n < max; i++) {
        if (cle[0] != '\0') {
            ui_normaliser(g_livres[i].titre, titre, sizeof titre);
            ui_normaliser(g_livres[i].auteur, auteur, sizeof auteur);
            ui_normaliser(g_livres[i].categorie, categorie, sizeof categorie);
            snprintf(code_txt, sizeof code_txt, "%d", g_livres[i].code);
            snprintf(ensemble, sizeof ensemble, "%s %s %s %s", code_txt, titre, auteur, categorie);
            if (strstr(ensemble, cle) == NULL)
                continue;
        }
        codes[n++] = g_livres[i].code;
    }
    return n;
}

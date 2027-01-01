#include "adherent.h"
#include "pret.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Adherent *g_adherents = NULL;
static int g_nb_adherents = 0;
static int g_cap_adherents = 0;

/* ------------------------------------------------------------------ */
/* Gestion du tableau dynamique                                        */
/* ------------------------------------------------------------------ */

void adherent_init(void)
{
    g_adherents = NULL;
    g_nb_adherents = 0;
    g_cap_adherents = 0;
}

void adherent_liberer(void)
{
    free(g_adherents);
    g_adherents = NULL;
    g_nb_adherents = 0;
    g_cap_adherents = 0;
}

void adherent_vider(void)
{
    adherent_liberer();
}

int adherent_nb(void)
{
    return g_nb_adherents;
}

const Adherent *adherent_get(int indice)
{
    if (indice < 0 || indice >= g_nb_adherents)
        return NULL;
    return &g_adherents[indice];
}

const Adherent *adherent_tableau(void)
{
    return g_adherents;
}

Adherent *adherent_trouver(int numero)
{
    int i;
    for (i = 0; i < g_nb_adherents; i++) {
        if (g_adherents[i].numero == numero)
            return &g_adherents[i];
    }
    return NULL;
}

void adherent_nom_complet(int numero, char *buf, size_t taille)
{
    const Adherent *a = adherent_trouver(numero);
    if (a == NULL) {
        snprintf(buf, taille, "Adhérent #%d (supprimé)", numero);
        return;
    }
    snprintf(buf, taille, "%s %s", a->prenom, a->nom);
}

static int adherent_reserver(int besoin)
{
    int nouvelle_cap;
    Adherent *nouveau;

    if (besoin <= g_cap_adherents)
        return 1;
    if (besoin > ADHERENT_MAX)
        return 0;
    nouvelle_cap = g_cap_adherents > 0 ? g_cap_adherents : 16;
    while (nouvelle_cap < besoin)
        nouvelle_cap *= 2;
    if (nouvelle_cap > ADHERENT_MAX)
        nouvelle_cap = ADHERENT_MAX;
    nouveau = (Adherent *)realloc(g_adherents, (size_t)nouvelle_cap * sizeof(Adherent));
    if (nouveau == NULL)
        return 0;
    g_adherents = nouveau;
    g_cap_adherents = nouvelle_cap;
    return 1;
}

int adherent_charger(const Adherent *tab, int n)
{
    int i;

    if (n < 0 || n > ADHERENT_MAX)
        return -1;
    adherent_vider();
    if (n == 0)
        return 0;
    if (!adherent_reserver(n))
        return -1;
    for (i = 0; i < n; i++) {
        g_adherents[i] = tab[i];
        g_adherents[i].nom[NOM_MAX - 1] = '\0';
        g_adherents[i].prenom[PRENOM_MAX - 1] = '\0';
        g_adherents[i].telephone[TELEPHONE_MAX - 1] = '\0';
        if (date_est_vide(g_adherents[i].date_inscription))
            g_adherents[i].date_inscription = date_du_jour();
    }
    g_nb_adherents = n;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Regles metier                                                       */
/* ------------------------------------------------------------------ */

int adherent_ajouter(const Adherent *a)
{
    if (a == NULL)
        return -2;
    if (adherent_trouver(a->numero) != NULL)
        return -1;
    if (!adherent_reserver(g_nb_adherents + 1))
        return -2;
    g_adherents[g_nb_adherents] = *a;
    g_adherents[g_nb_adherents].nom[NOM_MAX - 1] = '\0';
    g_adherents[g_nb_adherents].prenom[PRENOM_MAX - 1] = '\0';
    g_adherents[g_nb_adherents].telephone[TELEPHONE_MAX - 1] = '\0';
    g_nb_adherents++;
    return 0;
}

int adherent_modifier(int numero, const Adherent *modifs)
{
    Adherent *a = adherent_trouver(numero);
    if (a == NULL || modifs == NULL)
        return -1;
    snprintf(a->nom, sizeof a->nom, "%s", modifs->nom);
    snprintf(a->prenom, sizeof a->prenom, "%s", modifs->prenom);
    snprintf(a->telephone, sizeof a->telephone, "%s", modifs->telephone);
    return 0;
}

int adherent_supprimer(int numero)
{
    int i;
    for (i = 0; i < g_nb_adherents; i++) {
        if (g_adherents[i].numero == numero) {
            if (pret_actifs_adherent(numero) > 0)
                return -2;
            memmove(&g_adherents[i], &g_adherents[i + 1], (size_t)(g_nb_adherents - i - 1) * sizeof(Adherent));
            g_nb_adherents--;
            return 0;
        }
    }
    return -1;
}

int adherent_rechercher(const char *terme, int *numeros, int max)
{
    char cle[128], nom[128], prenom[128], tel[64], num_txt[32], ensemble[400];
    int i, n = 0;

    ui_normaliser(terme != NULL ? terme : "", cle, sizeof cle);
    for (i = 0; i < g_nb_adherents && n < max; i++) {
        if (cle[0] != '\0') {
            ui_normaliser(g_adherents[i].nom, nom, sizeof nom);
            ui_normaliser(g_adherents[i].prenom, prenom, sizeof prenom);
            ui_normaliser(g_adherents[i].telephone, tel, sizeof tel);
            snprintf(num_txt, sizeof num_txt, "%d", g_adherents[i].numero);
            snprintf(ensemble, sizeof ensemble, "%s %s %s %s", num_txt, prenom, nom, tel);
            if (strstr(ensemble, cle) == NULL)
                continue;
        }
        numeros[n++] = g_adherents[i].numero;
    }
    return n;
}


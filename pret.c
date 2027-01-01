#include "pret.h"
#include "adherent.h"
#include "config.h"
#include "livre.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Pret *g_prets = NULL;
static int g_nb_prets = 0;
static int g_cap_prets = 0;
static int g_prochain_id = 1;

/* ------------------------------------------------------------------ */
/* Gestion du tableau dynamique                                        */
/* ------------------------------------------------------------------ */

void pret_init(void)
{
    g_prets = NULL;
    g_nb_prets = 0;
    g_cap_prets = 0;
    g_prochain_id = 1;
}

void pret_liberer(void)
{
    free(g_prets);
    g_prets = NULL;
    g_nb_prets = 0;
    g_cap_prets = 0;
    g_prochain_id = 1;
}

void pret_vider(void)
{
    pret_liberer();
}

int pret_nb(void)
{
    return g_nb_prets;
}

const Pret *pret_get(int indice)
{
    if (indice < 0 || indice >= g_nb_prets)
        return NULL;
    return &g_prets[indice];
}

const Pret *pret_tableau(void)
{
    return g_prets;
}

Pret *pret_trouver(int id_pret)
{
    int i;
    for (i = 0; i < g_nb_prets; i++) {
        if (g_prets[i].id_pret == id_pret)
            return &g_prets[i];
    }
    return NULL;
}

static int pret_reserver(int besoin)
{
    int nouvelle_cap;
    Pret *nouveau;

    if (besoin <= g_cap_prets)
        return 1;
    if (besoin > PRET_MAX)
        return 0;
    nouvelle_cap = g_cap_prets > 0 ? g_cap_prets : 32;
    while (nouvelle_cap < besoin)
        nouvelle_cap *= 2;
    if (nouvelle_cap > PRET_MAX)
        nouvelle_cap = PRET_MAX;
    nouveau = (Pret *)realloc(g_prets, (size_t)nouvelle_cap * sizeof(Pret));
    if (nouveau == NULL)
        return 0;
    g_prets = nouveau;
    g_cap_prets = nouvelle_cap;
    return 1;
}

int pret_ajouter_exemple(const Pret *p)
{
    if (p == NULL)
        return -1;
    if (!pret_reserver(g_nb_prets + 1))
        return -1;
    g_prets[g_nb_prets++] = *p;
    if (p->id_pret >= g_prochain_id)
        g_prochain_id = p->id_pret + 1;
    return 0;
}

int pret_charger(const Pret *tab, int n)
{
    int i;

    if (n < 0 || n > PRET_MAX)
        return -1;
    pret_vider();
    if (n == 0)
        return 0;
    if (!pret_reserver(n))
        return -1;
    for (i = 0; i < n; i++) {
        g_prets[i] = tab[i];
        if (g_prets[i].id_pret >= g_prochain_id)
            g_prochain_id = g_prets[i].id_pret + 1;
    }
    g_nb_prets = n;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Calculs metier                                                      */
/* ------------------------------------------------------------------ */

int pret_actifs(void)
{
    int i, n = 0;
    for (i = 0; i < g_nb_prets; i++) {
        if (!g_prets[i].rendu)
            n++;
    }
    return n;
}

int pret_actifs_livre(int code_livre)
{
    int i, n = 0;
    for (i = 0; i < g_nb_prets; i++) {
        if (!g_prets[i].rendu && g_prets[i].code_livre == code_livre)
            n++;
    }
    return n;
}

int pret_actifs_adherent(int numero_adherent)
{
    int i, n = 0;
    for (i = 0; i < g_nb_prets; i++) {
        if (!g_prets[i].rendu && g_prets[i].numero_adherent == numero_adherent)
            n++;
    }
    return n;
}

int pret_total_livre(int code_livre)
{
    int i, n = 0;
    for (i = 0; i < g_nb_prets; i++) {
        if (g_prets[i].code_livre == code_livre)
            n++;
    }
    return n;
}

int pret_total_adherent(int numero_adherent)
{
    int i, n = 0;
    for (i = 0; i < g_nb_prets; i++) {
        if (g_prets[i].numero_adherent == numero_adherent)
            n++;
    }
    return n;
}

/* R5 : un pret est en retard si la date du jour depasse la date de retour prevue.
   Pour un pret rendu, on compare la date de retour reelle a la date prevue. */
int pret_retard_jours(const Pret *p)
{
    Date reference;
    int r;
    if (p == NULL)
        return 0;
    reference = p->rendu ? p->date_retour_reelle : date_du_jour();
    r = date_difference_jours(p->date_retour_prevue, reference);
    return r > 0 ? r : 0;
}

int pret_jours_restants(const Pret *p)
{
    if (p == NULL)
        return 0;
    return date_difference_jours(date_du_jour(), p->date_retour_prevue);
}

double pret_amende(const Pret *p)
{
    double montant = (double)pret_retard_jours(p) * config_get()->amende_jour;
    if (montant < 0.0)
        montant = 0.0;
    return montant;
}

int pret_adherent_en_retard(int numero_adherent)
{
    int i, n = 0;
    for (i = 0; i < g_nb_prets; i++) {
        if (!g_prets[i].rendu && g_prets[i].numero_adherent == numero_adherent && pret_retard_jours(&g_prets[i]) > 0)
            n++;
    }
    return n;
}

int pret_compter_retards(void)
{
    int i, n = 0;
    for (i = 0; i < g_nb_prets; i++) {
        if (!g_prets[i].rendu && pret_retard_jours(&g_prets[i]) > 0)
            n++;
    }
    return n;
}

int pret_compter_echeances(int jours)
{
    int i, n = 0;
    for (i = 0; i < g_nb_prets; i++) {
        int restants;
        if (g_prets[i].rendu)
            continue;
        restants = pret_jours_restants(&g_prets[i]);
        if (restants >= 0 && restants <= jours)
            n++;
    }
    return n;
}

/* ------------------------------------------------------------------ */
/* Operations metier : emprunter, rendre, prolonger                    */
/* ------------------------------------------------------------------ */

int pret_emprunter(int code_livre, int numero_adherent, Pret *cree, char *msg, size_t taille_msg)
{
    const Livre *l = livre_trouver(code_livre);
    const Adherent *a = adherent_trouver(numero_adherent);
    Config *cfg = config_get();
    char nom[96];
    Pret p;

    if (l == NULL) {
        snprintf(msg, taille_msg, "Livre introuvable : aucun livre ne porte le code %d.", code_livre);
        return PRET_ERR_LIVRE;
    }
    if (a == NULL) {
        snprintf(msg, taille_msg, "Adhérent introuvable : aucun adhérent ne porte le numéro %d.", numero_adherent);
        return PRET_ERR_ADHERENT;
    }
    /* R1 : tous les exemplaires ne doivent pas etre sortis. */
    if (livre_disponibles(l) < 1) {
        snprintf(msg, taille_msg, "Livre indisponible : tous les exemplaires de « %s » sont déjà sortis.", l->titre);
        return PRET_ERR_INDISPONIBLE;
    }
    snprintf(nom, sizeof nom, "%s %s", a->prenom, a->nom);
    /* R3 : un adherent en retard ne peut pas emprunter. */
    if (pret_adherent_en_retard(numero_adherent) > 0) {
        snprintf(msg, taille_msg, "Prêt refusé : %s a un retard en cours. Régularisez d'abord son retour.", nom);
        return PRET_ERR_RETARD;
    }
    /* R2 : quota de prets simultanes. */
    if (pret_actifs_adherent(numero_adherent) >= cfg->max_prets) {
        snprintf(msg, taille_msg, "Prêt refusé : quota atteint (%d prêts simultanés maximum pour %s).", cfg->max_prets, nom);
        return PRET_ERR_MAX;
    }
    if (!pret_reserver(g_nb_prets + 1)) {
        snprintf(msg, taille_msg, "Mémoire insuffisante pour enregistrer le prêt.");
        return PRET_ERR_MEMOIRE;
    }
    /* R4 : date de retour prevue = date du jour + duree de pret. */
    p.id_pret = g_prochain_id++;
    p.code_livre = code_livre;
    p.numero_adherent = numero_adherent;
    p.date_pret = date_du_jour();
    p.date_retour_prevue = date_ajouter_jours(p.date_pret, cfg->duree_pret);
    p.date_retour_reelle = date_vide();
    p.prolonge = 0;
    p.rendu = 0;
    g_prets[g_nb_prets++] = p;
    livre_synchroniser_disponibles();
    if (cree != NULL)
        *cree = p;
    snprintf(msg, taille_msg, "Prêt enregistré avec succès.");
    return PRET_OK;
}

int pret_rendre(int id_pret, Pret *rendu, char *msg, size_t taille_msg)
{
    Pret *p = pret_trouver(id_pret);
    int retard;
    char montant[32], date_txt[16];

    if (p == NULL) {
        snprintf(msg, taille_msg, "Aucun prêt ne porte le numéro %d.", id_pret);
        return PRET_ERR_INTROUVABLE;
    }
    if (p->rendu) {
        date_formater(p->date_retour_reelle, date_txt, sizeof date_txt);
        snprintf(msg, taille_msg, "Le prêt n° %d a déjà été clôturé (livre rendu le %s).", id_pret, date_txt);
        return PRET_ERR_DEJA_RENDU;
    }
    retard = pret_retard_jours(p);
    p->rendu = 1;
    p->date_retour_reelle = date_du_jour();
    livre_synchroniser_disponibles();
    if (retard > 0) {
        ui_formater_euros((double)retard * config_get()->amende_jour, montant, sizeof montant);
        snprintf(msg, taille_msg, "Livre rendu avec %d jour(s) de retard. Amende à régler : %s.", retard, montant);
    } else {
        snprintf(msg, taille_msg, "Livre rendu à temps. Aucune amende.");
    }
    if (rendu != NULL)
        *rendu = *p;
    return PRET_OK;
}

int pret_prolonger(int id_pret, Pret *resultat, char *msg, size_t taille_msg)
{
    Pret *p = pret_trouver(id_pret);
    Config *cfg = config_get();
    char date_txt[16];

    if (p == NULL) {
        snprintf(msg, taille_msg, "Aucun prêt ne porte le numéro %d.", id_pret);
        return PRET_ERR_INTROUVABLE;
    }
    if (p->rendu) {
        snprintf(msg, taille_msg, "Le prêt n° %d a déjà été clôturé : prolongation impossible.", id_pret);
        return PRET_ERR_DEJA_RENDU;
    }
    /* R6 : une seule prolongation par pret. */
    if (p->prolonge) {
        snprintf(msg, taille_msg, "Prolongation refusée : le prêt n° %d a déjà été prolongé une fois.", id_pret);
        return PRET_ERR_DEJA_PROLONGE;
    }
    /* Une prolongation est interdite si le pret est en retard. */
    if (pret_retard_jours(p) > 0) {
        snprintf(msg, taille_msg, "Prolongation refusée : le prêt n° %d est en retard.", id_pret);
        return PRET_ERR_EN_RETARD;
    }
    p->date_retour_prevue = date_ajouter_jours(p->date_retour_prevue, cfg->duree_prolongation);
    p->prolonge = 1;
    date_formater(p->date_retour_prevue, date_txt, sizeof date_txt);
    if (resultat != NULL)
        *resultat = *p;
    snprintf(msg, taille_msg, "Prêt n° %d prolongé de %d jour(s). Nouvelle date de retour : %s.", id_pret, cfg->duree_prolongation, date_txt);
    return PRET_OK;
}

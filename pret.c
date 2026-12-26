#include "pret.h"
#include "adherent.h"
#include "config.h"
#include "fichier.h"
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

/* ------------------------------------------------------------------ */
/* Helpers d'affichage                                                 */
/* ------------------------------------------------------------------ */

static int sauver_pret(void)
{
    livre_synchroniser_disponibles();
    if (fichier_sauvegarder_tout() != 0) {
        ui_erreur("Échec de l'enregistrement des données sur le disque.");
        return -1;
    }
    return 0;
}

static void texte_livre(int code, char *buf, size_t taille)
{
    const Livre *l = livre_trouver(code);
    if (l == NULL)
        snprintf(buf, taille, "Livre #%d (supprimé)", code);
    else
        snprintf(buf, taille, "%s", l->titre);
}

static void texte_etat(const Pret *p, char *buf, size_t taille, const char **style)
{
    int r = pret_jours_restants(p);
    if (r < 0) {
        snprintf(buf, taille, "Retard %d j", -r);
        *style = ui_rouge();
    } else if (r == 0) {
        snprintf(buf, taille, "Aujourd'hui");
        *style = ui_jaune();
    } else if (r <= 3) {
        snprintf(buf, taille, "%d j restants", r);
        *style = ui_jaune();
    } else {
        snprintf(buf, taille, "%d j restants", r);
        *style = ui_vert();
    }
}

static int comparer_date_et_id(const Pret *a, const Pret *b)
{
    int c = date_comparer(a->date_retour_prevue, b->date_retour_prevue);
    if (c != 0)
        return c;
    return (a->id_pret > b->id_pret) - (a->id_pret < b->id_pret);
}

static int cmp_actifs(const void *x, const void *y)
{
    const Pret *a = *(const Pret *const *)x;
    const Pret *b = *(const Pret *const *)y;
    return comparer_date_et_id(a, b);
}

static int cmp_retards(const void *x, const void *y)
{
    const Pret *a = *(const Pret *const *)x;
    const Pret *b = *(const Pret *const *)y;
    int ra = pret_retard_jours(a), rb = pret_retard_jours(b);
    if (ra != rb)
        return rb - ra;
    return comparer_date_et_id(a, b);
}

static int cmp_termines(const void *x, const void *y)
{
    const Pret *a = *(const Pret *const *)x;
    const Pret *b = *(const Pret *const *)y;
    int c = date_comparer(b->date_retour_reelle, a->date_retour_reelle);
    if (c != 0)
        return c;
    return (b->id_pret > a->id_pret) - (b->id_pret < a->id_pret);
}

/* Collecte les prets actifs dans un tableau alloue dynamiquement. */
static const Pret **collecter_actifs(int *nb)
{
    const Pret **tab;
    int i, n = 0;
    int capacite = pret_actifs();

    *nb = 0;
    tab = (const Pret **)malloc((size_t)(capacite > 0 ? capacite : 1) * sizeof(const Pret *));
    if (tab == NULL)
        return NULL;
    for (i = 0; i < g_nb_prets; i++) {
        if (!g_prets[i].rendu)
            tab[n++] = &g_prets[i];
    }
    *nb = n;
    return tab;
}

static const UiColonne COLS_ACTIFS[6] = {
    {"N°", 3, 0}, {"Livre", 25, 0}, {"Adhérent", 17, 0},
    {"Prêt", 10, 0}, {"Prévu", 11, 0}, {"État", 13, 0}};
static const UiColonne COLS_RETARDS[6] = {
    {"N°", 3, 0}, {"Livre", 26, 0}, {"Adhérent", 17, 0},
    {"Prévu", 10, 0}, {"Retard", 11, 1}, {"Amende", 12, 1}};
static const UiColonne COLS_TERMINES[6] = {
    {"N°", 3, 0}, {"Livre", 28, 0}, {"Adhérent", 17, 0},
    {"Prêt", 10, 0}, {"Rendu le", 10, 0}, {"Statut", 11, 0}};
static const UiColonne COLS_HISTO[4] = {
    {"Livre", 39, 0}, {"Prêt", 10, 0}, {"Retour prévu", 13, 0}, {"Statut", 23, 0}};

static void ligne_pret_actif(const Pret *p)
{
    char id[16], titre[160], nom[96], d_pret[16], d_prevue[24], etat[32];
    const char *styles[6] = {NULL, NULL, NULL, NULL, NULL, NULL};
    const char *cellules[6];

    snprintf(id, sizeof id, "%d", p->id_pret);
    texte_livre(p->code_livre, titre, sizeof titre);
    adherent_nom_complet(p->numero_adherent, nom, sizeof nom);
    date_formater(p->date_pret, d_pret, sizeof d_pret);
    date_formater(p->date_retour_prevue, d_prevue, sizeof d_prevue);
    if (p->prolonge)
        strncat(d_prevue, "*", sizeof d_prevue - strlen(d_prevue) - 1);
    texte_etat(p, etat, sizeof etat, &styles[5]);
    styles[0] = ui_or();
    cellules[0] = id;
    cellules[1] = titre;
    cellules[2] = nom;
    cellules[3] = d_pret;
    cellules[4] = d_prevue;
    cellules[5] = etat;
    ui_tableau_ligne(COLS_ACTIFS, 6, cellules, styles);
}

static void afficher_table_actifs(void)
{
    const Pret **tab;
    int n, i;

    if (pret_actifs() == 0) {
        ui_info("Aucun prêt en cours.");
        return;
    }
    tab = collecter_actifs(&n);
    if (tab == NULL) {
        ui_erreur("Mémoire insuffisante.");
        return;
    }
    qsort(tab, (size_t)n, sizeof(const Pret *), cmp_actifs);
    ui_tableau_entete(COLS_ACTIFS, 6);
    for (i = 0; i < n; i++)
        ligne_pret_actif(tab[i]);
    ui_tableau_pied(COLS_ACTIFS, 6);
    printf("  %s%d prêt(s) en cours  ·  * prêt déjà prolongé (une seule prolongation possible)%s\n",
           ui_gris(), n, ui_reset());
    free(tab);
}

void pret_afficher_historique_adherent(int numero_adherent)
{
    const Pret **tab;
    const Adherent *a = adherent_trouver(numero_adherent);
    char nom[96], id_txt[128], date_txt[16], valeur[128], montant[32];
    int i, n = 0;

    if (a == NULL) {
        ui_erreur("Aucun adhérent ne porte le numéro %d.", numero_adherent);
        return;
    }
    snprintf(nom, sizeof nom, "%s %s", a->prenom, a->nom);
    tab = (const Pret **)malloc((size_t)(g_nb_prets > 0 ? g_nb_prets : 1) * sizeof(const Pret *));
    if (tab == NULL) {
        ui_erreur("Mémoire insuffisante.");
        return;
    }
    for (i = 0; i < g_nb_prets; i++) {
        if (g_prets[i].numero_adherent == numero_adherent)
            tab[n++] = &g_prets[i];
    }
    /* Tri : prets les plus recents d'abord. */
    for (i = 0; i < n; i++) {
        int j = i + 1;
        for (; j < n; j++) {
            int c = date_comparer(tab[i]->date_pret, tab[j]->date_pret);
            if (c < 0 || (c == 0 && tab[i]->id_pret < tab[j]->id_pret)) {
                const Pret *tmp = tab[i];
                tab[i] = tab[j];
                tab[j] = tmp;
            }
        }
    }

    ui_panneau_debut("FICHE ADHÉRENT");
    snprintf(id_txt, sizeof id_txt, "%s (n° %d)", nom, a->numero);
    ui_panneau_cle("Adhérent", id_txt);
    date_formater(a->date_inscription, date_txt, sizeof date_txt);
    ui_panneau_cle("Inscription", date_txt);
    snprintf(valeur, sizeof valeur, "%d au total  ·  %d en cours%s", n, pret_actifs_adherent(numero_adherent),
             pret_adherent_en_retard(numero_adherent) > 0 ? "  ·  en retard" : "");
    ui_panneau_cle("Prêts", valeur);
    ui_panneau_fin();
    printf("\n");

    ui_tableau_entete(COLS_HISTO, 4);
    for (i = 0; i < n; i++) {
        const Pret *p = tab[i];
        char titre[160], statut[64], d_pret[16], d_prevue[16];
        const char *cellules[4];
        const char *styles[4] = {NULL, NULL, NULL, NULL};

        texte_livre(p->code_livre, titre, sizeof titre);
        date_formater(p->date_pret, d_pret, sizeof d_pret);
        date_formater(p->date_retour_prevue, d_prevue, sizeof d_prevue);
        if (p->prolonge)
            strncat(d_prevue, "*", sizeof d_prevue - strlen(d_prevue) - 1);
        if (p->rendu) {
            int r = pret_retard_jours(p);
            if (r > 0) {
                snprintf(statut, sizeof statut, "Rendu (retard %d j)", r);
                styles[3] = ui_rouge();
            } else {
                snprintf(statut, sizeof statut, "Rendu à temps");
                styles[3] = ui_vert();
            }
        } else {
            texte_etat(p, statut, sizeof statut, &styles[3]);
        }
        cellules[0] = titre;
        cellules[1] = d_pret;
        cellules[2] = d_prevue;
        cellules[3] = statut;
        ui_tableau_ligne(COLS_HISTO, 4, cellules, styles);
    }
    if (n == 0)
        ui_tableau_message(COLS_HISTO, 4, "Aucun prêt enregistré pour cet adhérent.");
    ui_tableau_pied(COLS_HISTO, 4);
    {
        int en_retard = pret_adherent_en_retard(numero_adherent);
        if (en_retard > 0) {
            double total = 0.0;
            for (i = 0; i < n; i++) {
                if (!tab[i]->rendu)
                    total += pret_amende(tab[i]);
            }
            ui_formater_euros(total, montant, sizeof montant);
            printf("  %sAmendes potentielles en cours : %s%s%s\n", ui_gris(), ui_gras(), montant, ui_reset());
        }
    }
    free(tab);
}

/* ------------------------------------------------------------------ */
/* Alertes du jour (F14, F15, F16)                                     */
/* ------------------------------------------------------------------ */

void prets_afficher_alertes(void)
{
    const Pret **tab = NULL;
    const Pret **retards = NULL, **echeances = NULL;
    int n, i, nb_retards = 0, nb_echeances = 0;
    char titre_panneau[160];

    tab = collecter_actifs(&n);
    if (tab != NULL) {
        retards = (const Pret **)malloc((size_t)(n > 0 ? n : 1) * sizeof(const Pret *));
        echeances = (const Pret **)malloc((size_t)(n > 0 ? n : 1) * sizeof(const Pret *));
        if (retards != NULL && echeances != NULL) {
            for (i = 0; i < n; i++) {
                int r = pret_retard_jours(tab[i]);
                int restants = pret_jours_restants(tab[i]);
                if (r > 0)
                    retards[nb_retards++] = tab[i];
                else if (restants >= 0 && restants <= 3)
                    echeances[nb_echeances++] = tab[i];
            }
            if (nb_retards > 1)
                qsort(retards, (size_t)nb_retards, sizeof(const Pret *), cmp_retards);
            if (nb_echeances > 1)
                qsort(echeances, (size_t)nb_echeances, sizeof(const Pret *), cmp_actifs);
        }
    }

    snprintf(titre_panneau, sizeof titre_panneau, "ALERTES DU JOUR  ·  %d retard%s  ·  %d échéance%s proche%s",
             nb_retards, nb_retards > 1 ? "s" : "", nb_echeances, nb_echeances > 1 ? "s" : "",
             nb_echeances > 1 ? "s" : "");
    ui_panneau_debut(titre_panneau);

    if (nb_retards == 0 && nb_echeances == 0) {
        const char *segs[2] = {"● ", "Aucun retard ni échéance proche. Tout est à jour."};
        const char *styles[2] = {ui_vert(), ui_vert()};
        ui_panneau_segments(segs, styles, 2);
    }
    for (i = 0; i < nb_retards && i < 4; i++) {
        const Pret *p = retards[i];
        char titre[160], nom[96], retard[64], amende[96], montant[32];
        const char *segs[7];
        const char *styles[7];

        texte_livre(p->code_livre, titre, sizeof titre);
        adherent_nom_complet(p->numero_adherent, nom, sizeof nom);
        snprintf(retard, sizeof retard, "%d jour(s) de retard", pret_retard_jours(p));
        ui_formater_euros(pret_amende(p), montant, sizeof montant);
        snprintf(amende, sizeof amende, "  ·  amende %s", montant);
        segs[0] = "● "; styles[0] = ui_rouge();
        segs[1] = titre; styles[1] = ui_or_clair();
        segs[2] = " — "; styles[2] = ui_gris();
        segs[3] = nom; styles[3] = ui_texte();
        segs[4] = " : "; styles[4] = ui_gris();
        segs[5] = retard; styles[5] = ui_rouge();
        segs[6] = amende; styles[6] = ui_gris();
        ui_panneau_segments(segs, styles, 7);
    }
    if (nb_retards > 4) {
        char ligne[128];
        snprintf(ligne, sizeof ligne, "  … et %d autre(s) prêt(s) en retard (menu 6 · Prêts en retard).", nb_retards - 4);
        ui_panneau_ligne_c(ligne, ui_rouge());
    }
    for (i = 0; i < nb_echeances && i < 4; i++) {
        const Pret *p = echeances[i];
        char titre[160], nom[96], date_txt[16], dispo[64], echeance[128];
        const char *segs[7];
        const char *styles[7];

        texte_livre(p->code_livre, titre, sizeof titre);
        adherent_nom_complet(p->numero_adherent, nom, sizeof nom);
        date_formater(p->date_retour_prevue, date_txt, sizeof date_txt);
        snprintf(echeance, sizeof echeance, "à rendre le %s", date_txt);
        snprintf(dispo, sizeof dispo, "  ·  %d j restants", pret_jours_restants(p));
        segs[0] = "● "; styles[0] = ui_jaune();
        segs[1] = titre; styles[1] = ui_or_clair();
        segs[2] = " — "; styles[2] = ui_gris();
        segs[3] = nom; styles[3] = ui_texte();
        segs[4] = " : "; styles[4] = ui_gris();
        segs[5] = echeance; styles[5] = ui_jaune();
        segs[6] = dispo; styles[6] = ui_gris();
        ui_panneau_segments(segs, styles, 7);
    }
    if (nb_echeances > 4) {
        char ligne[128];
        snprintf(ligne, sizeof ligne, "  … et %d autre(s) échéance(s) proche(s) (voir menu 6).", nb_echeances - 4);
        ui_panneau_ligne_c(ligne, ui_jaune());
    }
    ui_panneau_fin();

    free(tab);
    free(retards);
    free(echeances);
}

/* ------------------------------------------------------------------ */
/* Listes : en cours, retards, échéances, terminés                     */
/* ------------------------------------------------------------------ */

static void lister_retards(void)
{
    const Pret **tab;
    int n, i, nb = 0;
    double total = 0.0;
    char montant[32];

    tab = collecter_actifs(&n);
    if (tab == NULL) {
        ui_erreur("Mémoire insuffisante.");
        return;
    }
    for (i = 0; i < n; i++) {
        if (pret_retard_jours(tab[i]) > 0)
            tab[nb++] = tab[i];
    }
    if (nb == 0) {
        ui_succes("Aucun prêt en retard. Tous les retours sont dans les temps.");
        free(tab);
        return;
    }
    qsort(tab, (size_t)nb, sizeof(const Pret *), cmp_retards);
    ui_tableau_entete(COLS_RETARDS, 6);
    for (i = 0; i < nb; i++) {
        const Pret *p = tab[i];
        char id[16], titre[160], nom[96], prevue[16], retard[32], amende[32];
        const char *cellules[6];
        const char *styles[6] = {NULL, NULL, NULL, NULL, NULL, NULL};

        snprintf(id, sizeof id, "%d", p->id_pret);
        texte_livre(p->code_livre, titre, sizeof titre);
        adherent_nom_complet(p->numero_adherent, nom, sizeof nom);
        date_formater(p->date_retour_prevue, prevue, sizeof prevue);
        snprintf(retard, sizeof retard, "%d jours", pret_retard_jours(p));
        ui_formater_euros(pret_amende(p), amende, sizeof amende);
        total += pret_amende(p);
        styles[0] = ui_or();
        styles[4] = ui_rouge();
        styles[5] = ui_rouge();
        cellules[0] = id;
        cellules[1] = titre;
        cellules[2] = nom;
        cellules[3] = prevue;
        cellules[4] = retard;
        cellules[5] = amende;
        ui_tableau_ligne(COLS_RETARDS, 6, cellules, styles);
    }
    ui_tableau_pied(COLS_RETARDS, 6);
    ui_formater_euros(total, montant, sizeof montant);
    printf("  %s%d prêt(s) en retard  ·  Total des amendes potentielles : %s%s%s%s\n",
           ui_gris(), nb, ui_gras(), ui_rouge(), montant, ui_reset());
    free(tab);
}

static void lister_echeances(void)
{
    const Pret **tab;
    int n, i, nb = 0;

    tab = collecter_actifs(&n);
    if (tab == NULL) {
        ui_erreur("Mémoire insuffisante.");
        return;
    }
    for (i = 0; i < n; i++) {
        int restants = pret_jours_restants(tab[i]);
        if (pret_retard_jours(tab[i]) == 0 && restants >= 0 && restants <= 3)
            tab[nb++] = tab[i];
    }
    if (nb == 0) {
        ui_info("Aucune échéance dans les 3 prochains jours.");
        free(tab);
        return;
    }
    qsort(tab, (size_t)nb, sizeof(const Pret *), cmp_actifs);
    ui_tableau_entete(COLS_ACTIFS, 6);
    for (i = 0; i < nb; i++)
        ligne_pret_actif(tab[i]);
    ui_tableau_pied(COLS_ACTIFS, 6);
    printf("  %s%d prêt(s) à rendre dans 3 jours ou moins%s\n", ui_gris(), nb, ui_reset());
    free(tab);
}

static void lister_termines(void)
{
    const Pret **tab;
    int i, n = 0;

    tab = (const Pret **)malloc((size_t)(g_nb_prets > 0 ? g_nb_prets : 1) * sizeof(const Pret *));
    if (tab == NULL) {
        ui_erreur("Mémoire insuffisante.");
        return;
    }
    for (i = 0; i < g_nb_prets; i++) {
        if (g_prets[i].rendu)
            tab[n++] = &g_prets[i];
    }
    if (n == 0) {
        ui_info("Aucun prêt terminé pour le moment.");
        free(tab);
        return;
    }
    qsort(tab, (size_t)n, sizeof(const Pret *), cmp_termines);
    ui_tableau_entete(COLS_TERMINES, 6);
    for (i = 0; i < n; i++) {
        const Pret *p = tab[i];
        char id[16], titre[160], nom[96], d_pret[16], d_rendu[16], statut[32];
        const char *cellules[6];
        const char *styles[6] = {NULL, NULL, NULL, NULL, NULL, NULL};
        int r = pret_retard_jours(p);

        snprintf(id, sizeof id, "%d", p->id_pret);
        texte_livre(p->code_livre, titre, sizeof titre);
        adherent_nom_complet(p->numero_adherent, nom, sizeof nom);
        date_formater(p->date_pret, d_pret, sizeof d_pret);
        date_formater(p->date_retour_reelle, d_rendu, sizeof d_rendu);
        if (r > 0) {
            snprintf(statut, sizeof statut, "Retard %d j", r);
            styles[5] = ui_rouge();
        } else {
            snprintf(statut, sizeof statut, "À temps");
            styles[5] = ui_vert();
        }
        styles[0] = ui_or();
        cellules[0] = id;
        cellules[1] = titre;
        cellules[2] = nom;
        cellules[3] = d_pret;
        cellules[4] = d_rendu;
        cellules[5] = statut;
        ui_tableau_ligne(COLS_TERMINES, 6, cellules, styles);
    }
    ui_tableau_pied(COLS_TERMINES, 6);
    printf("  %s%d prêt(s) terminé(s)%s\n", ui_gris(), n, ui_reset());
    free(tab);
}

/* ------------------------------------------------------------------ */
/* Écrans interactifs : prêt, retour, prolongation                     */
/* ------------------------------------------------------------------ */

void prets_enregistrer_pret(void)
{
    static const UiColonne COLS_LIVRES[5] = {
        {"Code", 4, 0}, {"Titre", 33, 0}, {"Auteur", 22, 0}, {"Catégorie", 12, 0}, {"Dispo.", 11, 1}};
    static const UiColonne COLS_ADH[4] = {
        {"N°", 4, 0}, {"Adhérent", 56, 0}, {"En cours", 15, 1}, {"Statut", 10, 0}};
    int i, code, numero, nb_dispo = 0;
    Pret cree;
    char msg[256];

    ui_effacer_ecran();
    ui_entete_compact();
    ui_section("ENREGISTRER UN PRÊT");
    ui_info("Choisissez un livre disponible puis l'adhérent. Les règles sont vérifiées automatiquement.");

    ui_tableau_entete(COLS_LIVRES, 5);
    for (i = 0; i < livre_nb(); i++) {
        const Livre *l = livre_get(i);
        int dispo = livre_disponibles(l);
        char code_txt[16], dispo_txt[24];
        const char *cellules[5];
        const char *styles[5] = {ui_or(), NULL, NULL, NULL, NULL};
        if (dispo < 1)
            continue;
        nb_dispo++;
        snprintf(code_txt, sizeof code_txt, "%d", l->code);
        snprintf(dispo_txt, sizeof dispo_txt, "%d / %d", dispo, l->nb_exemplaires);
        styles[4] = ui_vert();
        cellules[0] = code_txt;
        cellules[1] = l->titre;
        cellules[2] = l->auteur;
        cellules[3] = l->categorie[0] ? l->categorie : "—";
        cellules[4] = dispo_txt;
        ui_tableau_ligne(COLS_LIVRES, 5, cellules, styles);
    }
    if (nb_dispo == 0)
        ui_tableau_message(COLS_LIVRES, 5, "Aucun livre disponible : tous les exemplaires sont sortis.");
    ui_tableau_pied(COLS_LIVRES, 5);

    printf("\n");
    ui_tableau_entete(COLS_ADH, 4);
    for (i = 0; i < adherent_nb(); i++) {
        const Adherent *a = adherent_get(i);
        char num_txt[16], nom[96], nb_txt[16];
        const char *cellules[4];
        const char *styles[4] = {ui_or(), NULL, NULL, NULL};
        snprintf(num_txt, sizeof num_txt, "%d", a->numero);
        snprintf(nom, sizeof nom, "%s %s", a->prenom, a->nom);
        snprintf(nb_txt, sizeof nb_txt, "%d", pret_actifs_adherent(a->numero));
        cellules[0] = num_txt;
        cellules[1] = nom;
        cellules[2] = nb_txt;
        if (pret_adherent_en_retard(a->numero) > 0) {
            cellules[3] = "En retard";
            styles[3] = ui_rouge();
        } else {
            cellules[3] = "À jour";
            styles[3] = ui_vert();
        }
        ui_tableau_ligne(COLS_ADH, 4, cellules, styles);
    }
    if (adherent_nb() == 0)
        ui_tableau_message(COLS_ADH, 4, "Aucun adhérent inscrit.");
    ui_tableau_pied(COLS_ADH, 4);
    printf("\n");

    if (!ui_saisir_entier("Code du livre", 1, 999999, &code)) {
        ui_pause();
        return;
    }
    if (!ui_saisir_entier("Numéro de l'adhérent", 1, 999999, &numero)) {
        ui_pause();
        return;
    }
    if (pret_emprunter(code, numero, &cree, msg, sizeof msg) != PRET_OK) {
        ui_erreur("%s", msg);
        ui_pause();
        return;
    }
    sauver_pret();
    ui_succes("%s", msg);
    {
        char titre[160], nom[96], d_pret[16], d_prevue[16], id[16], valeur[192];
        texte_livre(cree.code_livre, titre, sizeof titre);
        adherent_nom_complet(cree.numero_adherent, nom, sizeof nom);
        date_formater(cree.date_pret, d_pret, sizeof d_pret);
        date_formater(cree.date_retour_prevue, d_prevue, sizeof d_prevue);
        snprintf(id, sizeof id, "%d", cree.id_pret);
        ui_panneau_debut("PRÊT ENREGISTRÉ");
        ui_panneau_cle("N° du prêt", id);
        snprintf(valeur, sizeof valeur, "%s (code %d)", titre, cree.code_livre);
        ui_panneau_cle("Livre", valeur);
        snprintf(valeur, sizeof valeur, "%s (n° %d)", nom, cree.numero_adherent);
        ui_panneau_cle("Adhérent", valeur);
        ui_panneau_cle("Date du prêt", d_pret);
        snprintf(valeur, sizeof valeur, "%s  (+ %d jours)", d_prevue, config_get()->duree_pret);
        ui_panneau_cle("Retour prévu", valeur);
        ui_panneau_fin();
    }
    ui_pause();
}

void prets_enregistrer_retour(void)
{
    int id, r;
    Pret rendu;
    char msg[256];

    ui_effacer_ecran();
    ui_entete_compact();
    ui_section("ENREGISTRER UN RETOUR");
    ui_info("Repérez le prêt dans la liste, puis saisissez son numéro.");
    afficher_table_actifs();
    printf("\n");
    if (pret_actifs() == 0) {
        ui_pause();
        return;
    }
    if (!ui_saisir_entier("Numéro du prêt à rendre", 1, 999999999, &id)) {
        ui_pause();
        return;
    }
    r = pret_rendre(id, &rendu, msg, sizeof msg);
    if (r != PRET_OK) {
        ui_erreur("%s", msg);
        ui_pause();
        return;
    }
    sauver_pret();
    {
        char titre[160], nom[96], d_pret[16], d_prevue[16], d_rendu[16], id_txt[16];
        char retard_txt[64], montant[32], valeur[192];
        int retard = pret_retard_jours(&rendu);
        double amende = pret_amende(&rendu);

        if (retard > 0)
            ui_avertissement("%s", msg);
        else
            ui_succes("%s", msg);

        texte_livre(rendu.code_livre, titre, sizeof titre);
        adherent_nom_complet(rendu.numero_adherent, nom, sizeof nom);
        date_formater(rendu.date_pret, d_pret, sizeof d_pret);
        date_formater(rendu.date_retour_prevue, d_prevue, sizeof d_prevue);
        date_formater(rendu.date_retour_reelle, d_rendu, sizeof d_rendu);

        ui_panneau_debut("RETOUR ENREGISTRÉ");
        snprintf(id_txt, sizeof id_txt, "%d", rendu.id_pret);
        ui_panneau_cle("N° du prêt", id_txt);
        snprintf(valeur, sizeof valeur, "%s (code %d)", titre, rendu.code_livre);
        ui_panneau_cle("Livre", valeur);
        snprintf(valeur, sizeof valeur, "%s (n° %d)", nom, rendu.numero_adherent);
        ui_panneau_cle("Adhérent", valeur);
        ui_panneau_cle("Prêt le", d_pret);
        ui_panneau_cle("Retour prévu le", d_prevue);
        ui_panneau_cle("Rendu le", d_rendu);
        if (retard > 0) {
            snprintf(retard_txt, sizeof retard_txt, "%d jour(s) de retard", retard);
            const char *segs[3];
            const char *styles[3];
            char cle[64];
            ui_completer("Retard", 20, 0, cle, sizeof cle);
            segs[0] = cle; styles[0] = ui_or();
            segs[1] = ": "; styles[1] = ui_gris();
            segs[2] = retard_txt; styles[2] = ui_rouge();
            ui_panneau_segments(segs, styles, 3);
        } else {
            const char *segs[3];
            const char *styles[3];
            char cle[64];
            ui_completer("Retard", 20, 0, cle, sizeof cle);
            segs[0] = cle; styles[0] = ui_or();
            segs[1] = ": "; styles[1] = ui_gris();
            segs[2] = "Aucun retard"; styles[2] = ui_vert();
            ui_panneau_segments(segs, styles, 3);
        }
        ui_formater_euros(amende, montant, sizeof montant);
        if (retard > 0)
            snprintf(valeur, sizeof valeur, "%s  (à régler)", montant);
        else
            snprintf(valeur, sizeof valeur, "%s", montant);
        {
            const char *segs[3];
            const char *styles[3];
            char cle[64];
            ui_completer("Amende", 20, 0, cle, sizeof cle);
            segs[0] = cle; styles[0] = ui_or();
            segs[1] = ": "; styles[1] = ui_gris();
            segs[2] = valeur; styles[2] = retard > 0 ? ui_rouge() : ui_vert();
            ui_panneau_segments(segs, styles, 3);
        }
        ui_panneau_fin();
    }
    ui_pause();
}

void prets_prolonger(void)
{
    int id, r;
    Pret res;
    char msg[256];

    ui_effacer_ecran();
    ui_entete_compact();
    ui_section("PROLONGER UN PRÊT");
    ui_info("Un prêt ne peut être prolongé qu'une seule fois, et jamais s'il est en retard.");
    afficher_table_actifs();
    printf("\n");
    if (pret_actifs() == 0) {
        ui_pause();
        return;
    }
    if (!ui_saisir_entier("Numéro du prêt à prolonger", 1, 999999999, &id)) {
        ui_pause();
        return;
    }
    r = pret_prolonger(id, &res, msg, sizeof msg);
    if (r != PRET_OK) {
        ui_erreur("%s", msg);
        ui_pause();
        return;
    }
    sauver_pret();
    ui_succes("%s", msg);
    {
        char titre[160], nom[96], ancienne[16], nouvelle[16], id_txt[16], valeur[192];
        Date avant = date_ajouter_jours(res.date_retour_prevue, -config_get()->duree_prolongation);

        texte_livre(res.code_livre, titre, sizeof titre);
        adherent_nom_complet(res.numero_adherent, nom, sizeof nom);
        date_formater(avant, ancienne, sizeof ancienne);
        date_formater(res.date_retour_prevue, nouvelle, sizeof nouvelle);
        snprintf(id_txt, sizeof id_txt, "%d", res.id_pret);

        ui_panneau_debut("PROLONGATION ENREGISTRÉE");
        ui_panneau_cle("N° du prêt", id_txt);
        snprintf(valeur, sizeof valeur, "%s (code %d)", titre, res.code_livre);
        ui_panneau_cle("Livre", valeur);
        snprintf(valeur, sizeof valeur, "%s (n° %d)", nom, res.numero_adherent);
        ui_panneau_cle("Adhérent", valeur);
        ui_panneau_cle("Ancienne date", ancienne);
        ui_panneau_cle("Nouvelle date", nouvelle);
        ui_panneau_cle("Prolongation", "1 / 1 utilisée (définitive)");
        ui_panneau_fin();
    }
    ui_pause();
}

void prets_menu_suivi(void)
{
    int choix;
    for (;;) {
        ui_effacer_ecran();
        ui_entete_compact();
        ui_section("PRÊTS EN COURS / RETARDS / ÉCHÉANCES");
        ui_panneau_debut("SUIVI DES PRÊTS");
        ui_panneau_item("1", "Tous les prêts en cours", "Jours restants, classés par date de retour");
        ui_panneau_item("2", "Prêts en retard", "Jours de retard et amendes potentielles");
        ui_panneau_item("3", "Échéances proches", "Prêts à rendre dans 3 jours ou moins");
        ui_panneau_item("4", "Prêts terminés", "Historique des retours");
        ui_panneau_item("5", "Alertes du jour", "Résumé des retards et échéances");
        ui_panneau_item("0", "Retour au menu principal", "");
        ui_panneau_fin();

        if (!ui_saisir_entier("Votre choix", 0, 5, &choix))
            return;
        switch (choix) {
        case 1:
            ui_effacer_ecran();
            ui_entete_compact();
            ui_section("PRÊTS EN COURS");
            afficher_table_actifs();
            ui_pause();
            break;
        case 2:
            ui_effacer_ecran();
            ui_entete_compact();
            ui_section("PRÊTS EN RETARD");
            lister_retards();
            ui_pause();
            break;
        case 3:
            ui_effacer_ecran();
            ui_entete_compact();
            ui_section("ÉCHÉANCES PROCHES (3 JOURS OU MOINS)");
            lister_echeances();
            ui_pause();
            break;
        case 4:
            ui_effacer_ecran();
            ui_entete_compact();
            ui_section("PRÊTS TERMINÉS");
            lister_termines();
            ui_pause();
            break;
        case 5:
            ui_effacer_ecran();
            ui_entete_compact();
            ui_section("ALERTES DU JOUR");
            prets_afficher_alertes();
            ui_pause();
            break;
        case 0:
            return;
        }
    }
}

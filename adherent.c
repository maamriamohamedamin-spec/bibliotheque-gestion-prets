#include "adherent.h"
#include "fichier.h"
#include "pret.h"
#include "ui.h"

#include <ctype.h>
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

/* ------------------------------------------------------------------ */
/* Interface : gestion des adhérents                                   */
/* ------------------------------------------------------------------ */

static int sauver(void)
{
    if (fichier_sauvegarder_tout() != 0) {
        ui_erreur("Échec de l'enregistrement des données sur le disque.");
        return -1;
    }
    return 0;
}

static int telephone_valide(const char *tel)
{
    size_t i, longueur = strlen(tel);
    int chiffres = 0;

    if (longueur == 0)
        return 1; /* le téléphone est facultatif */
    if (longueur >= TELEPHONE_MAX)
        return 0;
    for (i = 0; i < longueur; i++) {
        unsigned char c = (unsigned char)tel[i];
        if (isdigit(c))
            chiffres++;
        else if (c != '+' && c != '-' && c != ' ' && c != '.' && c != '(' && c != ')')
            return 0;
    }
    return chiffres > 0;
}

static void adherents_afficher(void)
{
    static const UiColonne cols[6] = {
        {"N°", 4, 0}, {"Nom", 21, 0}, {"Téléphone", 11, 0},
        {"Inscription", 11, 0}, {"Prêts en cours", 14, 1}, {"Statut", 16, 0}};
    char terme[64], num_txt[16], date_txt[16], nb_txt[16], nom[96];
    int *numeros;
    int n, i;

    ui_section("ADHÉRENTS");
    ui_info("Recherche par numéro, nom ou prénom (Entrée pour tout afficher).");
    if (!ui_saisir_texte("Recherche", terme, sizeof terme, 0))
        return;

    numeros = (int *)malloc((size_t)(adherent_nb() > 0 ? adherent_nb() : 1) * sizeof(int));
    if (numeros == NULL) {
        ui_erreur("Mémoire insuffisante.");
        return;
    }
    n = adherent_rechercher(terme, numeros, adherent_nb());

    if (terme[0] != '\0')
        printf("\n  %s%d adhérent(s) trouvé(s) pour « %s »%s\n", ui_gris(), n, terme, ui_reset());
    else
        printf("\n  %s%d adhérent(s) inscrit(s)%s\n", ui_gris(), n, ui_reset());

    ui_tableau_entete(cols, 6);
    for (i = 0; i < n; i++) {
        const Adherent *a = adherent_trouver(numeros[i]);
        const char *cellules[6];
        const char *styles[6] = {NULL, NULL, NULL, NULL, NULL, NULL};
        if (a == NULL)
            continue;
        snprintf(num_txt, sizeof num_txt, "%d", a->numero);
        snprintf(nom, sizeof nom, "%s %s", a->prenom, a->nom);
        date_formater(a->date_inscription, date_txt, sizeof date_txt);
        snprintf(nb_txt, sizeof nb_txt, "%d", pret_actifs_adherent(a->numero));
        cellules[0] = num_txt;
        cellules[1] = nom;
        cellules[2] = a->telephone[0] ? a->telephone : "—";
        cellules[3] = date_txt;
        cellules[4] = nb_txt;
        styles[0] = ui_or();
        if (pret_adherent_en_retard(a->numero) > 0) {
            cellules[5] = "En retard";
            styles[5] = ui_rouge();
        } else {
            cellules[5] = "À jour";
            styles[5] = ui_vert();
        }
        ui_tableau_ligne(cols, 6, cellules, styles);
    }
    if (n == 0)
        ui_tableau_message(cols, 6, "Aucun adhérent ne correspond à cette recherche.");
    ui_tableau_pied(cols, 6);
    free(numeros);
    ui_pause();
}

static void adherents_ajouter(void)
{
    Adherent a;
    char msg[200];
    int numero;

    memset(&a, 0, sizeof a);
    ui_section("INSCRIRE UN ADHÉRENT");
    ui_info("La date d'inscription est fixée automatiquement à aujourd'hui.");

    for (;;) {
        if (!ui_saisir_entier("Numéro d'adhérent", 1, 999999, &numero))
            return;
        if (adherent_trouver(numero) != NULL)
            ui_erreur("Ce numéro existe déjà. Choisissez un autre numéro.");
        else
            break;
    }
    a.numero = numero;
    if (!ui_saisir_texte("Nom *", a.nom, sizeof a.nom, 1))
        return;
    if (!ui_saisir_texte("Prénom *", a.prenom, sizeof a.prenom, 1))
        return;
    for (;;) {
        if (!ui_saisir_texte("Téléphone (facultatif)", a.telephone, sizeof a.telephone, 0))
            return;
        if (telephone_valide(a.telephone))
            break;
        ui_erreur("Téléphone invalide : chiffres, espaces, + - . ( ) uniquement (14 caractères max).");
    }
    a.date_inscription = date_du_jour();

    if (adherent_ajouter(&a) != 0) {
        ui_erreur("Impossible d'inscrire l'adhérent (mémoire insuffisante ou numéro déjà utilisé).");
        return;
    }
    sauver();
    snprintf(msg, sizeof msg, "Inscription enregistrée : %s %s (n° %d).", a.prenom, a.nom, a.numero);
    ui_succes("%s", msg);
}

static void adherents_modifier(void)
{
    int numero;
    Adherent mods;
    const Adherent *a;

    ui_section("MODIFIER UN ADHÉRENT");
    if (!ui_saisir_entier("Numéro de l'adhérent à modifier", 1, 999999, &numero))
        return;
    a = adherent_trouver(numero);
    if (a == NULL) {
        ui_erreur("Aucun adhérent ne porte le numéro %d.", numero);
        return;
    }
    ui_panneau_debut("ADHÉRENT SÉLECTIONNÉ");
    ui_panneau_cle("Nom", a->nom);
    ui_panneau_cle("Prénom", a->prenom);
    ui_panneau_cle("Téléphone", a->telephone[0] ? a->telephone : "—");
    ui_panneau_fin();
    ui_info("Appuyez sur Entrée pour conserver une valeur.");

    mods = *a;
    if (!ui_saisir_texte_defaut("Nom", mods.nom, sizeof mods.nom, a->nom))
        return;
    if (!ui_saisir_texte_defaut("Prénom", mods.prenom, sizeof mods.prenom, a->prenom))
        return;
    for (;;) {
        if (!ui_saisir_texte_defaut("Téléphone", mods.telephone, sizeof mods.telephone, a->telephone))
            return;
        if (telephone_valide(mods.telephone))
            break;
        ui_erreur("Téléphone invalide : chiffres, espaces, + - . ( ) uniquement (14 caractères max).");
    }
    if (adherent_modifier(numero, &mods) != 0) {
        ui_erreur("La modification de l'adhérent a échoué.");
        return;
    }
    sauver();
    ui_succes("Adhérent n° %d modifié avec succès.", numero);
}

static void adherents_supprimer(void)
{
    int numero, actifs;
    const Adherent *a;
    char nom[96];

    ui_section("SUPPRIMER UN ADHÉRENT");
    if (!ui_saisir_entier("Numéro de l'adhérent à supprimer", 1, 999999, &numero))
        return;
    a = adherent_trouver(numero);
    if (a == NULL) {
        ui_erreur("Aucun adhérent ne porte le numéro %d.", numero);
        return;
    }
    actifs = pret_actifs_adherent(numero);
    if (actifs > 0) {
        ui_erreur("Suppression interdite : %s %s a un prêt en cours (%d).", a->prenom, a->nom, actifs);
        return;
    }
    snprintf(nom, sizeof nom, "%s %s", a->prenom, a->nom);
    printf("  %sAdhérent :%s %s%d — %s%s\n", ui_gris(), ui_reset(), ui_or(), a->numero, nom, ui_reset());
    if (!ui_confirmer("Supprimer définitivement cet adhérent ?")) {
        ui_info("Suppression annulée.");
        return;
    }
    if (adherent_supprimer(numero) != 0) {
        ui_erreur("La suppression de l'adhérent a échoué.");
        return;
    }
    sauver();
    ui_succes("Adhérent supprimé.");
}

static void adherents_historique(void)
{
    int numero;
    const Adherent *a;
    char nom[96];

    ui_section("HISTORIQUE DES PRÊTS");
    if (!ui_saisir_entier("Numéro de l'adhérent", 1, 999999, &numero))
        return;
    a = adherent_trouver(numero);
    if (a == NULL) {
        ui_erreur("Aucun adhérent ne porte le numéro %d.", numero);
        return;
    }
    snprintf(nom, sizeof nom, "%s %s", a->prenom, a->nom);
    pret_afficher_historique_adherent(numero);
    ui_pause();
}

void menu_adherents(void)
{
    int choix;
    for (;;) {
        ui_effacer_ecran();
        ui_nav("Adhérents");
        ui_section("GESTION DES ADHÉRENTS");
        ui_panneau_debut("ADHÉRENTS");
        ui_panneau_item("1", "Afficher / rechercher les adhérents", "Liste, prêts en cours et statut");
        ui_panneau_item("2", "Inscrire un adhérent", "Numéro, nom, prénom, téléphone");
        ui_panneau_item("3", "Modifier un adhérent", "Mise à jour de la fiche adhérent");
        ui_panneau_item("4", "Supprimer un adhérent", "Interdit si un prêt est en cours");
        ui_panneau_item("5", "Historique des prêts d'un adhérent", "Tous les prêts, en cours et terminés");
        ui_panneau_item("0", "Retour au menu principal", "");
        ui_panneau_fin();
        ui_pied();

        if (!ui_saisir_entier("Votre choix", 0, 5, &choix))
            return;
        switch (choix) {
        case 1:
            ui_effacer_ecran();
            ui_nav("Adhérents");
            adherents_afficher();
            break;
        case 2:
            ui_effacer_ecran();
            ui_nav("Adhérents");
            adherents_ajouter();
            ui_pause();
            break;
        case 3:
            ui_effacer_ecran();
            ui_nav("Adhérents");
            adherents_modifier();
            ui_pause();
            break;
        case 4:
            ui_effacer_ecran();
            ui_nav("Adhérents");
            adherents_supprimer();
            ui_pause();
            break;
        case 5:
            ui_effacer_ecran();
            ui_nav("Adhérents");
            adherents_historique();
            break;
        case 0:
            return;
        }
    }
}

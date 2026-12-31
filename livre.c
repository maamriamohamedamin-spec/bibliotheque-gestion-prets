#include "livre.h"
#include "fichier.h"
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

/* ------------------------------------------------------------------ */
/* Interface : gestion des livres                                      */
/* ------------------------------------------------------------------ */

static int sauver(void)
{
    livre_synchroniser_disponibles();
    if (fichier_sauvegarder_tout() != 0) {
        ui_erreur("Échec de l'enregistrement des données sur le disque.");
        return -1;
    }
    return 0;
}

static void livres_afficher(void)
{
    static const UiColonne cols[6] = {
        {"Code", 4, 0}, {"Titre", 25, 0}, {"Auteur", 18, 0},
        {"Catégorie", 12, 0}, {"Année", 5, 0}, {"État", 15, 0}};
    char terme[64];
    char code_txt[16], annee_txt[16], etat[32];
    int *codes;
    int n, i;

    ui_section("CATALOGUE DES LIVRES");
    ui_info("Recherche par code, titre ou auteur (Entrée pour tout afficher).");
    ui_info("État : Disponible (x/y) ou Prêté (0/y).");
    if (!ui_saisir_texte("Recherche", terme, sizeof terme, 0))
        return;

    codes = (int *)malloc((size_t)(livre_nb() > 0 ? livre_nb() : 1) * sizeof(int));
    if (codes == NULL) {
        ui_erreur("Mémoire insuffisante.");
        return;
    }
    n = livre_rechercher(terme, codes, livre_nb());

    if (terme[0] != '\0')
        printf("\n  %s%d livre(s) trouvé(s) pour « %s »%s\n", ui_gris(), n, terme, ui_reset());
    else
        printf("\n  %s%d livre(s) au catalogue%s\n", ui_gris(), n, ui_reset());

    ui_tableau_entete(cols, 6);
    for (i = 0; i < n; i++) {
        const Livre *l = livre_trouver(codes[i]);
        int dispo;
        const char *cellules[6];
        const char *styles[6] = {NULL, NULL, NULL, NULL, NULL, NULL};
        if (l == NULL)
            continue;
        dispo = livre_disponibles(l);
        snprintf(code_txt, sizeof code_txt, "%d", l->code);
        snprintf(annee_txt, sizeof annee_txt, "%d", l->annee > 0 ? l->annee : 0);
        if (dispo > 0) {
            snprintf(etat, sizeof etat, "Disponible %d/%d", dispo, l->nb_exemplaires);
            styles[5] = ui_vert();
        } else {
            snprintf(etat, sizeof etat, "Prêté 0/%d", l->nb_exemplaires);
            styles[5] = ui_jaune();
        }
        cellules[0] = code_txt;
        cellules[1] = l->titre;
        cellules[2] = l->auteur;
        cellules[3] = l->categorie[0] ? l->categorie : "—";
        cellules[4] = annee_txt;
        cellules[5] = etat;
        styles[0] = ui_or();
        ui_tableau_ligne(cols, 6, cellules, styles);
    }
    if (n == 0)
        ui_tableau_message(cols, 6, "Aucun livre ne correspond à cette recherche.");
    ui_tableau_pied(cols, 6);
    free(codes);
    ui_pause();
}

static void livres_ajouter(void)
{
    Livre l;
    char msg[160];
    int code;

    memset(&l, 0, sizeof l);
    ui_section("AJOUTER UN LIVRE");
    ui_info("Les champs titre, auteur et code sont obligatoires.");

    for (;;) {
        if (!ui_saisir_entier("Code du livre", 1, 999999, &code))
            return;
        if (livre_trouver(code) != NULL)
            ui_erreur("Ce code existe déjà. Choisissez un autre code.");
        else
            break;
    }
    l.code = code;
    if (!ui_saisir_texte("Titre *", l.titre, sizeof l.titre, 1))
        return;
    if (!ui_saisir_texte("Auteur *", l.auteur, sizeof l.auteur, 1))
        return;
    if (!ui_saisir_texte("Catégorie (Entrée = Divers)", l.categorie, sizeof l.categorie, 0))
        return;
    if (l.categorie[0] == '\0')
        snprintf(l.categorie, sizeof l.categorie, "Divers");
    if (!ui_saisir_entier("Année", 1000, 2100, &l.annee))
        return;
    if (!ui_saisir_entier("Nombre d'exemplaires", 1, 999, &l.nb_exemplaires))
        return;
    l.nb_disponibles = l.nb_exemplaires;

    if (livre_ajouter(&l) != 0) {
        ui_erreur("Impossible d'ajouter le livre (mémoire insuffisante ou code déjà utilisé).");
        return;
    }
    sauver();
    snprintf(msg, sizeof msg, "Livre « %s » ajouté au catalogue (code %d, %d exemplaire(s)).", l.titre, l.code, l.nb_exemplaires);
    ui_succes("%s", msg);
}

static void livres_modifier(void)
{
    int code, actifs;
    Livre mods;
    const Livre *l;
    char message[160];

    ui_section("MODIFIER UN LIVRE");
    if (!ui_saisir_entier("Code du livre à modifier", 1, 999999, &code))
        return;
    l = livre_trouver(code);
    if (l == NULL) {
        ui_erreur("Aucun livre ne porte le code %d.", code);
        return;
    }
    ui_panneau_debut("LIVRE SÉLECTIONNÉ");
    ui_panneau_cle("Titre", l->titre);
    ui_panneau_cle("Auteur", l->auteur);
    {
        char categorie[64], annee[16], ex[16], ligne[96];
        snprintf(categorie, sizeof categorie, "%s", l->categorie[0] ? l->categorie : "—");
        snprintf(annee, sizeof annee, "%d", l->annee);
        snprintf(ex, sizeof ex, "%d", l->nb_exemplaires);
        ui_panneau_cle("Catégorie", categorie);
        ui_panneau_cle("Année", annee);
        snprintf(ligne, sizeof ligne, "%s exemplaire(s), %d prêté(s)", ex, pret_actifs_livre(code));
        ui_panneau_cle("Exemplaires", ligne);
    }
    ui_panneau_fin();
    ui_info("Appuyez sur Entrée pour conserver une valeur.");

    mods = *l;
    if (!ui_saisir_texte_defaut("Titre", mods.titre, sizeof mods.titre, l->titre))
        return;
    if (!ui_saisir_texte_defaut("Auteur", mods.auteur, sizeof mods.auteur, l->auteur))
        return;
    if (!ui_saisir_texte_defaut("Catégorie", mods.categorie, sizeof mods.categorie, l->categorie))
        return;
    if (!ui_saisir_entier_defaut("Année", 1000, 2100, l->annee, &mods.annee))
        return;
    actifs = pret_actifs_livre(code);
    for (;;) {
        if (!ui_saisir_entier_defaut("Nombre d'exemplaires", 1, 999, l->nb_exemplaires, &mods.nb_exemplaires))
            return;
        if (mods.nb_exemplaires < actifs) {
            ui_erreur("Impossible : %d exemplaire(s) sont actuellement prêtés.", actifs);
            continue;
        }
        break;
    }
    if (mods.categorie[0] == '\0')
        snprintf(mods.categorie, sizeof mods.categorie, "Divers");
    if (livre_modifier(code, &mods) != 0) {
        ui_erreur("La modification du livre a échoué.");
        return;
    }
    sauver();
    snprintf(message, sizeof message, "Livre n° %d modifié avec succès.", code);
    ui_succes("%s", message);
}

static void livres_supprimer(void)
{
    int code, actifs;
    const Livre *l;
    char question[200];

    ui_section("SUPPRIMER UN LIVRE");
    if (!ui_saisir_entier("Code du livre à supprimer", 1, 999999, &code))
        return;
    l = livre_trouver(code);
    if (l == NULL) {
        ui_erreur("Aucun livre ne porte le code %d.", code);
        return;
    }
    actifs = pret_actifs_livre(code);
    if (actifs > 0) {
        ui_erreur("Suppression interdite : « %s » est actuellement prêté (%d exemplaire(s) en prêt).", l->titre, actifs);
        return;
    }
    printf("  %sLivre :%s %s%d — %s%s (%s)%s\n", ui_gris(), ui_reset(), ui_or(), l->code, l->titre, ui_reset(), l->auteur, ui_reset());
    snprintf(question, sizeof question, "Supprimer définitivement ce livre ?");
    if (!ui_confirmer(question)) {
        ui_info("Suppression annulée.");
        return;
    }
    if (livre_supprimer(code) != 0) {
        ui_erreur("La suppression du livre a échoué.");
        return;
    }
    sauver();
    ui_succes("Livre supprimé du catalogue.");
}

void menu_livres(void)
{
    int choix;
    for (;;) {
        ui_effacer_ecran();
        ui_nav("Livres");
        ui_section("GESTION DES LIVRES");
        ui_panneau_debut("CATALOGUE DES LIVRES");
        ui_panneau_item("1", "Afficher / rechercher les livres", "Liste et état de disponibilité");
        ui_panneau_item("2", "Ajouter un livre", "Code, titre, auteur, catégorie, année, exemplaires");
        ui_panneau_item("3", "Modifier un livre", "Mise à jour des informations d'un livre");
        ui_panneau_item("4", "Supprimer un livre", "Interdit si un exemplaire est prêté");
        ui_panneau_item("0", "Retour au menu principal", "");
        ui_panneau_fin();
        ui_pied();

        if (!ui_saisir_entier("Votre choix", 0, 4, &choix))
            return;
        switch (choix) {
        case 1:
            ui_effacer_ecran();
            ui_nav("Livres");
            livres_afficher();
            break;
        case 2:
            ui_effacer_ecran();
            ui_nav("Livres");
            livres_ajouter();
            ui_pause();
            break;
        case 3:
            ui_effacer_ecran();
            ui_nav("Livres");
            livres_modifier();
            ui_pause();
            break;
        case 4:
            ui_effacer_ecran();
            ui_nav("Livres");
            livres_supprimer();
            ui_pause();
            break;
        case 0:
            return;
        }
    }
}

#include "stats.h"
#include "adherent.h"
#include "date_utils.h"
#include "livre.h"
#include "pret.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int cle;
    int nb;
} Compteur;

static int cmp_compteurs(const void *x, const void *y)
{
    const Compteur *a = (const Compteur *)x;
    const Compteur *b = (const Compteur *)y;
    if (a->nb != b->nb)
        return b->nb - a->nb;
    return (a->cle > b->cle) - (a->cle < b->cle);
}

static double total_amendes_potentielles(void)
{
    int i;
    double total = 0.0;
    for (i = 0; i < pret_nb(); i++) {
        const Pret *p = pret_get(i);
        if (!p->rendu)
            total += pret_amende(p);
    }
    return total;
}

static void afficher_top_livres(void)
{
    static const UiColonne cols[4] = {
        {"Rang", 4, 0}, {"Titre", 40, 0}, {"Auteur", 27, 0}, {"Prêts", 14, 1}};
    Compteur *compteurs;
    int i, n = 0, affiches;

    ui_section("LIVRES LES PLUS EMPRUNTÉS");
    compteurs = (Compteur *)malloc((size_t)(livre_nb() > 0 ? livre_nb() : 1) * sizeof(Compteur));
    if (compteurs == NULL) {
        ui_erreur("Mémoire insuffisante.");
        return;
    }
    for (i = 0; i < livre_nb(); i++) {
        const Livre *l = livre_get(i);
        int nb = pret_total_livre(l->code);
        if (nb > 0) {
            compteurs[n].cle = l->code;
            compteurs[n].nb = nb;
            n++;
        }
    }
    if (n == 0) {
        ui_info("Aucun prêt enregistré : pas encore de classement.");
        free(compteurs);
        return;
    }
    qsort(compteurs, (size_t)n, sizeof(Compteur), cmp_compteurs);
    affiches = n < 5 ? n : 5;

    ui_tableau_entete(cols, 4);
    for (i = 0; i < affiches; i++) {
        const Livre *l = livre_trouver(compteurs[i].cle);
        char rang[16], nb_txt[16], titre[160], auteur[160];
        const char *cellules[4];
        const char *styles[4] = {NULL, NULL, NULL, NULL};

        snprintf(rang, sizeof rang, "%d", i + 1);
        snprintf(nb_txt, sizeof nb_txt, "%d", compteurs[i].nb);
        if (l != NULL) {
            snprintf(titre, sizeof titre, "%s", l->titre);
            snprintf(auteur, sizeof auteur, "%s", l->auteur);
        } else {
            snprintf(titre, sizeof titre, "Livre #%d (supprimé)", compteurs[i].cle);
            snprintf(auteur, sizeof auteur, "—");
        }
        styles[0] = i == 0 ? ui_or_clair() : ui_or();
        styles[3] = ui_vert();
        cellules[0] = rang;
        cellules[1] = titre;
        cellules[2] = auteur;
        cellules[3] = nb_txt;
        ui_tableau_ligne(cols, 4, cellules, styles);
    }
    ui_tableau_pied(cols, 4);
    free(compteurs);
}

static void afficher_top_adherents(void)
{
    static const UiColonne cols[4] = {
        {"Rang", 4, 0}, {"Adhérent", 51, 0}, {"En cours", 15, 1}, {"Total prêts", 15, 1}};
    Compteur *compteurs;
    int i, n = 0, affiches;

    ui_section("ADHÉRENTS LES PLUS ACTIFS");
    compteurs = (Compteur *)malloc((size_t)(adherent_nb() > 0 ? adherent_nb() : 1) * sizeof(Compteur));
    if (compteurs == NULL) {
        ui_erreur("Mémoire insuffisante.");
        return;
    }
    for (i = 0; i < adherent_nb(); i++) {
        const Adherent *a = adherent_get(i);
        int nb = pret_total_adherent(a->numero);
        if (nb > 0) {
            compteurs[n].cle = a->numero;
            compteurs[n].nb = nb;
            n++;
        }
    }
    if (n == 0) {
        ui_info("Aucun prêt enregistré : pas encore de classement.");
        free(compteurs);
        return;
    }
    qsort(compteurs, (size_t)n, sizeof(Compteur), cmp_compteurs);
    affiches = n < 5 ? n : 5;

    ui_tableau_entete(cols, 4);
    for (i = 0; i < affiches; i++) {
        char rang[16], nom[128], en_cours[16], total[16];
        const char *cellules[4];
        const char *styles[4] = {NULL, NULL, NULL, NULL};

        snprintf(rang, sizeof rang, "%d", i + 1);
        adherent_nom_complet(compteurs[i].cle, nom, sizeof nom);
        snprintf(en_cours, sizeof en_cours, "%d", pret_actifs_adherent(compteurs[i].cle));
        snprintf(total, sizeof total, "%d", compteurs[i].nb);
        styles[0] = i == 0 ? ui_or_clair() : ui_or();
        styles[3] = ui_vert();
        cellules[0] = rang;
        cellules[1] = nom;
        cellules[2] = en_cours;
        cellules[3] = total;
        ui_tableau_ligne(cols, 4, cellules, styles);
    }
    ui_tableau_pied(cols, 4);
    free(compteurs);
}

static void afficher_prets_par_mois(void)
{
    static const int LARGEUR_BARRE = 42;
    Date aujourd_hui = date_du_jour();
    int mois_courant = aujourd_hui.annee * 12 + (aujourd_hui.mois - 1);
    int compte[12];
    int i, maxi = 0;

    ui_section("PRÊTS PAR MOIS (12 DERNIERS MOIS)");
    for (i = 0; i < 12; i++) {
        int index = mois_courant - 11 + i;
        int annee = index / 12;
        int mois = index % 12 + 1;
        int j;
        compte[i] = 0;
        for (j = 0; j < pret_nb(); j++) {
            const Pret *p = pret_get(j);
            if (p->date_pret.annee == annee && p->date_pret.mois == mois)
                compte[i]++;
        }
        if (compte[i] > maxi)
            maxi = compte[i];
    }
    for (i = 0; i < 12; i++) {
        int index = mois_courant - 11 + i;
        int annee = index / 12;
        int mois = index % 12 + 1;
        char etiquette[32], nombre[16], label[32];
        int longueur = 0, k;
        int est_courant = (i == 11);

        snprintf(etiquette, sizeof etiquette, "%s %04d", date_mois_abrege(mois), annee);
        ui_completer(etiquette, 11, 0, label, sizeof label);
        if (compte[i] > 0 && maxi > 0)
            longueur = (compte[i] * LARGEUR_BARRE + maxi - 1) / maxi;
        if (compte[i] > 0 && longueur < 1)
            longueur = 1;
        snprintf(nombre, sizeof nombre, "%d", compte[i]);

        printf("  %s%s%s%s ", est_courant ? ui_gras() : "", est_courant ? ui_or_clair() : ui_gris(), label, ui_reset());
        printf("%s", est_courant ? ui_or_clair() : ui_or());
        for (k = 0; k < longueur; k++)
            printf("█");
        printf("%s", ui_reset());
        for (k = longueur; k < LARGEUR_BARRE; k++)
            putchar(' ');
        printf("  %s%s%3s%s\n", est_courant ? ui_gras() : "", compte[i] > 0 ? ui_texte() : ui_gris(), nombre, ui_reset());
    }
    if (maxi == 0)
        ui_info("Aucun prêt enregistré sur les 12 derniers mois.");
}

void menu_statistiques(void)
{
    char v_prets[16], v_cours[16], v_retards[16], v_amendes[32];

    ui_effacer_ecran();
    ui_entete_compact();
    ui_section("STATISTIQUES");
    snprintf(v_prets, sizeof v_prets, "%d", pret_nb());
    snprintf(v_cours, sizeof v_cours, "%d", pret_actifs());
    snprintf(v_retards, sizeof v_retards, "%d", pret_compter_retards());
    ui_formater_euros(total_amendes_potentielles(), v_amendes, sizeof v_amendes);
    {
        const char *titres[] = {"PRÊTS", "EN COURS", "EN RETARD", "AMENDES"};
        const char *valeurs[] = {v_prets, v_cours, v_retards, v_amendes};
        const char *legendes[] = {"enregistrés", "actifs", "actifs", "potentielles"};
        const char *styles[] = {ui_or(), ui_bleu(), ui_rouge(), ui_jaune()};
        ui_cartes(titres, valeurs, legendes, styles, 4);
    }
    afficher_top_livres();
    afficher_top_adherents();
    afficher_prets_par_mois();
    ui_pause();
}

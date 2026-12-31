#include "config.h"
#include "fichier.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>

static Config g_config = {14, 3, 7, 0.5};

void config_defaut(void)
{
    g_config.duree_pret = 14;
    g_config.max_prets = 3;
    g_config.duree_prolongation = 7;
    g_config.amende_jour = 0.5;
}

Config *config_get(void)
{
    return &g_config;
}

int config_valider(const Config *c, char *msg, size_t taille)
{
    if (c->duree_pret < 1 || c->duree_pret > 365) {
        if (msg) snprintf(msg, taille, "Durée de prêt invalide (1 à 365 jours).");
        return 0;
    }
    if (c->max_prets < 1 || c->max_prets > 50) {
        if (msg) snprintf(msg, taille, "Nombre maximum de prêts invalide (1 à 50).");
        return 0;
    }
    if (c->duree_prolongation < 1 || c->duree_prolongation > 365) {
        if (msg) snprintf(msg, taille, "Durée de prolongation invalide (1 à 365 jours).");
        return 0;
    }
    if (!(c->amende_jour >= 0.0 && c->amende_jour <= 1000.0)) {
        if (msg) snprintf(msg, taille, "Montant de l'amende invalide (0 à 1000 €).");
        return 0;
    }
    return 1;
}

static void afficher_regles(void)
{
    char valeur[64], euro[32];
    Config *c = config_get();
    char duree[32], maxi[32], prol[32];

    ui_panneau_debut("RÈGLES DE GESTION APPLIQUÉES");
    snprintf(duree, sizeof duree, "%d jours", c->duree_pret);
    ui_panneau_cle("Durée de prêt", duree);
    snprintf(maxi, sizeof maxi, "%d prêt(s) simultané(s)", c->max_prets);
    ui_panneau_cle("Quota par adhérent", maxi);
    snprintf(prol, sizeof prol, "+ %d jours (une seule fois)", c->duree_prolongation);
    ui_panneau_cle("Prolongation", prol);
    ui_formater_euros(c->amende_jour, euro, sizeof euro);
    snprintf(valeur, sizeof valeur, "%s par jour de retard", euro);
    ui_panneau_cle("Amende", valeur);
    ui_panneau_fin();
}

static void modifier_parametres(void)
{
    Config nouveau = *config_get();
    char msg[160];

    ui_section("MODIFIER LES PARAMÈTRES");
    ui_info("Appuyez sur Entrée pour conserver la valeur actuelle.");
    if (!ui_saisir_entier_defaut("Durée de prêt (jours)", 1, 365, nouveau.duree_pret, &nouveau.duree_pret))
        return;
    if (!ui_saisir_entier_defaut("Prêts maximum par adhérent", 1, 50, nouveau.max_prets, &nouveau.max_prets))
        return;
    if (!ui_saisir_entier_defaut("Prolongation (jours)", 1, 365, nouveau.duree_prolongation, &nouveau.duree_prolongation))
        return;
    if (!ui_saisir_decimal_defaut("Amende par jour de retard (€)", 0.0, 1000.0, nouveau.amende_jour, &nouveau.amende_jour))
        return;
    if (!config_valider(&nouveau, msg, sizeof msg)) {
        ui_erreur("%s", msg);
        return;
    }
    *config_get() = nouveau;
    if (fichier_sauvegarder_tout() != 0) {
        ui_erreur("Échec de l'enregistrement des paramètres.");
        return;
    }
    ui_succes("Paramètres enregistrés. Ils s'appliquent aux nouveaux prêts.");
    afficher_regles();
}

static void reinitialiser_exemple(void)
{
    ui_section("RÉINITIALISER LES DONNÉES D'EXEMPLE");
    ui_avertissement("Toutes les données actuelles (livres, adhérents, prêts) seront remplacées.");
    if (!ui_confirmer("Remplacer toutes les données par les données d'exemple ?")) {
        ui_info("Réinitialisation annulée.");
        return;
    }
    fichier_charger_exemple();
    if (fichier_sauvegarder_tout() != 0) {
        ui_erreur("Échec de l'enregistrement des données.");
        return;
    }
    ui_succes("Données d'exemple rechargées (dates calculées par rapport à aujourd'hui).");
}

void menu_parametres(void)
{
    int choix;
    for (;;) {
        ui_effacer_ecran();
        ui_nav("Paramètres");
        ui_section("PARAMÈTRES");
        afficher_regles();
        printf("\n");
        ui_panneau_debut("MENU DES PARAMÈTRES");
        ui_panneau_item("1", "Modifier les paramètres", "Durée, quota, prolongation, amende");
        ui_panneau_item("2", "Réinitialiser les données d'exemple", "Restaure le jeu de données de démonstration");
        ui_panneau_item("0", "Retour au menu principal", "");
        ui_panneau_fin();
        ui_pied();

        if (!ui_saisir_entier("Votre choix", 0, 2, &choix))
            return;
        switch (choix) {
        case 1:
            modifier_parametres();
            ui_pause();
            break;
        case 2:
            reinitialiser_exemple();
            ui_pause();
            break;
        case 0:
            return;
        }
    }
}

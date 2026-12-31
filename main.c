#include "adherent.h"
#include "config.h"
#include "fichier.h"
#include "livre.h"
#include "pret.h"
#include "stats.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>

#define VERSION_APP "1.0"

static void afficher_aide(void)
{
    printf("Bibliothèque Municipale %s — Application de gestion des prêts de livres\n\n", VERSION_APP);
    printf("Usage : bibliotheque [options]\n\n");
    printf("Options :\n");
    printf("  --no-color     désactive les couleurs et l'effacement de l'écran\n");
    printf("  --version      affiche la version de l'application\n");
    printf("  --aide, -h     affiche cette aide\n\n");
    printf("Les données sont enregistrées dans le dossier « %s » du répertoire courant.\n", DOSSIER_DONNEES);
}

static void afficher_tableau_de_bord(int premiere_fois)
{
    char v_titres[16], v_adherents[16], v_prets[16], v_echeances[16], v_retards[16];
    const char *valeurs[5];
    const char *legendes[] = {"Titres au catalogue", "Adhérents inscrits", "Prêts en cours",
                              "Échéances sous 3 jours", "Prêts en retard"};
    const char *styles[] = {ui_texte(), ui_texte(), ui_texte(), ui_jaune(), ui_rouge()};

    if (premiere_fois)
        ui_banniere();
    ui_nav("Accueil");

    snprintf(v_titres, sizeof v_titres, "%d", livre_nb());
    snprintf(v_adherents, sizeof v_adherents, "%d", adherent_nb());
    snprintf(v_prets, sizeof v_prets, "%d", pret_actifs());
    snprintf(v_echeances, sizeof v_echeances, "%d", pret_compter_echeances(3));
    snprintf(v_retards, sizeof v_retards, "%d", pret_compter_retards());
    valeurs[0] = v_titres;
    valeurs[1] = v_adherents;
    valeurs[2] = v_prets;
    valeurs[3] = v_echeances;
    valeurs[4] = v_retards;

    printf("\n");
    ui_cartes(NULL, valeurs, legendes, styles, 5);
    prets_afficher_alertes();
    ui_atouts();
}

static void afficher_menu_principal(void)
{
    ui_panneau_debut("MENU PRINCIPAL");
    ui_panneau_item("1", "Gestion des livres", "Catalogue : ajouter, modifier, supprimer, rechercher");
    ui_panneau_item("2", "Gestion des adhérents", "Inscrire, modifier, rechercher, historique");
    ui_panneau_item("3", "Enregistrer un prêt", "Contrôles automatiques, retour calculé");
    ui_panneau_item("4", "Enregistrer un retour", "Restitution du livre et amende éventuelle");
    ui_panneau_item("5", "Prolonger un prêt", "Une seule prolongation, jamais en retard");
    ui_panneau_item("6", "Prêts en cours / retards / échéances", "Échéances, retards, prêts terminés");
    ui_panneau_item("7", "Statistiques", "Top livres, top adhérents, prêts par mois");
    ui_panneau_item("8", "Paramètres", "Durée, quota, prolongation, amende");
    ui_panneau_item("0", "Quitter", "Enregistrer et fermer l'application");
    ui_panneau_fin();
}

int main(int argc, char **argv)
{
    int sans_couleur = 0, etat, choix, premiere = 1, continuer = 1;
    const char *message_demarrage = NULL;
    int demarrage_alerte = 0;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--no-color") == 0 || strcmp(argv[i], "--sans-couleur") == 0) {
            sans_couleur = 1;
        } else if (strcmp(argv[i], "--aide") == 0 || strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            afficher_aide();
            return 0;
        } else if (strcmp(argv[i], "--version") == 0) {
            printf("Bibliothèque Municipale %s\n", VERSION_APP);
            return 0;
        } else {
            fprintf(stderr, "Option inconnue : %s (utilisez --aide)\n", argv[i]);
            return 1;
        }
    }

    ui_init(sans_couleur);
    livre_init();
    adherent_init();
    pret_init();
    config_defaut();

    etat = fichier_charger_tout();
    if (etat == 0) {
        fichier_charger_exemple();
        if (fichier_sauvegarder_tout() != 0)
            ui_erreur("Impossible de créer les fichiers de données dans « %s ».", DOSSIER_DONNEES);
        message_demarrage = "Premier lancement : un jeu de données d'exemple a été créé dans « data/ ».";
    } else if (etat < 0) {
        livre_vider();
        adherent_vider();
        pret_vider();
        fichier_charger_exemple();
        fichier_sauvegarder_tout();
        message_demarrage = "Fichiers de données illisibles : le jeu de données d'exemple a été rechargé.";
        demarrage_alerte = 1;
    }

    while (continuer) {
        ui_effacer_ecran();
        afficher_tableau_de_bord(premiere);
        if (premiere) {
            if (message_demarrage != NULL) {
                if (demarrage_alerte)
                    ui_avertissement("%s", message_demarrage);
                else
                    ui_info("%s", message_demarrage);
            }
        }
        afficher_menu_principal();
        ui_pied();

        if (!ui_saisir_entier("Votre choix", 0, 8, &choix))
            break; /* fin de la saisie (Ctrl+D / Ctrl+Z) */
        premiere = 0;

        switch (choix) {
        case 1: menu_livres(); break;
        case 2: menu_adherents(); break;
        case 3: prets_enregistrer_pret(); break;
        case 4: prets_enregistrer_retour(); break;
        case 5: prets_prolonger(); break;
        case 6: prets_menu_suivi(); break;
        case 7: menu_statistiques(); break;
        case 8: menu_parametres(); break;
        case 0: continuer = 0; break;
        }
    }

    livre_synchroniser_disponibles();
    if (fichier_sauvegarder_tout() != 0)
        ui_erreur("Échec de l'enregistrement des données à la fermeture.");

    ui_effacer_ecran();
    printf("\n");
    ui_panneau_debut("À BIENTÔT");
    ui_panneau_ligne("Merci d'avoir utilisé l'application de la Bibliothèque Municipale.");
    ui_panneau_ligne("Toutes les données sont enregistrées dans le dossier « data/ ».");
    ui_panneau_fin();
    printf("\n");

    ui_restaurer();
    pret_liberer();
    adherent_liberer();
    livre_liberer();
    return 0;
}

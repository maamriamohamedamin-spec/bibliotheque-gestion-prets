/* Tests unitaires : dates, catalogue, adhérents et règles de prêt.
   Compilation et exécution : make test */
#include "adherent.h"
#include "config.h"
#include "date_utils.h"
#include "livre.h"
#include "pret.h"

#include <stdio.h>
#include <string.h>

static int g_reussis = 0;
static int g_echecs = 0;

static void verifier(int condition, const char *description)
{
    if (condition) {
        g_reussis++;
        printf("  [OK]    %s\n", description);
    } else {
        g_echecs++;
        printf("  [ECHEC] %s\n", description);
    }
}

static int date_egale(Date a, int j, int m, int a2)
{
    return a.jour == j && a.mois == m && a.annee == a2;
}

static void test_dates(void)
{
    Date d;

    printf("\n== Dates (R4, R5, années bissextiles) ==\n");
    verifier(est_bissextile(2028) && !est_bissextile(2027) && !est_bissextile(1900) && est_bissextile(2000),
             "années bissextiles (2028, 2000 oui ; 2027, 1900 non)");
    verifier(date_valide(29, 2, 2028) && !date_valide(29, 2, 2027) && !date_valide(31, 4, 2026) && !date_valide(0, 1, 2026),
             "validation des dates (29/02/2028 valide, 29/02/2027 et 31/04/2026 invalides)");

    d = date_ajouter_jours(date_vide(), 10);
    (void)d;
    {
        Date base = {25, 12, 2026};
        verifier(date_egale(date_ajouter_jours(base, 14), 8, 1, 2027), "25/12/2026 + 14 jours = 08/01/2027 (changement d'année)");
        verifier(date_egale(date_ajouter_jours(base, 7), 1, 1, 2027), "25/12/2026 + 7 jours = 01/01/2027");
    }
    {
        Date bis = {25, 2, 2028};
        Date non_bis = {25, 2, 2027};
        verifier(date_egale(date_ajouter_jours(bis, 5), 1, 3, 2028), "25/02/2028 + 5 jours = 01/03/2028 (année bissextile)");
        verifier(date_egale(date_ajouter_jours(non_bis, 5), 2, 3, 2027), "25/02/2027 + 5 jours = 02/03/2027 (année non bissextile)");
        verifier(date_difference_jours(non_bis, date_ajouter_jours(bis, 5)) == 370, "différence 25/02/2027 → 01/03/2028 = 370 jours");
    }
    {
        Date a = {31, 12, 2026}, b = {1, 1, 2027};
        verifier(date_difference_jours(a, b) == 1, "31/12/2026 → 01/01/2027 = 1 jour");
        verifier(date_comparer(a, b) < 0 && date_comparer(b, a) > 0 && date_comparer(a, a) == 0, "comparaison de dates");
    }
    {
        char buf[32];
        Date d1 = {1, 1, 2027};
        date_formater(d1, buf, sizeof buf);
        verifier(strcmp(buf, "01/01/2027") == 0, "formatage JJ/MM/AAAA");
        date_formater_longue(d1, buf, sizeof buf);
        verifier(strcmp(buf, "vendredi 1er janvier 2027") == 0, "formatage long (1er janvier 2027)");
    }
}

static Livre livre_test(int code, const char *titre, int nb)
{
    Livre l;
    memset(&l, 0, sizeof l);
    l.code = code;
    snprintf(l.titre, sizeof l.titre, "%s", titre);
    snprintf(l.auteur, sizeof l.auteur, "Auteur Test");
    snprintf(l.categorie, sizeof l.categorie, "Essai");
    l.annee = 2020;
    l.nb_exemplaires = nb;
    l.nb_disponibles = nb;
    return l;
}

static Adherent adherent_test(int numero, const char *nom, const char *prenom)
{
    Adherent a;
    memset(&a, 0, sizeof a);
    a.numero = numero;
    snprintf(a.nom, sizeof a.nom, "%s", nom);
    snprintf(a.prenom, sizeof a.prenom, "%s", prenom);
    snprintf(a.telephone, sizeof a.telephone, "060000000%d", numero % 10);
    a.date_inscription = date_du_jour();
    return a;
}

static void test_livres_adherents(void)
{
    Livre l;
    Adherent a;
    int codes[10], n;

    printf("\n== Livres et adhérents (F1 à F9, R7) ==\n");
    livre_init();
    adherent_init();
    pret_init();
    config_defaut();

    l = livre_test(101, "Les Misérables", 2);
    verifier(livre_ajouter(&l) == 0, "ajout d'un livre");
    l = livre_test(101, "Doublon", 1);
    verifier(livre_ajouter(&l) == -1, "code de livre unique (doublon refusé)");
    l = livre_test(102, "L'Étranger", 1);
    livre_ajouter(&l);
    l = livre_test(103, "Le Petit Prince", 3);
    livre_ajouter(&l);
    verifier(livre_nb() == 3, "trois livres au catalogue");

    n = livre_rechercher("miserables", codes, 10);
    verifier(n == 1 && codes[0] == 101, "recherche insensible aux accents et à la casse (miserables → 101)");
    n = livre_rechercher("102", codes, 10);
    verifier(n == 1 && codes[0] == 102, "recherche par code");
    n = livre_rechercher("auteur test", codes, 10);
    verifier(n == 3, "recherche par auteur");
    n = livre_rechercher("introuvable", codes, 10);
    verifier(n == 0, "recherche sans résultat");

    a = adherent_test(1, "Ben Salah", "Amine");
    verifier(adherent_ajouter(&a) == 0, "ajout d'un adhérent");
    a = adherent_test(1, "Doublon", "Test");
    verifier(adherent_ajouter(&a) == -1, "numéro d'adhérent unique (doublon refusé)");
    a = adherent_test(2, "Trabelsi", "Sarra");
    adherent_ajouter(&a);
    a = adherent_test(3, "Gharbi", "Karim");
    adherent_ajouter(&a);
    n = adherent_rechercher("trabelsi", codes, 10);
    verifier(n == 1 && codes[0] == 2, "recherche d'un adhérent par nom");
    n = adherent_rechercher("3", codes, 10);
    verifier(n == 1 && codes[0] == 3, "recherche d'un adhérent par numéro");
}

static void test_prets(void)
{
    Pret cree, res;
    char msg[256];
    Date aujourd_hui = date_du_jour();
    Pret *p;

    printf("\n== Prêts, retours, prolongations (F10 à F17, R1 à R6) ==\n");
    /* Catalogue et adhérents définis dans test_livres_adherents. */

    /* R1 : le livre 102 n'a qu'un exemplaire. */
    verifier(pret_emprunter(102, 1, &cree, msg, sizeof msg) == PRET_OK, "prêt d'un livre disponible");
    verifier(cree.id_pret == 1 && cree.date_pret.jour == aujourd_hui.jour && cree.date_pret.mois == aujourd_hui.mois,
             "numéro de prêt attribué et date du jour enregistrée");
    verifier(date_difference_jours(cree.date_pret, cree.date_retour_prevue) == 14, "R4 : retour prévu = date du jour + 14 jours");
    verifier(livre_disponibles(livre_trouver(102)) == 0, "stock disponible décrémenté (0/1)");

    verifier(pret_emprunter(102, 2, &res, msg, sizeof msg) == PRET_ERR_INDISPONIBLE, "R1 : prêt refusé si tous les exemplaires sont sortis");
    verifier(strstr(msg, "indisponible") != NULL, "message explicite : livre indisponible");

    /* R2 : quota de 3 prêts simultanés (config par défaut). */
    verifier(pret_emprunter(101, 1, &res, msg, sizeof msg) == PRET_OK, "2e prêt simultané du même adhérent");
    verifier(pret_emprunter(103, 1, &res, msg, sizeof msg) == PRET_OK, "3e prêt simultané du même adhérent");
    verifier(pret_emprunter(101, 1, &res, msg, sizeof msg) == PRET_ERR_MAX, "R2 : 4e prêt refusé (quota de 3 atteint)");
    verifier(strstr(msg, "quota") != NULL, "message explicite : quota atteint");
    verifier(pret_actifs() == 3, "trois prêts actifs");

    /* R6 : prolongation unique. */
    verifier(pret_prolonger(2, &res, msg, sizeof msg) == PRET_OK, "prolongation d'un prêt en cours");
    verifier(res.prolonge == 1 && date_difference_jours(aujourd_hui, res.date_retour_prevue) == 21,
             "prolongation : +7 jours (retour prévu dans 21 jours)");
    verifier(pret_prolonger(2, &res, msg, sizeof msg) == PRET_ERR_DEJA_PROLONGE, "R6 : deuxième prolongation refusée");
    verifier(strstr(msg, "déjà été prolongé") != NULL, "message explicite : prêt déjà prolongé");

    /* R5 : retard simulé sur le prêt n° 3 (échéance repoussée de 6 jours dans le passé). */
    p = pret_trouver(3);
    p->date_retour_prevue = date_ajouter_jours(aujourd_hui, -6);
    verifier(pret_retard_jours(p) == 6, "R5 : prêt en retard de 6 jours détecté");
    verifier(pret_amende(p) == 3.0, "F17 : amende = 6 jours × 0,50 € = 3,00 €");
    verifier(pret_compter_retards() == 1 && pret_compter_echeances(3) == 0, "compteurs retards / échéances cohérents");
    verifier(pret_adherent_en_retard(1) == 1, "adhérent 1 signalé en retard");

    /* R3 : un adhérent en retard ne peut plus emprunter. */
    verifier(pret_emprunter(101, 1, &res, msg, sizeof msg) == PRET_ERR_RETARD, "R3 : prêt refusé à un adhérent en retard");
    verifier(strstr(msg, "retard") != NULL, "message explicite : adhérent en retard");

    /* Prolongation interdite en retard. */
    verifier(pret_prolonger(3, &res, msg, sizeof msg) == PRET_ERR_EN_RETARD, "prolongation refusée pour un prêt en retard");

    /* Suppressions interdites tant que le livre / l'adhérent a un prêt en cours. */
    verifier(livre_supprimer(102) == -2, "F3 : suppression du livre refusée (exemplaire prêté)");
    verifier(adherent_supprimer(1) == -2, "F7 : suppression de l'adhérent refusée (prêt en cours)");

    /* Retour du prêt en retard (n° 3) : amende calculée et livre libéré. */
    verifier(pret_rendre(3, &res, msg, sizeof msg) == PRET_OK, "F11 : retour d'un livre en retard");
    verifier(res.rendu == 1 && res.date_retour_reelle.jour == aujourd_hui.jour, "date de retour réelle enregistrée");
    verifier(strstr(msg, "6 jour(s) de retard") != NULL && strstr(msg, "3,00 €") != NULL,
             "retour en retard : jours de retard et amende (3,00 €) annoncés");
    verifier(pret_rendre(3, &res, msg, sizeof msg) == PRET_ERR_DEJA_RENDU, "un prêt déjà rendu ne peut pas être rendu deux fois");
    verifier(livre_disponibles(livre_trouver(103)) == 3, "livre de nouveau disponible après retour");
    verifier(pret_adherent_en_retard(1) == 0, "adhérent 1 n'est plus en retard");

    /* F15 : échéance proche. */
    p = pret_trouver(1);
    p->date_retour_prevue = date_ajouter_jours(aujourd_hui, 2);
    verifier(pret_compter_echeances(3) == 1 && pret_jours_restants(p) == 2, "F15 : échéance à 2 jours détectée");

    /* Après retour des prêts n° 1 et 2, le livre 102 et l'adhérent 1 peuvent être supprimés. */
    verifier(pret_rendre(1, &res, msg, sizeof msg) == PRET_OK, "retour à temps");
    verifier(strstr(msg, "Aucune amende") != NULL, "retour à temps : aucune amende");
    verifier(pret_rendre(2, &res, msg, sizeof msg) == PRET_OK, "retour du prêt prolongé (dans les délais)");
    verifier(pret_actifs() == 0, "plus aucun prêt actif");
    verifier(livre_supprimer(102) == 0 && adherent_supprimer(4) == -1, "suppression d'un livre libéré, numéro d'adhérent inconnu refusé");
    verifier(adherent_supprimer(1) == 0, "F7 : suppression d'un adhérent sans prêt en cours");
    /* Le prêt n° 1 reste dans l'historique mais son adhérent est supprimé. */
    verifier(pret_nb() == 3 && pret_trouver(1) != NULL, "l'historique des prêts est conservé");

    /* F19 : paramètres. */
    {
        Config c = *config_get();
        c.max_prets = 1;
        verifier(config_valider(&c, msg, sizeof msg) == 1, "paramètres valides acceptés");
        *config_get() = c;
        verifier(pret_emprunter(103, 2, &res, msg, sizeof msg) == PRET_OK, "prêt avec quota de 1");
        verifier(pret_emprunter(101, 2, &res, msg, sizeof msg) == PRET_ERR_MAX, "nouveau quota appliqué immédiatement (1 prêt max)");
        c.amende_jour = -1.0;
        verifier(config_valider(&c, msg, sizeof msg) == 0, "paramètres invalides refusés (amende négative)");
    }
}

int main(void)
{
    printf("===== TESTS UNITAIRES — BIBLIOTHÈQUE MUNICIPALE =====\n");
    test_dates();
    test_livres_adherents();
    test_prets();
    printf("\nRésultat : %d test(s) réussi(s), %d échec(s)\n", g_reussis, g_echecs);
    return g_echecs == 0 ? 0 : 1;
}

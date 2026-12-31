#include "fichier.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

#define CHEMIN_LIVRES     DOSSIER_DONNEES "/livres.dat"
#define CHEMIN_ADHERENTS  DOSSIER_DONNEES "/adherents.dat"
#define CHEMIN_PRETS      DOSSIER_DONNEES "/prets.dat"
#define CHEMIN_CONFIG     DOSSIER_DONNEES "/config.txt"
#define MAGIE_DONNEES     "BIBLIO1"
#define VERSION_DONNEES   1

/* En-tete commun aux fichiers binaires. */
typedef struct {
    char magie[8];
    int version;
    int nb;
} EnteteFichier;

/* ------------------------------------------------------------------ */
/* Utilitaires fichiers                                                */
/* ------------------------------------------------------------------ */

static int creer_dossier_donnees(void)
{
#ifdef _WIN32
    if (_mkdir(DOSSIER_DONNEES) == 0 || errno == EEXIST)
        return 0;
#else
    if (mkdir(DOSSIER_DONNEES, 0755) == 0 || errno == EEXIST)
        return 0;
#endif
    return -1;
}

static int fichier_existe(const char *chemin)
{
    FILE *f = fopen(chemin, "rb");
    if (f == NULL)
        return 0;
    fclose(f);
    return 1;
}

static int copier_fichier(const char *source, const char *destination)
{
    FILE *in = fopen(source, "rb");
    FILE *out;
    char tampon[8192];
    size_t n;
    int ok = 1;

    if (in == NULL)
        return -1;
    out = fopen(destination, "wb");
    if (out == NULL) {
        fclose(in);
        return -1;
    }
    while ((n = fread(tampon, 1, sizeof tampon, in)) > 0) {
        if (fwrite(tampon, 1, n, out) != n) {
            ok = 0;
            break;
        }
    }
    if (ferror(in))
        ok = 0;
    fclose(in);
    if (fclose(out) != 0)
        ok = 0;
    return ok ? 0 : -1;
}

static int remplacer_fichier(const char *source, const char *destination)
{
#ifdef _WIN32
    return MoveFileExA(source, destination, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1;
#else
    return rename(source, destination);
#endif
}

/* Copie de sauvegarde (.bak) puis écriture atomique via un fichier .tmp. */
static int preparer_ecriture(const char *chemin, char *tmp, size_t taille_tmp, char *bak, size_t taille_bak)
{
    if (creer_dossier_donnees() != 0)
        return -1;
    snprintf(tmp, taille_tmp, "%s.tmp", chemin);
    snprintf(bak, taille_bak, "%s.bak", chemin);
    if (fichier_existe(chemin))
        copier_fichier(chemin, bak);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Fichiers binaires : livres.dat, adherents.dat, prets.dat            */
/* ------------------------------------------------------------------ */

static int ecrire_donnees(const char *chemin, const void *tableau, int nb, size_t taille_element)
{
    char tmp[256], bak[256];
    EnteteFichier entete;
    FILE *f;
    int ok = 1;

    if (preparer_ecriture(chemin, tmp, sizeof tmp, bak, sizeof bak) != 0)
        return -1;
    f = fopen(tmp, "wb");
    if (f == NULL)
        return -1;
    memset(&entete, 0, sizeof entete);
    memcpy(entete.magie, MAGIE_DONNEES, strlen(MAGIE_DONNEES));
    entete.version = VERSION_DONNEES;
    entete.nb = nb;
    if (fwrite(&entete, sizeof entete, 1, f) != 1)
        ok = 0;
    if (ok && nb > 0 && tableau != NULL) {
        if (fwrite(tableau, taille_element, (size_t)nb, f) != (size_t)nb)
            ok = 0;
    }
    if (fclose(f) != 0)
        ok = 0;
    if (!ok) {
        remove(tmp);
        return -1;
    }
    if (remplacer_fichier(tmp, chemin) != 0) {
        remove(tmp);
        return -1;
    }
    return 0;
}

/* Retourne 0 si absent, 1 si lu, -1 si corrompu. */
static int lire_donnees(const char *chemin, void **tableau, int *nb, size_t taille_element, int nb_max)
{
    EnteteFichier entete;
    FILE *f;
    void *tab = NULL;

    *tableau = NULL;
    *nb = 0;
    f = fopen(chemin, "rb");
    if (f == NULL)
        return 0;
    if (fread(&entete, sizeof entete, 1, f) != 1 || memcmp(entete.magie, MAGIE_DONNEES, strlen(MAGIE_DONNEES)) != 0 ||
        entete.version != VERSION_DONNEES || entete.nb < 0 || entete.nb > nb_max) {
        fclose(f);
        return -1;
    }
    if (entete.nb > 0) {
        tab = malloc(taille_element * (size_t)entete.nb);
        if (tab == NULL) {
            fclose(f);
            return -1;
        }
        if (fread(tab, taille_element, (size_t)entete.nb, f) != (size_t)entete.nb) {
            free(tab);
            fclose(f);
            return -1;
        }
    }
    fclose(f);
    *tableau = tab;
    *nb = entete.nb;
    return 1;
}

/* Lecture avec repli sur la sauvegarde .bak en cas de fichier abime. */
static int lire_avec_sauvegarde(const char *chemin, void **tableau, int *nb, size_t taille_element, int nb_max)
{
    char bak[300];
    int r = lire_donnees(chemin, tableau, nb, taille_element, nb_max);
    if (r == -1) {
        snprintf(bak, sizeof bak, "%s.bak", chemin);
        r = lire_donnees(bak, tableau, nb, taille_element, nb_max);
    }
    return r;
}

static int charger_livres(void)
{
    void *tab = NULL;
    int nb = 0;
    int r = lire_avec_sauvegarde(CHEMIN_LIVRES, &tab, &nb, sizeof(Livre), LIVRE_MAX);
    if (r == 1) {
        if (livre_charger((const Livre *)tab, nb) != 0) {
            free(tab);
            return -1;
        }
    }
    free(tab);
    return r;
}

static int charger_adherents(void)
{
    void *tab = NULL;
    int nb = 0;
    int r = lire_avec_sauvegarde(CHEMIN_ADHERENTS, &tab, &nb, sizeof(Adherent), ADHERENT_MAX);
    if (r == 1) {
        if (adherent_charger((const Adherent *)tab, nb) != 0) {
            free(tab);
            return -1;
        }
    }
    free(tab);
    return r;
}

static int charger_prets(void)
{
    void *tab = NULL;
    int nb = 0;
    int r = lire_avec_sauvegarde(CHEMIN_PRETS, &tab, &nb, sizeof(Pret), PRET_MAX);
    if (r == 1) {
        if (pret_charger((const Pret *)tab, nb) != 0) {
            free(tab);
            return -1;
        }
    }
    free(tab);
    return r;
}

int fichier_sauvegarder_livres(void)
{
    livre_synchroniser_disponibles();
    return ecrire_donnees(CHEMIN_LIVRES, livre_tableau(), livre_nb(), sizeof(Livre));
}

int fichier_sauvegarder_adherents(void)
{
    return ecrire_donnees(CHEMIN_ADHERENTS, adherent_tableau(), adherent_nb(), sizeof(Adherent));
}

int fichier_sauvegarder_prets(void)
{
    return ecrire_donnees(CHEMIN_PRETS, pret_tableau(), pret_nb(), sizeof(Pret));
}

/* ------------------------------------------------------------------ */
/* Fichier texte : config.txt                                          */
/* ------------------------------------------------------------------ */

static char *supprimer_espaces(char *texte)
{
    char *fin;
    while (*texte == ' ' || *texte == '\t')
        texte++;
    fin = texte + strlen(texte);
    while (fin > texte && (fin[-1] == ' ' || fin[-1] == '\t' || fin[-1] == '\r' || fin[-1] == '\n'))
        fin--;
    *fin = '\0';
    return texte;
}

int fichier_charger_config(void)
{
    FILE *f = fopen(CHEMIN_CONFIG, "r");
    Config tmp;
    char ligne[256];

    config_defaut();
    if (f == NULL)
        return 0;
    tmp = *config_get();
    while (fgets(ligne, sizeof ligne, f) != NULL) {
        char *p = supprimer_espaces(ligne);
        char *egal;
        char *valeur;

        if (*p == '\0' || *p == '#')
            continue;
        egal = strchr(p, '=');
        if (egal == NULL)
            continue;
        *egal = '\0';
        valeur = supprimer_espaces(egal + 1);
        p = supprimer_espaces(p);
        if (strcmp(p, "duree_pret") == 0)
            tmp.duree_pret = atoi(valeur);
        else if (strcmp(p, "max_prets") == 0)
            tmp.max_prets = atoi(valeur);
        else if (strcmp(p, "duree_prolongation") == 0)
            tmp.duree_prolongation = atoi(valeur);
        else if (strcmp(p, "amende_jour") == 0)
            tmp.amende_jour = atof(valeur);
    }
    fclose(f);
    if (config_valider(&tmp, NULL, 0))
        *config_get() = tmp;
    else
        config_defaut();
    return 1;
}

int fichier_sauvegarder_config(void)
{
    char tmp[256], bak[256];
    Config *c = config_get();
    FILE *f;
    int ok = 1;

    if (preparer_ecriture(CHEMIN_CONFIG, tmp, sizeof tmp, bak, sizeof bak) != 0)
        return -1;
    f = fopen(tmp, "w");
    if (f == NULL)
        return -1;
    if (fprintf(f, "# Paramètres de l'application de gestion des prêts\n"
                   "# Modifiables depuis le menu 8. Paramètres\nduree_pret=%d\nmax_prets=%d\n"
                   "duree_prolongation=%d\namende_jour=%.2f\n",
                c->duree_pret, c->max_prets, c->duree_prolongation, c->amende_jour) < 0)
        ok = 0;
    if (fclose(f) != 0)
        ok = 0;
    if (!ok) {
        remove(tmp);
        return -1;
    }
    if (remplacer_fichier(tmp, CHEMIN_CONFIG) != 0) {
        remove(tmp);
        return -1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* API publique                                                        */
/* ------------------------------------------------------------------ */

int fichier_donnees_existent(void)
{
    return fichier_existe(CHEMIN_LIVRES) || fichier_existe(CHEMIN_ADHERENTS) || fichier_existe(CHEMIN_PRETS);
}

int fichier_sauvegarder_tout(void)
{
    int ok = 1;
    if (fichier_sauvegarder_livres() != 0) ok = 0;
    if (fichier_sauvegarder_adherents() != 0) ok = 0;
    if (fichier_sauvegarder_prets() != 0) ok = 0;
    if (fichier_sauvegarder_config() != 0) ok = 0;
    return ok ? 0 : -1;
}

int fichier_charger_tout(void)
{
    int rl, ra, rp;

    config_defaut();
    rl = charger_livres();
    ra = charger_adherents();
    rp = charger_prets();
    fichier_charger_config();

    if (rl == 0 && ra == 0 && rp == 0)
        return 0; /* premier lancement */
    if (rl < 0 || ra < 0 || rp < 0)
        return -1;
    if (rl == 0)
        return 0; /* catalogue absent : on repart du jeu d'exemple */
    livre_synchroniser_disponibles();
    return 1;
}

/* Jeu de données d'exemple (identique à la maquette, dates relatives à aujourd'hui). */
void fichier_charger_exemple(void)
{
    static const struct {
        int code;
        const char *titre;
        const char *auteur;
        const char *categorie;
        int annee;
        int nb;
    } livres[] = {
        {101, "Les Misérables", "Victor Hugo", "Roman", 1862, 2},
        {102, "L'Étranger", "Albert Camus", "Roman", 1942, 3},
        {103, "Le Petit Prince", "A. de Saint-Exupéry", "Conte", 1943, 4},
        {104, "Germinal", "Émile Zola", "Roman", 1885, 1},
        {105, "Histoire de l'art", "E. H. Gombrich", "Art", 1950, 2},
        {106, "Sapiens", "Yuval N. Harari", "Histoire", 2011, 2},
        {107, "Les Fleurs du mal", "Charles Baudelaire", "Poésie", 1857, 1},
        {108, "Introduction au langage C", "B. Kernighan", "Informatique", 1978, 3}};
    static const struct {
        int numero;
        const char *nom;
        const char *prenom;
        const char *telephone;
    } adherents[] = {
        {1, "Ben Salah", "Amine", "20123456"},
        {2, "Trabelsi", "Sarra", "98234567"},
        {3, "Gharbi", "Karim", "55345678"},
        {4, "Mansour", "Leila", "22456789"}};
    Date t = date_du_jour();
    size_t i;

    livre_vider();
    adherent_vider();
    pret_vider();
    config_defaut();

    for (i = 0; i < sizeof livres / sizeof livres[0]; i++) {
        Livre l;
        memset(&l, 0, sizeof l);
        l.code = livres[i].code;
        snprintf(l.titre, sizeof l.titre, "%s", livres[i].titre);
        snprintf(l.auteur, sizeof l.auteur, "%s", livres[i].auteur);
        snprintf(l.categorie, sizeof l.categorie, "%s", livres[i].categorie);
        l.annee = livres[i].annee;
        l.nb_exemplaires = livres[i].nb;
        l.nb_disponibles = livres[i].nb;
        livre_ajouter(&l);
    }
    for (i = 0; i < sizeof adherents / sizeof adherents[0]; i++) {
        Adherent a;
        memset(&a, 0, sizeof a);
        a.numero = adherents[i].numero;
        snprintf(a.nom, sizeof a.nom, "%s", adherents[i].nom);
        snprintf(a.prenom, sizeof a.prenom, "%s", adherents[i].prenom);
        snprintf(a.telephone, sizeof a.telephone, "%s", adherents[i].telephone);
        a.date_inscription = date_ajouter_jours(t, -248); /* 27/04/2026 le 31/12/2026 */
        adherent_ajouter(&a);
    }

    {
        /* Jeu de données calqué sur les captures de la maquette (31/12/2026) :
           trois prêts en retard (54, 46 et 39 jours) et un prêt terminé. */
        /* Prêt 1 : Germinal, Sarra Trabelsi, en retard de 54 jours. */
        Pret p1 = {1, 104, 2, date_ajouter_jours(t, -68), date_ajouter_jours(t, -54), date_vide(), 0, 0};
        /* Prêt 2 : Les Misérables, Amine Ben Salah, en retard de 46 jours. */
        Pret p2 = {2, 101, 1, date_ajouter_jours(t, -60), date_ajouter_jours(t, -46), date_vide(), 0, 0};
        /* Prêt 3 : Le Petit Prince, Karim Gharbi, en retard de 39 jours. */
        Pret p3 = {3, 103, 3, date_ajouter_jours(t, -53), date_ajouter_jours(t, -39), date_vide(), 0, 0};
        /* Prêt 4 : L'Étranger, Leila Mansour, terminé (rendu à temps). */
        Pret p4 = {4, 102, 4, date_ajouter_jours(t, -88), date_ajouter_jours(t, -74), date_ajouter_jours(t, -78), 0, 1};
        pret_ajouter_exemple(&p1);
        pret_ajouter_exemple(&p2);
        pret_ajouter_exemple(&p3);
        pret_ajouter_exemple(&p4);
    }
    livre_synchroniser_disponibles();
}

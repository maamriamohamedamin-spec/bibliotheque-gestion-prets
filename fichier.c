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

static 
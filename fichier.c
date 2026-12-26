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

/* Copie de sauvegarde (.bak) puis Ã©criture atomique via un fichier .tmp. */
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
    if (replacer_fichier(tmp, chemin) != 0) {
        remove(tmp);
        return -1;
    }
    return 0;
}

/* Retourne 0 si absent, 1 si lu, -1 si corrompu. */
static int lire_donnees(const char *chemin, void *tableau, int *nb, size_t taille_element, int nb_max)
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

/* Lecture avec repli sur la sauvegarde .bak en cas de fichier abimÃ©. */
static int lire_avec_sauvegarde(const char *chemin, void *tableau, int *nb, size_t taille_element, int nb_max)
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

int fichier_sauvegarder_livres+›ÚY
BÂˆ]œ™WÜŞ[˜Ú›Ûš\Ù\—Ù\ÜÛšX›\Ê
NÂˆ™]\›ˆXÜš\™WÙÛ›™Y\ÊÒSRS—ÓU”‘TË]œ™WİX›X]J
K]œ™WÛ˜Š
KÚ^™[ÙŠ]œ™JJNÂŸB‚š[šXÚY\—ÜØ]]™YØ\™\—ØY\™[Ê›ÚY
BÂˆ™]\›ˆXÜš\™WÙÛ›™Y\ÊÒSRS—ĞQT‘S•ËY\™[İX›X]J
KY\™[Û˜Š
KÚ^™[ÙŠY\™[
JNÂŸB‚š[šXÚY\—ÜØ]]™YØ\™\—Ü™]Ê›ÚY
BÂˆ™]\›ˆXÜš\™WÙÛ›™Y\ÊÒSRS—Ô‘UË™]İX›X]J
K™]Û˜Š
KÚ^™[ÙŠ™]
JNÂŸB‚‹ÊˆKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKH
‹Â‹ÊˆšXÚY\ˆ^HˆÛÛ™šYË
‹Â‹ÊˆKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKH
‹Â‚œİ]XÈÚ\ˆ
œİ\š[Y\—Ù\ÜXÙ\ÊÚ\ˆ
^JBÂˆÚ\ˆ
™š[ÂˆÚ[H

^HOH	È	È
^HOH	×	ÊBˆ^JÊÎÂˆš[ˆH^H
Èİ›[Š^JNÂˆÚ[H
š[ˆˆ^H	‰ˆ
š[–ËLWHOH	È	Èš[–ËLWHOH	×	Èš[–ËLWHOH	×‰Èš[–ËLWHOH	×‰ÊJBˆš[‹KNÂˆ
™š[ˆH	×	ÎÂˆ™]\›ˆ^NÂŸB‚š[šXÚY\—ØÚ\™Ù\—ØÛÛ™šYÊ›ÚY
BÂˆ’SH
™ˆH›Ü[ŠÒSRS—ĞÓÓ‘’QËœˆŠNÂˆÛÛ™šYÈ\ÂˆÚ\ˆYÛ™VÌM—NÂ‚ˆÛÛ™šY×ÙY˜]]

NÂˆYˆ
ˆOH•S
Bˆ™]\›ˆÂˆ\H
˜ÛÛ™šY×ÙÙ]

NÂˆÚ[H
™Ù]ÊYÛ™KÚ^™[ÙˆYÛ™KŠHOH•S
HÂˆÚ\ˆ
œHİ\š[Y\—Ù\ÜXÙ\ÊYÛ™JNÂˆÚ\ˆ
™YØ[ÂˆÚ\ˆ
˜[]\Â‚ˆYˆ

œOH	×	È
œOH	ÈÉÊBˆÛÛ[YNÂˆYØ[Hİ˜ÚŠ	ÏIÊNÂˆYˆ
YØ[OH•S
BˆÛÛ[YNÂˆ
™YØ[H	×	ÎÂˆ˜[]\ˆHİ\š[Y\—Ù\ÜXÙ\ÊYØ[
ÈJNÂˆHİ\š[Y\—Ù\ÜXÙ\Ê
NÂˆYˆ
İ˜Û\
™\™YWÜ™]ŠHOH
Bˆ\™\™YWÜ™]H]ÚJ˜[]\ŠNÂˆ[ÙHYˆ
İ˜Û\
›X^Ü™]ÈŠHOH
Bˆ\›X^Ü™]ÈH]ÚJ˜[]\ŠNÂˆ[ÙHYˆ
İ˜Û\
™\™YWÜ›ÛÛ™Ø][ÛˆŠHOH
Bˆ\™\™YWÜ›ÛÛ™Ø][ÛˆH]ÚJ˜[]\ŠNÂˆ[ÙHYˆ
İ˜Û\
˜[Y[™WÚ›İ\ˆŠHOH
Bˆ\˜[Y[™WÚ›İ\ˆH]ÙŠ˜[]\ŠNÂˆBˆ˜ÛÜÙJŠNÂˆYˆ
ÛÛ™šY×İ˜[Y\ˆ	\•S
JBˆ
˜ÛÛ™šY×ÙÙ]

HH\Âˆ[ÙBˆÛÛ™šY×ÙY˜]]

NÂˆ™]\›ˆNÂŸB‚š[šXÚY\—ÜØ]]™YØ\™\—ØÛÛ™šYÊ›ÚY
BÂˆÚ\ˆ\ÌM—K˜ZÖÌM—NÂˆÛÛ™šYÈ
˜ÈHÛÛ™šY×ÙÙ]

NÂˆ’SH
™Âˆ[ÚÈHNÂ‚ˆYˆ
™\\™\—ÙXÜš]\™JÒSRS—ĞÓÓ‘’QË\Ú^™[Ùˆ\˜ZËÚ^™[Ùˆ˜ZÊHOH
Bˆ™]\›ˆLNÂˆˆH›Ü[Š\ÈŠNÂˆYˆ
ˆOH•S
Bˆ™]\›ˆLNÂˆYˆ
œš[Š‹ˆÈ\˜[pê™\ÈH	Ø\XØ][ÛˆHÙ\İ[Ûˆ\È°ê×ˆ‚ˆˆÈ[ÙYšXX›\È\Z\ÈHY[Hˆ\˜[pê™\×™\™YWÜ™]IY›X^Ü™]ÏIYˆ‚ˆ™\™YWÜ›ÛÛ™Ø][ÛIY˜[Y[™WÚ›İ\IKŒ™—ˆ‹ˆËO™\™YWÜ™]ËO›X^Ü™]ËËO™\™YWÜ›ÛÛ™Ø][Û‹ËO˜[Y[™WÚ›İ\ŠH
BˆÚÈHÂˆYˆ
˜ÛÜÙJŠHOH
BˆÚÈHÂˆYˆ
[ÚÊHÂˆ™[[İ™J\
NÂˆ™]\›ˆLNÂˆBˆYˆ
™\XÙ\—ÙšXÚY\Š\ÒSRS—ĞÓÓ‘’QÊHOH
HÂˆ™[[İ™J\
NÂˆ™]\›ˆLNÂˆBˆ™]\›ˆÂŸB‚‹ÊˆKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKH
‹Â‹ÊˆTHX›\]YH
‹Â‹ÊˆKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKH
‹Â‚š[šXÚY\—ÙÛ›™Y\×Ù^\İ[
›ÚY
BÂˆ™]\›ˆšXÚY\—Ù^\İJÒSRS—ÓU”‘TÊHšXÚY\—Ù^\İJÒSRS—ĞQT‘S•ÊHšXÚY\—Ù^\İJÒSRS—Ô‘UÊNÂŸB‚š[šXÚY\—ÜØ]]™YØ\™\—İİ]
›ÚY
BÂˆ[ÚÈHNÂˆYˆ
šXÚY\—ÜØ]]™YØ\™\—Û]œ™\Ê
HOH
HÚÈHÂˆYˆ
šXÚY\—ÜØ]]™YØ\™\—ØY\™[Ê
HOH
HÚÈHÂˆYˆ
šXÚY\—ÜØ]]™YØ\™\—Ü™]Ê
HOH
HÚÈHÂˆYˆ
šXÚY\—ÜØ]]™YØ\™\—ØÛÛ™šYÊ
HOH
HÚÈHÂˆ™]\›ˆÚÈÈˆLNÂŸB‚š[šXÚY\—ØÚ\™Ù\—İİ]
›ÚY
BÂˆ[›˜KœÂ‚ˆÛÛ™šY×ÙY˜]]

NÂˆ›HÚ\™Ù\—Û]œ™\Ê
NÂˆ˜HHÚ\™Ù\—ØY\™[Ê
NÂˆœHÚ\™Ù\—Ü™]Ê
NÂˆšXÚY\—ØÚ\™Ù\—ØÛÛ™šYÊ
NÂ‚ˆYˆ
›OH	‰ˆ˜HOH	‰ˆœOH
Bˆ™]\›ˆÈÊˆ™[ZY\ˆ[˜Ù[Y[
‹ÂˆYˆ
›˜Hœ
Bˆ™]\›ˆLNÂˆYˆ
›OH
Bˆ™]\›ˆÈÊˆØ][ÙİYHXœÙ[ˆÛˆ™\\H™]H	Ù^[\H
‹Âˆ]œ™WÜŞ[˜Ú›Ûš\Ù\—Ù\ÜÛšX›\Ê
NÂˆ™]\›ˆNÂŸB‚‹Êˆ™]HHÛ›°êY\È	Ù^[\H
Y[\]YH0èHX\]Y]K]\È™[]]™\È0è]Z›İ\™	ÚZJKˆ
‹Â›ÚYšXÚY\—ØÚ\™Ù\—Ù^[\J›ÚY
BÂˆİ]XÈÛÛœİİXİÂˆ[ÛÙNÂˆÛÛœİÚ\ˆ
]™NÂˆÛÛœİÚ\ˆ
˜]]]\ÂˆÛÛœİÚ\ˆ
˜Ø]YÛÜšYNÂˆ[[›™YNÂˆ[˜ÂˆH]œ™\Ö×HHÂˆÌLK“\ÈZ\ğê\˜X›\È‹•šXİÜˆYÛÈ‹”›ÛX[ˆ‹NŒ‹ŸKˆÌL‹“	ğâ]˜[™Ù\ˆ‹[™\Ø[]\È‹”›ÛX[ˆ‹NM‹ßKˆÌLË“H]]š[˜ÙH‹KˆHØZ[Q^\0ê\H‹ÛÛH‹NMËKˆÌL‘Ù\›Z[˜[‹°â[Z[H›ÛH‹”›ÛX[ˆ‹NK_KˆÌLK’\İÚ\™HH	Ø\‹‘KˆˆÛÛXœšXÚ‹\‹NMLŸKˆÌL‹”Ø\Y[œÈ‹–]]˜[‹ˆ\˜\šH‹’\İÚ\™H‹ŒLKŸKˆÌLË“\È›]\œÈHX[‹Ú\›\È˜]Y[Z\™H‹”ğê\ÚYH‹NMË_KˆÌL’[›ÙXİ[Ûˆ]H[™ØYÙHÈ‹‹ˆÙ\›šYÚ[ˆ‹’[™›Ü›X]\]YH‹NMÎß_NÂˆİ]XÈÛÛœİİXİÂˆ[[Y\›ÎÂˆÛÛœİÚ\ˆ
››ÛNÂˆÛÛœİÚ\ˆ
œ™[›ÛNÂˆÛÛœİÚ\ˆ
[\Û™NÂˆHY\™[Ö×HHÂˆÌK™[ˆØ[Z‹[Z[™H‹ŒŒLŒÍMˆŸKˆÌ‹•˜X™[ÚH‹”Ø\œ˜H‹NŒÍMÈŸKˆÌË‘Ú\˜šH‹’Ø\š[H‹MLÍMÎŸKˆÍ“X[œÛİ\ˆ‹“Z[H‹ŒŒMÎHŸ_NÂˆ]HH]WÙWÚ›İ\Š
NÂˆÚ^™WİNÂ‚ˆ]œ™WİšY\Š
NÂˆY\™[İšY\Š
NÂˆ™]İšY\Š
NÂˆÛÛ™šY×ÙY˜]]

NÂ‚ˆ›Üˆ
HHÈHÚ^™[Ùˆ]œ™\ÈÈÚ^™[Ùˆ]œ™\ÖÌNÈJÊÊHÂˆ]œ™HÂˆY[\Ù]
	›Ú^™[Ùˆ
NÂˆ˜ÛÙHH]œ™\ÖÚWK˜ÛÙNÂˆÛœš[Š]™KÚ^™[Ùˆ]™K‰\È‹]œ™\ÖÚWK]™JNÂˆÛœš[Š˜]]]\‹Ú^™[Ùˆ˜]]]\‹‰\È‹]œ™\ÖÚWK˜]]]\ŠNÂˆÛœš[Š˜Ø]YÛÜšYKÚ^™[Ùˆ˜Ø]YÛÜšYK‰\È‹]œ™\ÖÚWK˜Ø]YÛÜšYJNÂˆ˜[›™YHH]œ™\ÖÚWK˜[›™YNÂˆ›˜—Ù^[\Z\™\ÈH]œ™\ÖÚWK›Âˆ›˜—Ù\ÜÛšX›\ÈH]œ™\ÖÚWK›Âˆ]œ™WØZ›İ]\Š	›
NÂˆBˆ›Üˆ
HHÈHÚ^™[ÙˆY\™[ÈÈÚ^™[ÙˆY\™[ÖÌNÈJÊÊHÂˆY\™[NÂˆY[\Ù]
	˜KÚ^™[ÙˆJNÂˆK›[Y\›ÈHY\™[ÖÚWK›[Y\›ÎÂˆÛœš[ŠK››ÛKÚ^™[ÙˆK››ÛK‰\È‹Y\™[ÖÚWK››ÛJNÂˆÛœš[ŠKœ™[›ÛKÚ^™[ÙˆKœ™[›ÛK‰\È‹Y\™[ÖÚWKœ™[›ÛJNÂˆÛœš[ŠK[\Û™KÚ^™[ÙˆK[\Û™K‰\È‹Y\™[ÖÚWK[\Û™JNÂˆK™]WÚ[œØÜš\[ÛˆH]WØZ›İ]\—Ú›İ\œÊLŒ
NÂˆY\™[ØZ›İ]\Š	˜JNÂˆB‚ˆÂˆÊˆ°êHˆ[ˆ™]\™Hˆ›İ\œÈ
Ù\›Z[˜[\›šY\ˆ^[\Z\™HÛÜJKˆ
‹Âˆ™]HHÌKL‹]WØZ›İ]\—Ú›İ\œÊLŒ
K]WØZ›İ]\—Ú›İ\œÊMŠK]WİšYJ
KNÂˆÊˆ°êˆˆ0êXÚ0êX[˜ÙH[œÈˆ›İ\œËˆ
‹Âˆ™]ˆHÌ‹LKK]WØZ›İ]\—Ú›İ\œÊLLŠK]WØZ›İ]\—Ú›İ\œÊŠK]WİšYJ
KNÂˆÊˆ°êÈˆ[ˆÛİ\œËH›İ\œÈ™\İ[Ëˆ
‹Âˆ™]ÈHÌËLËË]WØZ›İ]\—Ú›İ\œÊMJK]WØZ›İ]\—Ú›İ\œÊJK]WİšYJ
KNÂˆÊˆ°êˆ\›Z[°êH
™[™H0è[\ÊKˆ
‹Âˆ™]HÍL‹]WØZ›İ]\—Ú›İ\œÊM
K]WØZ›İ]\—Ú›İ\œÊLŠK]WØZ›İ]\—Ú›İ\œÊLÌ
K_NÂˆ™]ØZ›İ]\—Ù^[\J	œJNÂˆ™]ØZ›İ]\—Ù^[\J	œŠNÂˆ™]ØZ›İ]\—Ù^[\J	œÊNÂˆ™]ØZ›İ]\—Ù^[\J	œ
NÂˆBˆ]œ™WÜŞ[˜Ú›Ûš\Ù\—Ù\ÜÛšX›\Ê
NÂŸB
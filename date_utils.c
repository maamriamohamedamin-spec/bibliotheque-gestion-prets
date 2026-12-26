#include "date_utils.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

/* Jours civils depuis le 01/01/1970 (algorithme de H. Hinnant).
   Calcul purement arithmetique : aucune derive de fuseau horaire ni d'heure d'ete. */
static long jours_civils(Date d)
{
    long annee = d.annee;
    unsigned mois = (unsigned)d.mois;
    unsigned jour = (unsigned)d.jour;
    long ere;
    unsigned annee_ere, jour_annee, jour_ere;

    annee -= mois <= 2;
    ere = (annee >= 0 ? annee : annee - 399) / 400;
    annee_ere = (unsigned)(annee - ere * 400);
    jour_annee = (153u * (mois + (mois > 2 ? -3u : 9u)) + 2u) / 5u + jour - 1u;
    jour_ere = annee_ere * 365u + annee_ere / 4u - annee_ere / 100u + jour_annee;
    return ere * 146097L + (long)jour_ere - 719468L;
}

static Date date_depuis_jours_civils(long z)
{
    Date r;
    long ere;
    unsigned jour_ere, annee_ere, jour_annee, mois;
    long annee;

    z += 719468L;
    ere = (z >= 0 ? z : z - 146096L) / 146097L;
    jour_ere = (unsigned)(z - ere * 146097L);
    annee_ere = (jour_ere - jour_ere / 1460u + jour_ere / 36524u - jour_ere / 146096u) / 365u;
    annee = (long)annee_ere + ere * 400L;
    jour_annee = jour_ere - (365u * annee_ere + annee_ere / 4u - annee_ere / 100u);
    mois = (5u * jour_annee + 2u) / 153u;
    r.jour = (int)(jour_annee - (153u * mois + 2u) / 5u + 1u);
    r.mois = (int)(mois + (mois < 10u ? 3u : (unsigned)-9));
    r.annee = (int)(annee + (r.mois <= 2 ? 1 : 0));
    return r;
}

Date date_vide(void)
{
    Date d = {0, 0, 0};
    return d;
}

int date_est_vide(Date d)
{
    return d.jour == 0 || d.mois == 0 || d.annee == 0;
}

int est_bissextile(int annee)
{
    return (annee % 4 == 0 && annee % 100 != 0) || (annee % 400 == 0);
}

static int jours_du_mois(int mois, int annee)
{
    static const int jours[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mois < 1 || mois > 12)
        return 0;
    if (mois == 2 && est_bissextile(annee))
        return 29;
    return jours[mois - 1];
}

int date_valide(int jour, int mois, int annee)
{
    if (annee < 1900 || annee > 2200 || mois < 1 || mois > 12)
        return 0;
    return jour >= 1 && jour <= jours_du_mois(mois, annee);
}

Date date_du_jour(void)
{
    time_t maintenant = time(NULL);
    struct tm *tm = localtime(&maintenant);
    Date d = {1, 1, 2000};
    if (tm != NULL) {
        d.jour = tm->tm_mday;
        d.mois = tm->tm_mon + 1;
        d.annee = tm->tm_year + 1900;
    }
    return d;
}

Date date_ajouter_jours(Date d, int nb_jours)
{
    if (date_est_vide(d))
        return d;
    return date_depuis_jours_civils(jours_civils(d) + nb_jours);
}

int date_difference_jours(Date a, Date b)
{
    if (date_est_vide(a) || date_est_vide(b))
        return 0;
    return (int)(jours_civils(b) - jours_civils(a));
}

int date_comparer(Date a, Date b)
{
    long x, y;
    if (date_est_vide(a) && date_est_vide(b))
        return 0;
    if (date_est_vide(a))
        return -1;
    if (date_est_vide(b))
        return 1;
    x = jours_civils(a);
    y = jours_civils(b);
    return (x > y) - (x < y);
}

void date_formater(Date d, char *buf, size_t taille)
{
    if (buf == NULL || taille == 0)
        return;
    if (date_est_vide(d))
        snprintf(buf, taille, "--/--/----");
    else
        snprintf(buf, taille, "%02d/%02d/%04d", d.jour, d.mois, d.annee);
}

const char *date_mois_abrege(int mois)
{
    static const char *noms[12] = {"janv.", "févr.", "mars", "avr.", "mai", "juin",
                                   "juil.", "août", "sept.", "oct.", "nov.", "déc."};
    if (mois < 1 || mois > 12)
        return "?";
    return noms[mois - 1];
}

void date_formater_longue(Date d, char *buf, size_t taille)
{
    static const char *jours[7] = {"dimanche", "lundi", "mardi", "mercredi",
                                   "jeudi", "vendredi", "samedi"};
    static const char *mois[12] = {"janvier", "février", "mars", "avril", "mai", "juin",
                                   "juillet", "août", "septembre", "octobre", "novembre", "décembre"};
    int jour_semaine;
    if (buf == NULL || taille == 0)
        return;
    if (date_est_vide(d)) {
        buf[0] = '\0';
        return;
    }
    /* 01/01/1970 etait un jeudi (indice 4). */
    jour_semaine = (int)(((jours_civils(d) + 4L) % 7L + 7L) % 7L);
    snprintf(buf, taille, "%s %d%s %s %d", jours[jour_semaine], d.jour,
             d.jour == 1 ? "er" : "", mois[d.mois - 1], d.annee);
}

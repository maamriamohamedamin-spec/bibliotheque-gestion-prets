#ifndef DATE_UTILS_H
#define DATE_UTILS_H

#include <stddef.h>

/* Date calendaire simple. Une date "vide" a jour == 0. */
typedef struct {
    int jour;
    int mois;
    int annee;
} Date;

Date date_vide(void);
int  date_est_vide(Date d);
Date date_du_jour(void);
int  est_bissextile(int annee);
int  date_valide(int jour, int mois, int annee);
Date date_ajouter_jours(Date d, int nb_jours);
int  date_difference_jours(Date a, Date b);   /* b - a, en jours */
int  date_comparer(Date a, Date b);           /* < 0, 0, > 0 */
void date_formater(Date d, char *buf, size_t taille);        /* JJ/MM/AAAA */
void date_formater_longue(Date d, char *buf, size_t taille); /* vendredi 26 décembre 2026 */
const char *date_mois_abrege(int mois);       /* "janv.", "févr.", ... */

#endif

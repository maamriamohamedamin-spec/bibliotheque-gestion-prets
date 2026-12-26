#ifndef CONFIG_H
#define CONFIG_H

#include <stddef.h>

/* Paramètres de gestion (F19). */
typedef struct {
    int duree_pret;          /* durée d'un prêt, en jours */
    int max_prets;           /* nombre maximum de prêts simultanés par adhérent */
    int duree_prolongation;  /* jours ajoutés lors d'une prolongation */
    double amende_jour;      /* amende par jour de retard, en euros */
} Config;

void config_defaut(void);
Config *config_get(void);
int config_valider(const Config *c, char *msg, size_t taille);
void menu_parametres(void);

#endif

#ifndef LIVRE_H
#define LIVRE_H

#include "date_utils.h"

#define TITRE_MAX 100
#define AUTEUR_MAX 60
#define CATEGORIE_MAX 30
#define LIVRE_MAX 10000

/* Un livre du catalogue (F1 a F5). */
typedef struct {
    int code;
    char titre[TITRE_MAX];
    char auteur[AUTEUR_MAX];
    char categorie[CATEGORIE_MAX];
    int annee;
    int nb_exemplaires;
    int nb_disponibles;
} Livre;

void livre_init(void);
void livre_liberer(void);
void livre_vider(void);
int  livre_nb(void);
const Livre *livre_get(int indice);
const Livre *livre_tableau(void);
Livre *livre_trouver(int code);
int  livre_disponibles(const Livre *l);
void livre_synchroniser_disponibles(void);
int  livre_ajouter(const Livre *l);                /* 0 ok, -1 code deja utilise, -2 memoire */
int  livre_modifier(int code, const Livre *modifs); /* 0 ok, -1 introuvable, -2 exemplaires < prets en cours */
int  livre_supprimer(int code);                    /* 0 ok, -1 introuvable, -2 prete */
int  livre_rechercher(const char *terme, int *codes, int max);
int  livre_charger(const Livre *tab, int n);
void menu_livres(void);

#endif

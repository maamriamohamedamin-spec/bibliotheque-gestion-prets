#ifndef ADHERENT_H
#define ADHERENT_H

#include "date_utils.h"

#define NOM_MAX 40
#define PRENOM_MAX 40
#define TELEPHONE_MAX 16
#define ADHERENT_MAX 2000

/* Un adhérent de la bibliothèque (F6 a F9). */
typedef struct {
    int numero;
    char nom[NOM_MAX];
    char prenom[PRENOM_MAX];
    char telephone[TELEPHONE_MAX];
    Date date_inscription;
} Adherent;

void adherent_init(void);
void adherent_liberer(void);
void adherent_vider(void);
int  adherent_nb(void);
const Adherent *adherent_get(int indice);
const Adherent *adherent_tableau(void);
Adherent *adherent_trouver(int numero);
int  adherent_ajouter(const Adherent *a);                 /* 0 ok, -1 numero deja utilise, -2 memoire */
int  adherent_modifier(int numero, const Adherent *modifs); /* 0 ok, -1 introuvable */
int  adherent_supprimer(int numero);                      /* 0 ok, -1 introuvable, -2 prets en cours */
int  adherent_rechercher(const char *terme, int *numeros, int max);
int  adherent_charger(const Adherent *tab, int n);
void adherent_nom_complet(int numero, char *buf, size_t taille);
void menu_adherents(void);

#endif

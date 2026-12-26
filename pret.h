#ifndef PRET_H
#define PRET_H

#include <stddef.h>
#include "date_utils.h"

#define PRET_MAX 200000

/* Un prêt de livre (F10 a F17). */
typedef struct {
    int id_pret;
    int code_livre;
    int numero_adherent;
    Date date_pret;
    Date date_retour_prevue;
    Date date_retour_reelle; /* vide tant que non rendu */
    int prolonge;            /* 0 ou 1 */
    int rendu;               /* 0 ou 1 */
} Pret;

/* Codes de retour des operations metier. */
typedef enum {
    PRET_OK = 0,
    PRET_ERR_LIVRE,
    PRET_ERR_ADHERENT,
    PRET_ERR_INDISPONIBLE,
    PRET_ERR_RETARD,
    PRET_ERR_MAX,
    PRET_ERR_MEMOIRE,
    PRET_ERR_INTROUVABLE,
    PRET_ERR_DEJA_RENDU,
    PRET_ERR_DEJA_PROLONGE,
    PRET_ERR_EN_RETARD
} PretResultat;

void pret_init(void);
void pret_liberer(void);
void pret_vider(void);
int  pret_nb(void);
const Pret *pret_get(int indice);
const Pret *pret_tableau(void);
Pret *pret_trouver(int id_pret);

int  pret_actifs(void);
int  pret_actifs_livre(int code_livre);
int  pret_actifs_adherent(int numero_adherent);
int  pret_total_livre(int code_livre);
int  pret_total_adherent(int numero_adherent);
int  pret_adherent_en_retard(int numero_adherent);
int  pret_retard_jours(const Pret *p);
int  pret_jours_restants(const Pret *p);
double pret_amende(const Pret *p);
int  pret_compter_retards(void);
int  pret_compter_echeances(int jours);

int  pret_emprunter(int code_livre, int numero_adherent, Pret *cree, char *msg, size_t taille_msg);
int  pret_rendre(int id_pret, Pret *rendu, char *msg, size_t taille_msg);
int  pret_prolonger(int id_pret, Pret *resultat, char *msg, size_t taille_msg);

int  pret_ajouter_exemple(const Pret *p);
int  pret_charger(const Pret *tab, int n);

void prets_afficher_alertes(void);
void pret_afficher_historique_adherent(int numero_adherent);
void prets_enregistrer_pret(void);
void prets_enregistrer_retour(void);
void prets_prolonger(void);
void prets_menu_suivi(void);

#endif

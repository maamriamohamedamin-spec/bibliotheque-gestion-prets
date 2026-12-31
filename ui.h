#ifndef UI_H
#define UI_H

#include <stddef.h>
#include "date_utils.h"

/* Largeur fixe de l'affichage (en caracteres). */
#define UI_LARGEUR 100

/* Colonne d'un tableau. */
typedef struct {
    const char *titre;
    int largeur;
    int droite; /* 1 = alignement a droite */
} UiColonne;

/* --- Initialisation et styles ANSI --- */
void ui_init(int sans_couleur);
void ui_restaurer(void);
int  ui_couleurs_actives(void);
int  ui_interactif(void);
void ui_effacer_ecran(void);

const char *ui_reset(void);
const char *ui_gras(void);
const char *ui_or(void);
const char *ui_or_clair(void);
const char *ui_or_fonce(void);
const char *ui_texte(void);
const char *ui_gris(void);
const char *ui_vert(void);
const char *ui_jaune(void);
const char *ui_rouge(void);
const char *ui_bleu(void);
const char *ui_violet(void);
const char *ui_creme(void);
const char *ui_turquoise(void);
const char *ui_bord(void);
const char *ui_fond_navy(void);
const char *ui_fond_navy2(void);
const char *ui_fond_carte(void);
const char *ui_fond_or(void);
const char *ui_fond_rouge(void);
const char *ui_fond_jaune(void);
const char *ui_fond_vert(void);

/* --- Habillage --- */
void ui_banniere(void);
void ui_entete_compact(void);
void ui_nav(const char *actif);
void ui_pied(void);
void ui_section(const char *titre);
void ui_cartes(const char *titres[], const char *valeurs[], const char *legendes[],
               const char *styles[], int nb);
void ui_atouts(void);
void ui_alerte(const char *symbole, const char *titre, const char *reste,
               const char *style, const char *fond);

/* --- Panneaux encadres --- */
void ui_panneau_debut(const char *titre);
void ui_panneau_fin(void);
void ui_panneau_ligne(const char *texte);
void ui_panneau_ligne_c(const char *texte, const char *style);
void ui_panneau_segments(const char *segments[], const char *styles[], int nb);
void ui_panneau_cle(const char *cle, const char *valeur);
void ui_panneau_item(const char *numero, const char *libelle, const char *description);

/* --- Tableaux --- */
void ui_tableau_entete(const UiColonne *cols, int nb);
void ui_tableau_ligne(const UiColonne *cols, int nb, const char *cellules[], const char *styles[]);
void ui_tableau_ligne_simple(const UiColonne *cols, int nb, const char *cellules[]);
void ui_tableau_message(const UiColonne *cols, int nb, const char *message);
void ui_tableau_pied(const UiColonne *cols, int nb);

/* --- Messages --- */
void ui_succes(const char *fmt, ...);
void ui_erreur(const char *fmt, ...);
void ui_avertissement(const char *fmt, ...);
void ui_info(const char *fmt, ...);

/* --- Saisies controlees --- */
int  ui_lire_ligne(char *buf, size_t taille); /* 1 ok, 0 fin de fichier, -1 ligne trop longue */
int  ui_saisir_entier(const char *invite, int min, int max, int *valeur);
int  ui_saisir_entier_defaut(const char *invite, int min, int max, int defaut, int *valeur);
int  ui_saisir_decimal_defaut(const char *invite, double min, double max, double defaut, double *valeur);
int  ui_saisir_texte(const char *invite, char *buf, size_t taille, int obligatoire);
int  ui_saisir_texte_defaut(const char *invite, char *buf, size_t taille, const char *defaut);
int  ui_confirmer(const char *question); /* 1 = oui, 0 = non */
void ui_pause(void);

/* --- Texte (UTF-8) --- */
int  ui_longueur(const char *texte);
void ui_tronquer(const char *src, char *dst, size_t taille, int max_caracteres);
void ui_completer(const char *src, int largeur, int droite, char *dst, size_t taille);
void ui_normaliser(const char *src, char *dst, size_t taille);
void ui_formater_euros(double montant, char *buf, size_t taille);

#endif

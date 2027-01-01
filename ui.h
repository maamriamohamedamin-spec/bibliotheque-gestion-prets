#ifndef UI_H
#define UI_H

#include <stddef.h>

/* Outils texte UTF-8 partagés par l'interface graphique et les modules métier. */
int  ui_longueur(const char *texte);
void ui_normaliser(const char *src, char *dst, size_t taille);
void ui_formater_euros(double montant, char *buf, size_t taille);

#endif

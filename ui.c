#include "ui.h"

#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Outils texte UTF-8                                                  */
/* ------------------------------------------------------------------ */

int ui_longueur(const char *texte)
{
    int n = 0;
    const unsigned char *p = (const unsigned char *)texte;
    if (texte == NULL)
        return 0;
    while (*p != '\0') {
        if ((*p & 0xC0) != 0x80)
            n++;
        p++;
    }
    return n;
}

void ui_normaliser(const char *src, char *dst, size_t taille)
{
    const unsigned char *p = (const unsigned char *)src;
    size_t i = 0;

    if (taille == 0)
        return;
    while (*p != '\0' && i + 4 < taille) {
        unsigned char c = *p;
        char remplacement = 0;
        const char *deux = NULL;

        if (c < 0x80) {
            if (c >= 'A' && c <= 'Z')
                c = (unsigned char)(c - 'A' + 'a');
            dst[i++] = (char)c;
            p++;
            continue;
        }
        if (c == 0xC3 && p[1] != '\0') {
            unsigned char s = p[1];
            if ((s >= 0x80 && s <= 0x85) || (s >= 0xA0 && s <= 0xA5)) remplacement = 'a';
            else if ((s >= 0x88 && s <= 0x8B) || (s >= 0xA8 && s <= 0xAB)) remplacement = 'e';
            else if ((s >= 0x8C && s <= 0x8F) || (s >= 0xAC && s <= 0xAF)) remplacement = 'i';
            else if ((s >= 0x92 && s <= 0x96) || (s >= 0xB2 && s <= 0xB6)) remplacement = 'o';
            else if ((s >= 0x99 && s <= 0x9C) || (s >= 0xB9 && s <= 0xBC)) remplacement = 'u';
            else if (s == 0x87 || s == 0xA7) remplacement = 'c';
            else if (s == 0x91 || s == 0xB1) remplacement = 'n';
            else if (s == 0x9F || s == 0xBF) remplacement = 'y';
            if (remplacement != 0) {
                dst[i++] = remplacement;
                p += 2;
                continue;
            }
        }
        if (c == 0xC5 && (p[1] == 0x92 || p[1] == 0x93)) {
            deux = "oe";
            p += 2;
        } else if (c == 0xC5 && p[1] == 0x93 - 1) {
            deux = "ae";
            p += 2;
        } else if (c == 0xE2 && p[1] == 0x80 && (p[2] == 0x98 || p[2] == 0x99)) {
            dst[i++] = '\'';
            p += 3;
            continue;
        }
        if (deux != NULL) {
            dst[i++] = deux[0];
            dst[i++] = deux[1];
            continue;
        }
        /* Caractere non gere : recopie tel quel. */
        dst[i++] = (char)*p++;
    }
    dst[i] = '\0';
}

void ui_formater_euros(double montant, char *buf, size_t taille)
{
    char temp[64];
    char *virgule;
    snprintf(temp, sizeof temp, "%.2f", montant);
    virgule = strchr(temp, '.');
    if (virgule != NULL)
        *virgule = ',';
    snprintf(buf, taille, "%s €", temp);
}

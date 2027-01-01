#include "config.h"

#include <stdio.h>

static Config g_config = {14, 3, 7, 0.5};

void config_defaut(void)
{
    g_config.duree_pret = 14;
    g_config.max_prets = 3;
    g_config.duree_prolongation = 7;
    g_config.amende_jour = 0.5;
}

Config *config_get(void)
{
    return &g_config;
}

int config_valider(const Config *c, char *msg, size_t taille)
{
    if (c->duree_pret < 1 || c->duree_pret > 365) {
        if (msg) snprintf(msg, taille, "Durée de prêt invalide (1 à 365 jours).");
        return 0;
    }
    if (c->max_prets < 1 || c->max_prets > 50) {
        if (msg) snprintf(msg, taille, "Nombre maximum de prêts invalide (1 à 50).");
        return 0;
    }
    if (c->duree_prolongation < 1 || c->duree_prolongation > 365) {
        if (msg) snprintf(msg, taille, "Durée de prolongation invalide (1 à 365 jours).");
        return 0;
    }
    if (!(c->amende_jour >= 0.0 && c->amende_jour <= 1000.0)) {
        if (msg) snprintf(msg, taille, "Montant de l'amende invalide (0 à 1000 €).");
        return 0;
    }
    return 1;
}

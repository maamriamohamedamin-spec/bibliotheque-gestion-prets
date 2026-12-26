#ifndef FICHIER_H
#define FICHIER_H

#include "adherent.h"
#include "config.h"
#include "livre.h"
#include "pret.h"

#define DOSSIER_DONNEES "data"

/* Chargement au démarrage :
   1  = données chargées depuis data/
   0  = aucun fichier de données (premier lancement)
  -1  = fichiers illisibles et sauvegardes .bak inutilisables */
int  fichier_charger_tout(void);
int  fichier_sauvegarder_tout(void);
int  fichier_sauvegarder_livres(void);
int  fichier_sauvegarder_adherents(void);
int  fichier_sauvegarder_prets(void);
int  fichier_sauvegarder_config(void);
int  fichier_charger_config(void);

/* Remplit la mémoire avec le jeu de données d'exemple (sans sauvegarde). */
void fichier_charger_exemple(void);
int  fichier_donnees_existent(void);

#endif

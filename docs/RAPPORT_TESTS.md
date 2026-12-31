# Rapport de tests — Application de gestion des prêts de livres

## 1. Environnement de test

| Élément | Valeur |
|---|---|
| Machine | PC Windows 11 (64 bits), terminal Windows Terminal / Git Bash |
| Compilateur | GCC 10.3.0 (TDM-GCC 64 bits), norme `-std=c99 -O2 -Wall -Wextra` |
| Compilation | **0 avertissement, 0 erreur** (`make`) |
| Application testée | `bibliotheque.exe` (139 Ko, dépend uniquement de KERNEL32.dll et msvcrt.dll) |
| Méthode | 1) tests unitaires `make test` ; 2) exécution réelle de l'application avec saisies scriptées (stdin redirigé) dans un dossier isolé, sortie analysée ; 3) vérification des fichiers `data/` |

## 2. Tests unitaires (`make test`)

Le programme `tests/test_unites.c` vérifie les fonctions de dates et les règles métier sans interface.

**Résultat : 64 tests réussis, 0 échec.**

| Groupe | Points vérifiés | Nombre | Résultat |
|---|---|---|---|
| Dates | Années bissextiles (2028, 2000 / 2027, 1900), validation (29/02/2028, 29/02/2027, 31/04/2026), 25/12/2026 + 14 j = 08/01/2027, + 7 j = 01/01/2027, 25/02/2028 + 5 j = 01/03/2028, 25/02/2027 + 5 j = 02/03/2027, différence 370 jours, 31/12/2026 → 01/01/2027 = 1 jour, comparaison, formatage `JJ/MM/AAAA` et date longue (`vendredi 1er janvier 2027`) | 11 | ✅ |
| Livres et adhérents | Ajout, unicité du code (R7), recherche insensible aux accents et à la casse (`miserables` → 101), recherche par code, par auteur, sans résultat, ajout d'adhérent, unicité du numéro (R7), recherche par nom et par numéro | 12 | ✅ |
| Prêts et règles | Prêt d'un livre disponible, numéro et date du jour, R4 (retour = jour + 14 jours), stock décrémenté, **R1** livre indisponible, message explicite, 2e et 3e prêts simultanés, **R2** 4e prêt refusé (quota 3), 3 prêts actifs, prolongation (+7 jours), **R6** 2e prolongation refusée, **R5** retard de 6 jours, **F17** amende 6 × 0,50 € = 3,00 €, compteurs retards/échéances, **R3** prêt refusé à un adhérent en retard, prolongation refusée en retard, **F3** suppression d'un livre prêté refusée, **F7** suppression d'un adhérent avec prêt refusée, retour en retard (date réelle, message 6 jours + 3,00 €), double retour refusé, livre de nouveau disponible, adhérent plus en retard, **F15** échéance à 2 jours, retour à temps sans amende, suppression d'un adhérent sans prêt, historique conservé, **F19** paramètres valides/invalides, nouveau quota appliqué immédiatement | 41 | ✅ |

Extrait de la sortie réelle :

```
== Prêts, retours, prolongations (F10 à F17, R1 à R6) ==
  [OK]    prêt d'un livre disponible
  [OK]    R4 : retour prévu = date du jour + 14 jours
  [OK]    R1 : prêt refusé si tous les exemplaires sont sortis
  [OK]    R2 : 4e prêt refusé (quota de 3 atteint)
  [OK]    R6 : deuxième prolongation refusée
  [OK]    R5 : prêt en retard de 6 jours détecté
  [OK]    F17 : amende = 6 jours × 0,50 € = 3,00 €
  [OK]    R3 : prêt refusé à un adhérent en retard
  ...
Résultat : 64 test(s) réussi(s), 0 échec(s)
```

## 3. Tests de scénarios (recette)

Chaque scénario part d'un dossier vierge : l'application crée le jeu d'exemple (8 livres, 4 adhérents, 4 prêts dont 3 en retard et 1 prêt terminé), puis reçoit une suite de saisies réelles (choix de menus, codes, numéros). Les sorties ci-dessous correspondent à une exécution du 31/12/2026.

| N° | Cas de test (cahier des charges §12 et règles) | Saisies (menus / valeurs) | Résultat attendu | Résultat obtenu | Statut |
|---|---|---|---|---|---|
| T1 | Prêter un livre disponible | `3` → livre `101` → adhérent `4` | Prêt enregistré, retour prévu = jour + 14 j | « Prêt enregistré avec succès. » Reçu n° 5 : Les Misérables, Leila Mansour, prêt 31/12/2026, retour prévu 14/01/2027 (+ 14 jours). Carte PRÊTS : 4 | ✅ |
| T2 | Prêter à nouveau un livre sans exemplaire libre (R1) | `3` → livre `104` → adhérent `4` | Refus, message explicite | « ✖ Livre indisponible : tous les exemplaires de « Germinal » sont déjà sortis. » Le livre 104 n'apparaît pas dans la liste des livres disponibles | ✅ |
| T3 | Dépasser le nombre maximum de prêts (R2) | `3` → `101`/`4`, `103`/`4`, `105`/`4` puis `106`/`4` | 3 prêts acceptés, le 4e refusé | 3 × « Prêt enregistré avec succès. » puis « ✖ Prêt refusé : quota atteint (3 prêts simultanés maximum pour Leila Mansour). » | ✅ |
| T4 | Rendre un livre en retard et vérifier jours de retard + amende | `4` → prêt `1` (Germinal, prévu le 07/11/2026) | Retour enregistré, 54 jours de retard, amende 27,00 €, carte RETARDS 3 → 2 | « ⚠ Livre rendu avec 54 jour(s) de retard. Amende à régler : 27,00 €. » Reçu : retard 54 jour(s), amende 27,00 € (à régler). Carte PRÊTS : 3 → 2 ; RETARDS : 3 → 2 | ✅ |
| T5 | Changer de mois ou d'année, années bissextiles | Tests unitaires (dates fixes) | Calculs exacts | 25/12/2026 + 14 j = 08/01/2027 ; 25/12/2026 + 7 j = 01/01/2027 ; 25/02/2028 + 5 j = 01/03/2028 ; 25/02/2027 + 5 j = 02/03/2027 ; 31/12/2026 → 01/01/2027 = 1 jour | ✅ |
| T6 | Fermer et rouvrir l'application (persistance) | Ajout livre `109` (*Le Guide du C*), quitter (`0`), relancer, menu `1` → `1` → recherche `109` | Le livre est toujours présent | 2e exécution : « 1 livre(s) trouvé(s) pour « 109 » » — ligne affichée : code 109, *Le Guide du C*, Dennis Ritchie, Informatique, 2024, Disponible 2/2 | ✅ |
| T7 | Saisies invalides (lettres, hors bornes, chaîne trop longue) | Menu : `abc`, `-1`, `9` ; recherche : 79 caractères ; puis `1`, `1`, Entrée | Refus et nouvelle demande, aucune donnée modifiée | « ✖ Saisie invalide : entrez un nombre entier entre 0 et 8. » (×3) ; « ✖ Texte trop long (63 caractères maximum). » puis « 8 livre(s) au catalogue » | ✅ |
| T8 | Adhérent en retard ne peut pas emprunter (R3) | `3` → livre `101` → adhérent `2` (Sarra Trabelsi, 1 prêt en retard) | Refus | « ✖ Prêt refusé : Sarra Trabelsi a un retard en cours. Régularisez d'abord son retour. » | ✅ |
| T9 | Prolonger un prêt, puis retenter (R6) | `3` → `101` → `4` (prêt `5`), puis `5` → prêt `5` (Les Misérables, prévu 14/01/2027) ; puis `5` → prêt `5` | 1re prolongation acceptée (+7 j), 2e refusée | « ✔ Prêt n° 5 prolongé de 7 jour(s). Nouvelle date de retour : 21/01/2027. » (ancienne date 14/01/2027) ; puis « ✖ Prolongation refusée : le prêt n° 5 a déjà été prolongé une fois. » | ✅ |
| T10 | Prolonger un prêt en retard | `5` → prêt `1` (en retard de 54 jours) | Refus | « ✖ Prolongation refusée : le prêt n° 1 est en retard. » | ✅ |
| T11 | Supprimer un livre prêté (F3) | `1` → `4` → `104` | Refus | « ✖ Suppression interdite : « Germinal » est actuellement prêté (1 exemplaire(s) en prêt). » | ✅ |
| T12 | Supprimer un livre non prêté | `1` → `4` → `107` → `o` | Suppression après confirmation | « ✔ Livre supprimé du catalogue. » Carte TITRES : 8 → 7 | ✅ |
| T13 | Supprimer un adhérent avec prêt en cours (F7) | `2` → `4` → `2` | Refus | « ✖ Suppression interdite : Sarra Trabelsi a un prêt en cours (1). » | ✅ |
| T14 | Inscrire un adhérent (F6) | `2` → `2` → `5`, `Dupont`, `Claire`, `06 11 22 33 44` | Adhérent ajouté, inscription = date du jour | « ✔ Inscription enregistrée : Claire Dupont (n° 5). » | ✅ |
| T15 | Modifier un livre (F2) | `1` → `3` → `101` puis Entrée (conserver) sur chaque champ | Valeurs conservées, confirmation | « ✔ Livre n° 101 modifié avec succès. » | ✅ |
| T16 | Modifier les paramètres (F19) | `8` → `1` → `21`, `4`, `10`, `0,75` | Paramètres enregistrés et appliqués | Règles affichées : 21 jours, 4 prêts, +10 jours, 0,75 €/jour ; `data/config.txt` contient `duree_pret=21`, `max_prets=4`, `duree_prolongation=10`, `amende_jour=0.75` | ✅ |
| T17 | Réinitialiser les données d'exemple | Ajout livre `109`, puis `8` → `2` → `o` | Retour au jeu d'exemple | « ✔ Données d'exemple rechargées (dates calculées par rapport à aujourd'hui). » Recherche `109` : 0 livre trouvé | ✅ |
| T18 | Recherche insensible aux accents | `1` → `1` → `miserables` | *Les Misérables* trouvé | 1 livre trouvé (code 101) | ✅ |
| T19 | Statistiques (F18) | `7` | Classements et graphique | Cartes : 4 prêts, 3 en cours, 3 en retard, 69,50 € d'amendes potentielles ; top livres et top adhérents (4 entrées chacun) ; barres : oct. 2026 = 2, nov. 2026 = 2 | ✅ |
| T20 | Suivi : retards, échéances, prêts terminés | `6` → `2`, puis `6` → `3`, puis `6` → `4` | Listes correctes | Retards : prêts 1, 2 et 3 (54, 46 et 39 jours), total 69,50 € ; Échéances : « Aucune échéance dans les 3 prochains jours. » ; Terminés : prêt 4 rendu le 14/10/2026 « À temps » | ✅ |
| T21 | Historique d'un adhérent (F9) | `2` → `5` → `1` | Fiche et prêts de l'adhérent | Fiche Amine Ben Salah (n° 1, inscrit le 27/04/2026, 1 prêt en cours, en retard) ; tableau : Les Misérables, prêt 01/11/2026, retour prévu 15/11/2026, « Retard 46 j » ; amendes potentielles 23,00 € | ✅ |
| T22 | Sauvegarde `.bak` | Toute modification | Copie `.bak` avant écriture | `data/` contient `livres.dat.bak`, `adherents.dat.bak`, `prets.dat.bak`, `config.txt.bak` après le premier enregistrement | ✅ |
| T23 | Fin de saisie brutale (flux fermé) | `1` puis fin de fichier | Sortie propre, données enregistrées | Code de sortie 0, panneau « À BIENTÔT », données conservées | ✅ |
| T24 | Options en ligne de commande | `--aide`, `--version`, `--xyz`, `--no-color` | Aide, version, erreur code 1, sortie sans codes ANSI | Conforme (option inconnue → message sur stderr et code 1 ; sortie redirigée → aucune séquence ANSI) | ✅ |

## 4. Vérification des fichiers de données

Après le premier lancement dans un dossier vierge :

```
data/livres.dat          1680 octets   (en-tête 16 octets + 8 livres × 208 octets)
data/adherents.dat        464 octets   (en-tête + 4 adhérents × 112 octets)
data/prets.dat            240 octets   (en-tête + 4 prêts × 56 octets)
data/config.txt           167 octets   (paramètres en texte lisible)
data/*.bak                             (sauvegardes créées avant chaque écriture)
```

Un fichier `.dat` corrompu (en-tête invalide) est automatiquement remplacé par son `.bak` s'il est valide ; sinon l'application le signale et recharge le jeu d'exemple.

## 5. Conclusion

- **64 / 64** tests unitaires réussis.
- **24 / 24** scénarios de recette validés, couvrant tous les cas du cahier des charges (§12), les règles R1 à R7 et les fonctionnalités F1 à F19.
- Aucun avertissement de compilation, aucune fuite de mémoire signalée (tableaux dynamiques libérés en fin de programme), aucune perte de données lors des fermetures.

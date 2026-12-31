# 📚 Bibliothèque Municipale — Gestion des prêts de livres

**Application en langage C (C99)** destinée à l'agent d'une bibliothèque municipale : elle permet de gérer le catalogue des livres, les adhérents, les prêts, les retours, les retards et les statistiques, avec une **interface console colorée** (thème bleu nuit et or) et des **données sauvegardées dans des fichiers**.

![C99](https://img.shields.io/badge/C-C99-0f1f3d?style=for-the-badge&logo=c&logoColor=e6c368)
![GCC](https://img.shields.io/badge/GCC-Windows%20%7C%20Linux-c8a24a?style=for-the-badge&logo=gnu&logoColor=1b1503)
![Console](https://img.shields.io/badge/Interface-console%20color%C3%A9e-1c3461?style=for-the-badge)

> **Projet de langage C — Année universitaire 2026–2027**
> Dépôt GitHub : <https://github.com/maamriamohamedamin-spec/bibliotheque-gestion-prets>

---

## 🖥️ Aperçu

![Écran d'accueil de l'application](rapport/captures/accueil.png)

| Catalogue des livres | Enregistrer un prêt |
|---|---|
| ![Catalogue](rapport/captures/livres.png) | ![Prêt](rapport/captures/pret.png) |
| **Retour avec amende** | **Statistiques** |
| ![Retour](rapport/captures/retour.png) | ![Statistiques](rapport/captures/stats.png) |
| **Prêts en retard** | **Prêts en cours** |
| ![Retards](rapport/captures/retards.png) | ![Prêts en cours](rapport/captures/encours.png) |

---

## ✨ Fonctionnalités

Toutes les fonctionnalités demandées dans le cahier des charges (F1 à F19) sont implémentées :

| Code | Fonctionnalité | Menu |
|---|---|---|
| F1–F5 | Livres : ajouter, modifier, supprimer (interdit si prêté), rechercher (code, titre, auteur, catégorie, sans tenir compte des accents), lister avec état *Disponible / Prêté* | 1 |
| F6–F9 | Adhérents : inscrire, modifier, supprimer (interdit si prêt en cours), rechercher (numéro, nom, prénom), historique des prêts | 2 |
| F10 | Enregistrer un prêt : contrôles automatiques (livre disponible, quota, aucun retard), date du jour, date de retour calculée | 3 |
| F11 | Enregistrer un retour : date réelle, livre de nouveau disponible, amende éventuelle | 4 |
| F12 | Prolonger un prêt : une seule fois, jamais en retard | 5 |
| F13–F16 | Prêts en cours, retards, échéances à 3 jours ou moins, alertes du jour sur le tableau de bord | 6 + accueil |
| F17 | Amende de retard calculée automatiquement (0,50 € par jour par défaut) | 4, 6, 7 |
| F18 | Statistiques : livres les plus empruntés, adhérents les plus actifs, prêts par mois (graphique en barres) | 7 |
| F19 | Paramètres : durée de prêt, quota, prolongation, amende + réinitialisation des données d'exemple | 8 |

### Règles de gestion appliquées

| Règle | Description |
|---|---|
| **R1** | Un livre ne peut pas être prêté si tous ses exemplaires sont déjà sortis. |
| **R2** | Un adhérent ne peut pas dépasser le nombre maximum de prêts simultanés (3 par défaut). |
| **R3** | Un adhérent en retard ne peut pas emprunter de nouveau livre. |
| **R4** | Date de retour prévue = date de prêt + durée de prêt (14 jours par défaut). |
| **R5** | Un prêt est en retard si la date du jour dépasse la date de retour prévue. |
| **R6** | Un prêt ne peut être prolongé qu'une seule fois (+7 jours par défaut), jamais s'il est en retard. |
| **R7** | Les codes de livre et les numéros d'adhérent sont uniques. |

---

## 🚀 Installation et lancement

### Option 1 — Exécutable Windows fourni (aucune compilation)

```bat
cd executable
bibliotheque.exe
```

L'exécutable `executable/bibliotheque.exe` est autonome (Windows 10/11, UTF-8, couleurs ANSI activées automatiquement). Il suffit de le lancer depuis le dossier qui contient le dossier `data/` (ou il le crée au premier lancement).

### Option 2 — Compiler soi-même

Prérequis : **GCC** (MinGW / TDM-GCC sous Windows, GCC sous Linux) et **GNU Make** (`make` sous Linux, `mingw32-make` sous Windows).

```bash
make            # construit bibliotheque.exe (Windows) ou bibliotheque (Linux)
make run        # compile puis lance l'application
make test       # compile et exécute les tests unitaires
make clean      # supprime les fichiers de compilation
```

Compilation directe possible :

```bash
gcc -std=c99 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -o bibliotheque main.c ui.c date_utils.c livre.c adherent.c pret.c config.c fichier.c stats.c
```

> Sous Windows, lancez l'application dans **Windows Terminal** (ou `cmd` récent) pour un affichage optimal des couleurs et des caractères UTF-8. Options : `--no-color` (sans couleurs), `--aide`, `--version`.

---

## 🧭 Utilisation

Le menu principal reprend exactement la structure du cahier des charges :

```
1. Gestion des livres
2. Gestion des adhérents
3. Enregistrer un prêt
4. Enregistrer un retour
5. Prolonger un prêt
6. Prêts en cours / retards / échéances
7. Statistiques
8. Paramètres
0. Quitter
```

- Au démarrage, le **tableau de bord** reprend la maquette : bandeau d'accueil, barre de navigation, indicateurs clés (titres au catalogue, adhérents inscrits, prêts en cours, échéances sous 3 jours, prêts en retard), **alertes du jour** et cartes de présentation, puis le menu principal.
- Au tout premier lancement, un **jeu de données d'exemple** est créé automatiquement dans `data/` (8 livres, 4 adhérents, 4 prêts dont 3 en retard et 1 prêt terminé, comme sur la maquette).
- Chaque saisie est contrôlée (nombres, longueurs, dates) et chaque suppression demande une confirmation.
- Le **manuel d'utilisation** complet se trouve dans [`docs/GUIDE_UTILISATION.md`](docs/GUIDE_UTILISATION.md).

---

## 🗂️ Architecture du code

```
bibliotheque-gestion-prets/
├── main.c            # point d'entrée, tableau de bord et menu principal
├── ui.c / ui.h       # interface : bannière, cartes, panneaux, tableaux, saisies contrôlées, couleurs ANSI
├── livre.c / livre.h         # catalogue : ajout, modification, suppression, recherche (F1–F5)
├── adherent.c / adherent.h   # adhérents : inscription, modification, historique (F6–F9)
├── pret.c / pret.h           # prêts, retours, prolongations, retards, alertes (F10–F17)
├── date_utils.c / date_utils.h  # dates : jour du jour, ajout de jours, différence, validation
├── fichier.c / fichier.h     # sauvegarde/chargement (data/*.dat, config.txt, .bak)
├── config.c / config.h       # paramètres de gestion (F19)
├── stats.c / stats.h         # statistiques (F18)
├── tests/
│   └── test_unites.c # 64 tests unitaires (dates, règles, catalogue)
├── data/             # données d'exemple : livres.dat, adherents.dat, prets.dat, config.txt
├── executable/
│   └── bibliotheque.exe  # exécutable Windows fourni
├── docs/
│   ├── GUIDE_UTILISATION.md  # manuel de l'agent
│   └── RAPPORT_TESTS.md      # rapport de tests
├── rapport/
│   ├── RAPPORT_PROJET.pdf    # rapport de projet (4 à 10 pages, avec captures)
│   └── captures/             # captures d'écran de l'application
├── Makefile
└── README.md
```

**Choix techniques**

- **C99 standard**, bibliothèques standard uniquement (`stdio.h`, `stdlib.h`, `string.h`, `time.h`, `stdint`/`ctype`), aucun dépendance externe.
- **Tableaux dynamiques** (`malloc`/`realloc`, doublés si besoin) libérés à la sortie ; capacité jusqu'à 10 000 livres, 2 000 adhérents et 200 000 prêts.
- **Dates** calculées par arithmétique de jours civils (aucun décalage de fuseau horaire, années bissextiles gérées) ; seule la date du jour utilise `time.h`.
- **Fichiers binaires** avec en-tête (magie + version + nombre d'enregistrements) : `data/livres.dat`, `data/adherents.dat`, `data/prets.dat`, et `data/config.txt` en texte lisible.
- **Fiabilité** : sauvegarde après chaque modification et à la fermeture, copie `.bak` avant chaque écriture, écriture atomique via un fichier `.tmp`, rechargement automatique depuis `.bak` si un fichier est corrompu.
- **Interface** : couleurs 24 bits (ANSI), activées automatiquement dans un terminal (Windows : mode *virtual terminal* + page de codes UTF-8), désactivées automatiquement si la sortie est redirigée ou si `NO_COLOR` est défini.

---

## 🧪 Tests

- **Tests unitaires** (`make test`) : 64 vérifications — dates (changements de mois/année, années bissextiles, différences), catalogue, adhérents, règles R1 à R7, amendes, paramètres. Résultat : **64 réussis / 0 échec**.
- **Tests de scénarios** (exécution réelle de l'application avec saisies scriptées) : prêt, refus (livre indisponible, quota, retard), retour en retard avec amende, prolongation unique, suppressions interdites, saisies invalides, persistance après fermeture/réouverture, sauvegardes `.bak`.

Le détail des cas, les résultats obtenus et les extraits de sortie sont dans [`docs/RAPPORT_TESTS.md`](docs/RAPPORT_TESTS.md).

---

## 📄 Documents du projet

| Document | Contenu |
|---|---|
| [`rapport/RAPPORT_PROJET.pdf`](rapport/RAPPORT_PROJET.pdf) | Rapport de projet (présentation, fonctionnalités, architecture, captures, tests, liens) |
| [`docs/GUIDE_UTILISATION.md`](docs/GUIDE_UTILISATION.md) | Manuel d'utilisation de l'agent de bibliothèque |
| [`docs/RAPPORT_TESTS.md`](docs/RAPPORT_TESTS.md) | Rapport de tests (unitaires et scénarios) |
| [`docs/PRESENTATION_SOUTENANCE.md`](docs/PRESENTATION_SOUTENANCE.md) | Plan de soutenance (10 minutes, répartition de la parole) |

**Lien du dépôt GitHub :** <https://github.com/maamriamohamedamin-spec/bibliotheque-gestion-prets>

**Version web (bonus, maquette interactive HTML/CSS/JS) :** <https://github.com/maamriamohamedamin-spec/bibliotheque-municipale-web> — démo en ligne : <https://maamriamohamedamin-spec.github.io/bibliotheque-municipale-web/>

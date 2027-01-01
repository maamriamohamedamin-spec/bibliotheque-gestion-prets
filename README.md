# 📚 Bibliothèque Municipale — Gestion des prêts de livres

**Application en langage C (C99)** destinée à l'agent d'une bibliothèque municipale : elle permet de gérer le catalogue des livres, les adhérents, les prêts, les retours, les retards et les paramètres, avec une **interface graphique à onglets et boutons** (fenêtre Windows native, thème bleu nuit et or, fidèle à la maquette HTML) et des **données sauvegardées dans des fichiers**. La version console colorée à menus reste fournie.

![C99](https://img.shields.io/badge/C-C99-0f1f3d?style=for-the-badge&logo=c&logoColor=e6c368)
![GCC](https://img.shields.io/badge/GCC-Windows%20%7C%20Linux-c8a24a?style=for-the-badge&logo=gnu&logoColor=1b1503)
![Interface](https://img.shields.io/badge/Interface-graphique%20Win32-1c3461?style=for-the-badge)

> **Projet de langage C — Année universitaire 2026–2027**
> Dépôt GitHub : <https://github.com/maamriamohamedamin-spec/bibliotheque-gestion-prets>

---

## 🖥️ Aperçu de l'application graphique

![Écran d'accueil de l'application](rapport/captures/gui_accueil.png)

| Catalogue des livres | Prêts et retours |
|---|---|
| ![Catalogue](rapport/captures/gui_livres.png) | ![Prêts](rapport/captures/gui_prets.png) |
| **Adhérents** | **Paramètres** |
| ![Adhérents](rapport/captures/gui_adherents.png) | ![Paramètres](rapport/captures/gui_params.png) |

<details><summary>Captures de la version console (menus 1 à 8 + 0)</summary>

| Accueil console | Prêt (console) |
|---|---|
| ![Accueil console](rapport/captures/accueil.png) | ![Prêt console](rapport/captures/pret.png) |
| **Retour avec amende** | **Statistiques** |
| ![Retour](rapport/captures/retour.png) | ![Statistiques](rapport/captures/stats.png) |

</details>

---

## ✨ Fonctionnalités

Toutes les fonctionnalités demandées dans le cahier des charges (F1 à F19) sont implémentées :

| Code | Fonctionnalité | Accès (interface graphique) |
|---|---|---|
| F1–F5 | Livres : ajouter, supprimer (interdit si prêté), rechercher (code, titre, auteur, sans tenir compte des accents), cartes avec état *Disponible / Prêté* | Onglet **Livres** |
| F6–F9 | Adhérents : inscrire, supprimer (interdit si prêt en cours), rechercher (numéro, nom, prénom), historique des prêts | Onglet **Adhérents** |
| F10 | Enregistrer un prêt : contrôles automatiques (livre disponible, quota, aucun retard), date du jour, date de retour calculée | Onglet **Prêts** |
| F11 | Enregistrer un retour : date réelle, livre de nouveau disponible, amende éventuelle | Onglet **Prêts** → bouton *Rendre* |
| F12 | Prolonger un prêt : une seule fois, jamais en retard | Onglet **Prêts** → bouton *Prolonger* |
| F13–F16 | Prêts en cours, retards, échéances à 3 jours ou moins, alertes du jour | Onglet **Accueil** et **Prêts** |
| F17 | Amende de retard calculée automatiquement (0,50 € par jour par défaut) | Onglet **Prêts**, Accueil |
| F18 | Statistiques : livres les plus empruntés, adhérents les plus actifs, prêts par mois (graphique en barres) | Version console (menu 7) |
| F19 | Paramètres : durée de prêt, quota, prolongation, amende + réinitialisation des données d'exemple | Onglet **Paramètres** |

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

Double-cliquez sur `executable\bibliotheque.exe` (application graphique). Au premier lancement, la fenêtre s'ouvre avec un jeu de données d'exemple dans le dossier `data/` (créé à côté de l'exécutable).

Si Windows affiche un avertissement « application non téléchargée fréquemment » : cliquez sur **Informations complémentaires**, puis **Exécuter quand même** (le fichier n'est pas signé numériquement, il n'est pas dangereux).

Version console (menus 1 à 8 + 0) : `executable\bibliotheque-console.exe`, à lancer dans Windows Terminal.

### Option 2 — Compiler soi-même

Prérequis : **GCC** (MinGW / TDM-GCC sous Windows, GCC sous Linux) et **GNU Make** (`make` sous Linux, `mingw32-make` sous Windows).

```bash
make            # application graphique : bibliotheque.exe (Windows)
make console    # version console : bibliotheque-console.exe (Windows)
make run        # compile puis lance l'application graphique
make test       # compile et exécute les tests unitaires
make clean      # supprime les fichiers de compilation
```

Compilation directe de l'application graphique :

```bash
gcc -std=c99 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -mwindows -o bibliotheque.exe gui.c ui.c date_utils.c livre.c adherent.c pret.c config.c fichier.c -lgdi32 -luser32 -lmsimg32
```

Compilation directe de la version console :

```bash
gcc -std=c99 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -o bibliotheque-console.exe main.c ui.c date_utils.c livre.c adherent.c pret.c config.c fichier.c stats.c
```

> Application graphique : option `--vue accueil|livres|adherents|prets|params` pour ouvrir directement un onglet. Version console : options `--no-color`, `--aide`, `--version`.

---

## 🧭 Utilisation

### Application graphique

- **Cinq onglets** en haut de la fenêtre : **Accueil**, **Livres**, **Adhérents**, **Prêts**, **Paramètres**.
- **Accueil** : indicateurs clés (titres, adhérents, prêts en cours, échéances sous 3 jours, retards) et alertes du jour (rouge = retard, jaune = échéance proche).
- **Livres** : recherche en direct, cartes de livres (couverture, code, année, état *Disponible / Prêté*), bouton *Supprimer* (avec confirmation), formulaire *Ajouter un livre*.
- **Adhérents** : recherche, tableau, boutons *Historique* et *Supprimer*, formulaire *Ajouter un adhérent*.
- **Prêts** : listes déroulantes Livre / Adhérent et bouton *Enregistrer le prêt* ; dans « Prêts en cours », boutons *Rendre* et *Prolonger* ; tableau « Prêts terminés ».
- **Paramètres** : durée de prêt, quota, prolongation, amende, bouton *Enregistrer*, bouton *Réinitialiser les données d'exemple* (confirmation).
- Chaque action affiche une **notification** en bas de la fenêtre (succès ou refus : livre indisponible, adhérent en retard, quota atteint, prolongation refusée…).
- Saisie au clavier dans les champs : `Tab` passe au champ suivant, `Entrée` valide le formulaire, `Échap` retire le focus. Molette de la souris pour faire défiler.

### Version console (cahier des charges)

Le menu principal reprend la structure demandée :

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

Le **manuel d'utilisation** complet se trouve dans [`docs/GUIDE_UTILISATION.md`](docs/GUIDE_UTILISATION.md).

---

## 🗂️ Architecture du code

```
bibliotheque-gestion-prets/
├── gui.c             # interface graphique Win32 : fenêtre, onglets, boutons, cartes, tableaux, formulaires
├── main.c            # version console : tableau de bord et menu principal (0 à 8)
├── ui.c / ui.h       # habillage et saisies de la version console (couleurs ANSI, tableaux, panneaux)
├── date_utils.c / date_utils.h  # dates : jour du jour, ajout de jours, différence, validation
├── livre.c / livre.h         # catalogue : ajout, modification, suppression, recherche (F1–F5)
├── adherent.c / adherent.h   # adhérents : inscription, modification, historique (F6–F9)
├── pret.c / pret.h           # prêts, retours, prolongations, retards, alertes (F10–F17)
├── fichier.c / fichier.h     # sauvegarde/chargement (data/*.dat, config.txt, .bak)
├── config.c / config.h       # paramètres de gestion (F19)
├── stats.c / stats.h         # statistiques (F18)
├── tests/
│   └── test_unites.c # 64 tests unitaires (dates, règles, catalogue)
├── data/             # données d'exemple : livres.dat, adherents.dat, prets.dat, config.txt
├── executable/
│   ├── bibliotheque.exe          # application graphique Windows fournie
│   └── bibliotheque-console.exe  # version console Windows fournie
├── docs/
│   ├── GUIDE_UTILISATION.md  # manuel de l'agent
│   ├── RAPPORT_TESTS.md      # rapport de tests
│   └── PRESENTATION_SOUTENANCE.md
├── rapport/
│   ├── RAPPORT_PROJET.pdf    # rapport de projet (9 pages, avec captures)
│   └── captures/             # captures d'écran (application graphique, console, version web)
├── Makefile
└── README.md
```

**Choix techniques**

- **C99** + **API Win32** du système pour l'interface graphique (GDI, user32, msimg32) : aucune bibliothèque externe à installer.
- **Interface graphique et version console partagent les mêmes modules métier** (`livre`, `adherent`, `pret`, `config`, `fichier`, `date_utils`) et les mêmes fichiers `data/`.
- **Tableaux dynamiques** (`malloc`/`realloc`) libérés à la sortie ; capacité jusqu'à 10 000 livres, 2 000 adhérents et 200 000 prêts.
- **Dates** calculées par arithmétique de jours civils (aucun décalage de fuseau horaire, années bissextiles gérées) ; seule la date du jour utilise `time.h`.
- **Fichiers binaires** avec en-tête (magie + version + nombre d'enregistrements) : `data/livres.dat`, `data/adherents.dat`, `data/prets.dat`, et `data/config.txt` en texte lisible.
- **Fiabilité** : sauvegarde après chaque action et à la fermeture, copie `.bak` avant chaque écriture, écriture atomique via un fichier `.tmp`, rechargement automatique depuis `.bak` si un fichier est corrompu.

---

## 🧪 Tests

- **Tests unitaires** (`make test`) : 64 vérifications — dates (changements de mois/année, années bissextiles, différences), catalogue, adhérents, règles R1 à R7, amendes, paramètres. Résultat : **64 réussis / 0 échec**.
- **Tests de scénarios** (exécution réelle de l'application avec saisies scriptées) : prêt, refus (livre indisponible, quota, retard), retour en retard avec amende, prolongation unique, suppressions interdites, saisies invalides, persistance après fermeture/réouverture, sauvegardes `.bak`.
- **Interface graphique** : clics et frappe clavier envoyés à la fenêtre pour vérifier le retour d'un prêt (notification « Livre rendu avec 54 j de retard. Amende : 27,00 €. »), la recherche en direct, le changement d'onglet et l'enregistrement dans `data/`.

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

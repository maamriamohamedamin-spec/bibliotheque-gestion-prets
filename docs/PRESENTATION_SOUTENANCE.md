# Soutenance — Bibliothèque Municipale (10 minutes maximum)

> **Consignes** : présentation de **10 minutes maximum**, tous les membres du groupe prennent la parole. Validation le **mardi 05/01/2027 à 13 h**. Ce plan répartit la parole entre **3 membres (A, B, C)** ; à adapter selon la taille du groupe (voir § Répartition).

## Plan minuté (total ≈ 9 min 30, marge de 30 s)

| Temps | Séquence | Qui parle | Support |
|---|---|---|---|
| 0:00 – 0:45 | **Introduction** : contexte (suivi papier → oublis, retards, pertes), objectif, annonce du plan | A | Slides 1–2 |
| 0:45 – 2:15 | **Démonstration guidée 1 — accueil et livres** : tableau de bord, alertes, onglet Livres, recherche « miserables », ajout d'un livre | A | Appli + slide 3 |
| 2:15 – 4:30 | **Cœur métier — prêts, retours, règles** : prêt d'un livre, refus (livre indisponible, adhérent en retard, quota), retour en retard avec amende 27,00 €, prolongation unique | B | Appli + slides 4–5 |
| 4:30 – 5:45 | **Suivi et historique** : prêts en cours, retards, échéances, historique d'un adhérent ; statistiques en version console | B | Appli + slide 6 |
| 5:45 – 7:15 | **Architecture technique** : interface graphique Win32 (`gui.c`) + 9 modules métier, structures C, dates sans dérive, fichiers binaires + `.bak` + écriture atomique | C | Slides 7–8 |
| 7:15 – 8:30 | **Qualité : tests et interface** : 64 tests unitaires, 24 scénarios de recette, 0 avertissement ; charte bleu nuit / or fidèle à la maquette HTML | C | Slides 9–10 |
| 8:30 – 9:30 | **Conclusion, perspectives et lien GitHub** : bilan, évolutions (CSV, réservations, notifications), remerciements, questions | A | Slide 11 |

## Ce qu'il faut montrer à l'écran (démo, 3 min 30)

Préparer **deux fenêtres** : l'application graphique ouverte (avec les données d'exemple) et le dépôt GitHub. Ordre conseillé :

1. **Onglet Accueil** : montrer le bandeau, les 5 cartes, les alertes du jour (3 retards : 54, 46 et 39 jours ; 0 échéance sous 3 jours) et les cartes de présentation.
2. **Onglet Livres** : taper `miserables` dans la recherche (résultat unique malgré l'absence d'accent), effacer, puis montrer l'état *Prêté* de *Germinal*.
3. **Onglet Prêts** : choisir *Germinal* → refus « livre indisponible » ; puis *Les Misérables* + *Sarra Trabelsi* → refus « retard en cours » ; puis *Les Misérables* + *Leila Mansour* → notification « Prêt enregistré. Retour prévu le … » (+ 14 jours).
4. **Onglet Prêts → Rendre** sur le prêt de *Germinal* : notification 54 jours de retard, amende 27,00 €, ligne déplacée dans « Prêts terminés ».
5. **Onglet Prêts → Prolonger** sur le prêt créé à l'étape 3 (14/01 → 21/01/2027), puis retenter → refus « déjà prolongé ».
6. **Onglet Adhérents → Historique** : montrer les prêts d'un adhérent.
7. **Onglet Paramètres** : montrer les règles modifiables (ne pas modifier pendant la démo, ou revenir en arrière).
8. **Version console (optionnel)** : `bibliotheque-console.exe` → menu 7 statistiques (top livres, top adhérents, barres par mois).
9. **GitHub** : montrer l'arborescence, le README et le rapport.

> Astuce : fermer puis relancer l'application après la démo pour prouver la persistance des données ; penser à *Paramètres → Réinitialiser les données d'exemple* avant le passage.

## Répartition de la parole

| Groupe | Découpage conseillé |
|---|---|
| 3 membres | A : intro + livres + conclusion — B : prêts/retours + suivi/stats — C : architecture + tests/interface |
| 4 membres | A : intro + accueil — B : livres + prêts/retours — C : suivi/stats + architecture — D : tests + conclusion + GitHub |
| 2 membres | A : intro + démo complète — B : architecture + tests + conclusion |

**Chaque membre doit parler au moins 1 min 30** pour que la participation soit visible.

## Trame détaillée (à apprendre, pas à lire)

### A — Introduction (45 s)
- « Dans une bibliothèque municipale, suivre les prêts sur papier provoque des oublis, des retards non détectés et des pertes de livres. »
- « Notre application en langage C permet à l'agent d'enregistrer livres, adhérents, prêts et retours, de calculer automatiquement les dates de retour et les amendes, et de repérer les retards. »
- « Nous allons vous montrer l'application en fonctionnement, puis son architecture et ses tests. »

### A — Accueil et livres (1 min 30)
- Tableau de bord : titres, adhérents, prêts en cours, échéances ≤ 3 jours, retards ; alertes du jour.
- Catalogue : recherche insensible aux accents, état *Disponible / Prêté*, contrôle des codes uniques, suppression interdite si un exemplaire est prêté.

### B — Prêts, retours, règles (2 min 15)
- Prêt : seuls les livres disponibles sont proposés ; l'application vérifie **R1** (exemplaire libre), **R2** (3 prêts maximum), **R3** (aucun retard en cours), puis applique **R4** (retour = jour + 14 jours).
- Refus explicites : « Livre indisponible… », « Prêt refusé : … a un retard en cours… », « quota atteint… ».
- Retour : date réelle, livre de nouveau disponible, amende = jours de retard × 0,50 € (**R5**). Exemple : Germinal, 54 jours → 27,00 €.
- Prolongation : une seule fois, +7 jours, jamais en retard (**R6**).

### B — Suivi et statistiques (1 min 15)
- Menu 6 : prêts en cours, retards (total des amendes potentielles), échéances, prêts terminés, alertes.
- Menu 7 : top 5 livres, top 5 adhérents, prêts par mois.

### C — Architecture (1 min 30)
- Interface graphique `gui.c` (API Win32 : onglets, boutons, cartes, tableaux, formulaires) qui appelle les 9 modules métier : `main` et `ui` (version console), `livre`, `adherent`, `pret`, `date_utils`, `fichier`, `config`, `stats` (+ `tests`).
- Structures `Livre`, `Adherent`, `Pret`, `Date` conformes au cahier des charges ; tableaux dynamiques libérés (`malloc`/`free`).
- Dates calculées en jours civils (changements de mois, d'année, années bissextiles) ; seule la date du jour utilise `time.h`.
- Fichiers binaires `livres.dat`, `adherents.dat`, `prets.dat` + `config.txt` ; sauvegarde après chaque modification, copie `.bak`, écriture atomique `.tmp` → `.dat`, reprise automatique sur `.bak`.

### C — Tests et interface (1 min 15)
- 64 tests unitaires réussis (`make test`), 24 scénarios de recette (prêt, refus, retour en retard, prolongation, persistance, saisies invalides…), 0 avertissement avec `-Wall -Wextra`.
- Interface : application graphique fidèle à la maquette HTML (onglets, bandeau d'accueil, étagère de 9 livres, cartes de livres, tableaux, boutons, listes déroulantes, confirmation, notifications) ; version console conservée (menus 1 à 8 + 0, couleurs ANSI).

### A — Conclusion (1 min)
- Bilan : 19/19 fonctionnalités, 7/7 règles, livrables complets.
- Perspectives : export CSV, réservation, notifications, multi-agents, statistiques dans la fenêtre graphique.
- « Le code source, l'exécutable, le manuel, les tests et le rapport sont sur GitHub : github.com/maamriamohamedamin-spec/bibliotheque-gestion-prets. Merci de votre attention. »

## Checklist avant le 05/01/2027

- [ ] Rapport déposé via le formulaire **au plus tard le dimanche 03/01/2027 à minuit** (PDF avec le lien GitHub).
- [ ] Dépôt GitHub **public** vérifié (ouvrir le lien en navigation privée).
- [ ] Tester `executable/bibliotheque.exe` (application graphique) sur la machine de présentation ; garder `executable/bibliotheque-console.exe` en secours.
- [ ] Restaurer les données d'exemple avant la démo : onglet Paramètres → Réinitialiser les données d'exemple.
- [ ] Chronométrer la présentation en entier (≤ 10 min), chaque membre a répété sa partie.
- [ ] Prévoir une clé USB avec le PDF du rapport et l'exécutable (secours si pas d'internet).
- [ ] Ordre de passage : à consulter auprès de l'enseignant.

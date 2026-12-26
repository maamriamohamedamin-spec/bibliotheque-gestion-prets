# Guide d'utilisation — Application de la Bibliothèque Municipale

Ce manuel s'adresse à **l'agent de la bibliothèque**. Il explique, étape par étape, comment utiliser l'application de gestion des prêts. Aucune connaissance informatique avancée n'est nécessaire.

---

## 1. Lancer l'application

1. Ouvrez le dossier de l'application.
2. Sous Windows, double-cliquez sur `executable\bibliotheque.exe` (ou, si vous avez compilé le projet, sur `bibliotheque.exe` à la racine).
   Sous Linux, tapez `make run` dans le dossier du projet.
3. L'écran d'accueil s'affiche : bannière, **cartes de synthèse**, **alertes du jour** et **menu principal**.

> 💡 Utilisez de préférence **Windows Terminal** (ou une fenêtre de console récente) pour profiter des couleurs et des caractères accentués. Si les couleurs ne s'affichent pas, tapez `bibliotheque.exe --no-color`.

**Au premier lancement**, l'application crée automatiquement un jeu de données d'exemple (8 livres, 4 adhérents, 4 prêts) pour découvrir le fonctionnement. Vous pouvez le remplacer par vos propres données à tout moment.

---

## 2. Lire le tableau de bord

| Carte | Signification |
|---|---|
| **TITRES** | Nombre de livres différents au catalogue |
| **ADHÉRENTS** | Nombre d'adhérents inscrits |
| **PRÊTS** | Prêts en cours (non encore rendus) |
| **ÉCHÉANCES** | Prêts à rendre dans 3 jours ou moins |
| **RETARDS** | Prêts dont la date de retour est dépassée |

Le panneau **ALERTES DU JOUR** liste les retards (en rouge, avec l'amende) et les échéances proches (en jaune). S'il n'y a rien à signaler, un message vert l'indique.

---

## 3. Gestion des livres (menu 1)

| Choix | Action | À savoir |
|---|---|---|
| 1 | Afficher / rechercher | Tapez un code, un titre, un auteur ou une catégorie, puis Entrée. Laissez vide pour tout afficher. La recherche ignore les majuscules et les accents (`miserables` trouve *Les Misérables*). La colonne **État** indique `Disponible 2/3` (2 exemplaires libres sur 3) ou `Prêté 0/1` (aucun exemplaire libre). |
| 2 | Ajouter un livre | Saisissez le code (unique), le titre, l'auteur, la catégorie (Entrée = « Divers »), l'année et le nombre d'exemplaires. |
| 3 | Modifier un livre | Saisissez le code, puis les nouvelles valeurs. **Appuyez sur Entrée pour conserver une valeur existante.** Le nombre d'exemplaires ne peut pas descendre sous le nombre d'exemplaires actuellement prêtés. |
| 4 | Supprimer un livre | Impossible si un exemplaire est prêté. Une confirmation `(o/n)` est demandée. |

---

## 4. Gestion des adhérents (menu 2)

| Choix | Action | À savoir |
|---|---|---|
| 1 | Afficher / rechercher | Recherche par numéro, nom ou prénom. Les colonnes indiquent le nombre de prêts en cours et le statut (**À jour** / **En retard**). |
| 2 | Inscrire un adhérent | Numéro unique, nom, prénom, téléphone facultatif (chiffres, espaces, `+ - . ( )`, 14 caractères max). La date d'inscription est la date du jour. |
| 3 | Modifier un adhérent | Entrée conserve la valeur existante. |
| 4 | Supprimer un adhérent | Impossible s'il a un prêt en cours. Confirmation demandée. |
| 5 | Historique des prêts | Saisissez le numéro : la fiche de l'adhérent et tous ses prêts (en cours et terminés) s'affichent. |

---

## 5. Enregistrer un prêt (menu 3)

1. Le tableau des **livres disponibles** s'affiche (code, titre, auteur, catégorie, stock disponible). Les livres dont tous les exemplaires sont sortis n'apparaissent pas.
2. Le tableau des **adhérents** indique le nombre de prêts en cours et le statut de chacun.
3. Tapez le **code du livre**, puis le **numéro de l'adhérent**.
4. L'application vérifie les règles et affiche un reçu **PRÊT ENREGISTRÉ** avec la date du prêt et la date de retour prévue.

**Motifs de refus possibles** (message explicite affiché) :

| Message | Cause | Solution |
|---|---|---|
| `Livre indisponible : tous les exemplaires de « … » sont déjà sortis.` | Aucun exemplaire libre (R1) | Attendre un retour ou choisir un autre livre |
| `Prêt refusé : … a un retard en cours.` | L'adhérent a un prêt en retard (R3) | Enregistrer d'abord le retour en retard (menu 4) |
| `Prêt refusé : quota atteint (3 prêts simultanés maximum…).` | L'adhérent a déjà 3 prêts en cours (R2) | Rendre un livre ou modifier le quota (menu 8) |
| `Livre introuvable…` / `Adhérent introuvable…` | Code ou numéro erroné | Vérifier la saisie |

---

## 6. Enregistrer un retour (menu 4)

1. La liste des **prêts en cours** s'affiche avec le numéro de prêt, la date prévue et l'état (`2 j restants`, `Retard 6 j`…).
2. Tapez le **numéro du prêt** à rendre.
3. Le reçu **RETOUR ENREGISTRÉ** indique la date de retour réelle, le retard éventuel et **l'amende à régler** (0,50 € par jour de retard par défaut). Le livre redevient immédiatement disponible.

> Une amende est due pour chaque jour écoulé après la date de retour prévue. Le paiement se fait hors application ; l'application calcule et affiche le montant.

---

## 7. Prolonger un prêt (menu 5)

1. La liste des prêts en cours s'affiche. L'astérisque `*` signale un prêt déjà prolongé.
2. Tapez le **numéro du prêt**.
3. En cas de succès, la nouvelle date de retour est affichée (+7 jours par défaut).

**Refus possibles :** prêt déjà prolongé une fois (R6), prêt en retard, prêt déjà rendu.

---

## 8. Suivi : prêts en cours, retards, échéances (menu 6)

| Choix | Contenu |
|---|---|
| 1 | **Tous les prêts en cours**, classés par date de retour, avec jours restants ou retard |
| 2 | **Prêts en retard** : jours de retard, amende par prêt et **total des amendes potentielles** |
| 3 | **Échéances proches** : prêts à rendre dans 3 jours ou moins |
| 4 | **Prêts terminés** : historique des retours (à temps ou en retard) |
| 5 | **Alertes du jour** : résumé des retards et échéances |

---

## 9. Statistiques (menu 7)

- Cartes de synthèse : nombre total de prêts, prêts en cours, prêts en retard, amendes potentielles.
- **Livres les plus empruntés** (top 5) et **adhérents les plus actifs** (top 5).
- **Prêts par mois** sur les 12 derniers mois, sous forme de graphique en barres.

---

## 10. Paramètres (menu 8)

| Choix | Action |
|---|---|
| 1 | Modifier la **durée de prêt** (1–365 jours), le **nombre maximum de prêts** par adhérent (1–50), la **durée de prolongation** (1–365 jours) et **l'amende par jour** (0–1000 €). Entrée conserve la valeur actuelle. Les nouveaux réglages s'appliquent immédiatement aux nouveaux prêts et aux calculs d'amende. |
| 2 | **Réinitialiser les données d'exemple** : remplace toutes les données par le jeu de démonstration (les dates sont recalculées par rapport à aujourd'hui). Confirmation demandée. |

---

## 11. Quitter (menu 0)

Toutes les données sont enregistrées automatiquement à chaque modification et à la fermeture. Vous pouvez aussi fermer la fenêtre ou appuyer sur `Ctrl+Z` puis Entrée (Windows) / `Ctrl+D` (Linux) : l'application enregistre et s'arrête proprement.

---

## 12. Où sont enregistrées les données ?

| Fichier | Contenu |
|---|---|
| `data/livres.dat` | Catalogue des livres (binaire) |
| `data/adherents.dat` | Fiches des adhérents (binaire) |
| `data/prets.dat` | Prêts et retours (binaire) |
| `data/config.txt` | Paramètres (texte lisible) |
| `data/*.bak` | Copie de sauvegarde automatique du fichier avant chaque écriture |

**Sauvegarde manuelle :** copiez le dossier `data/` sur une clé USB ou dans un autre dossier. Pour restaurer, remplacez le fichier abîmé par son fichier `.bak` (retirez l'extension `.bak`) ou remettez le dossier copié à la place. Si un fichier `.dat` est illisible, l'application tente automatiquement de le recharger depuis son `.bak`.

---

## 13. Questions fréquentes

**Les couleurs ne s'affichent pas ou les cadres sont décalés.**
Utilisez Windows Terminal (recommandé) et agrandissez la fenêtre à au moins 100 colonnes. Vous pouvez aussi lancer `bibliotheque.exe --no-color` pour un affichage sans couleurs.

**Les accents s'affichent mal.**
Vérifiez que la console est en UTF-8 (l'application active automatiquement la page de codes 65001 sous Windows 10/11). Évitez les anciennes consoles Windows.

**Je veux repartir de zéro.**
Menu 8 → 2 (Réinitialiser les données d'exemple), ou supprimez le contenu du dossier `data/` puis relancez l'application (le jeu d'exemple sera recréé). Pour un catalogue vide, supprimez les livres et adhérents depuis les menus 1 et 2.

**J'ai saisi une lettre au lieu d'un nombre.**
L'application refuse la saisie et redemande la valeur (`Saisie invalide : entrez un nombre entier entre …`). Aucune donnée n'est perdue.

**Ai-je perdu mes données en fermant la fenêtre ?**
Non : chaque ajout, modification, prêt, retour, prolongation ou paramètre est enregistré immédiatement sur le disque.

# Guide d'utilisation — Application de la Bibliothèque Municipale

Ce manuel s'adresse à **l'agent de la bibliothèque**. Il explique, étape par étape, comment utiliser l'application de gestion des prêts. Aucune connaissance informatique avancée n'est nécessaire.

---

## 2. Lancer l'application

1. Ouvrez le dossier de l'application.
2. Sous Windows, double-cliquez sur `executable\bibliotheque.exe` : l'**application graphique** s'ouvre dans une fenêtre (onglets et boutons).
   Si Windows affiche un avertissement, cliquez sur **Informations complémentaires** puis **Exécuter quand même**.
3. La version console (menus numérotés 1 à 8 + 0) reste disponible avec `executable\bibliotheque-console.exe`, à lancer dans Windows Terminal.

**Au premier lancement**, l'application crée automatiquement un jeu de données d'exemple (8 livres, 4 adhérents, 4 prêts) dans le dossier `data/`. Vous pouvez le remplacer par vos propres données à tout moment.

---

## 2. Utiliser l'interface graphique (onglets et boutons)

La fenêtre comporte cinq onglets en haut : **Accueil**, **Livres**, **Adhérents**, **Prêts**, **Paramètres**. Un clic sur un onglet change d'écran. La molette de la souris fait défiler la page.

| Onglet | Ce que vous pouvez faire |
|---|---|
| **Accueil** | Lire les indicateurs clés (titres, adhérents, prêts en cours, échéances sous 3 jours, retards) et les **alertes du jour** (rouge = retard, jaune = échéance proche). Les boutons du bandeau ouvrent directement *Prêts* ou *Livres*. |
| **Livres** | Taper dans le champ de recherche pour filtrer en direct (code, titre, auteur, sans tenir compte des accents). Chaque carte indique l'état *Disponible (x/y)* ou *Prêté*. Le bouton **Supprimer** demande une confirmation ; impossible si un exemplaire est prêté. En bas, le formulaire **Ajouter un livre** : code, titre, auteur, catégorie, année, exemplaires, puis **Ajouter**. |
| **Adhérents** | Rechercher par numéro ou nom. Le bouton **Historique** affiche tous les prêts de l'adhérent sous le tableau. Le bouton **Supprimer** demande une confirmation ; impossible si un prêt est en cours. En bas, **Ajouter un adhérent** : numéro, nom, prénom, téléphone, puis **Ajouter**. |
| **Prêts** | Choisir le **Livre** et l'**Adhérent** dans les listes déroulantes, puis **Enregistrer le prêt**. Dans « Prêts en cours », **Rendre** enregistre le retour (avec l'amende éventuelle) et **Prolonger** ajoute 7 jours (une seule fois, jamais en retard). |
| **Paramètres** | Modifier la durée de prêt, le quota, la prolongation et l'amende, puis **Enregistrer**. Le bouton **Réinitialiser les données d'exemple** remet les données de démonstration (confirmation demandée). |

**Messages** : chaque action affiche une notification en bas de la fenêtre : « Prêt enregistré. Retour prévu le … », « Livre rendu avec 54 j de retard. Amende : 27,00 €. », ou un refus : « Livre indisponible… », « Prêt refusé : … a un retard en cours… », « quota atteint… », « Suppression interdite… ».

**Clavier** : `Tab` passe au champ suivant, `Entrée` valide le formulaire en cours, `Échap` ferme une confirmation ou retire le focus.

> Les rubriques suivantes (sections 3 à 14) décrivent la **version console** : mêmes règles, mêmes données, menus numérotés.

---

## 3. Lire le tableau de bord

| Carte | Signification |
|---|---|
| **TITRES** | Nombre de livres différents au catalogue |
| **ADHÉRENTS** | Nombre d'adhérents inscrits |
| **PRÊTS** | Prêts en cours (non encore rendus) |
| **ÉCHÉANCES** | Prêts à rendre dans 3 jours ou moins |
| **RETARDS** | Prêts dont la date de retour est dépassée |

Le panneau **ALERTES DU JOUR** liste les retards (en rouge, avec l'amende) et les échéances proches (en jaune). S'il n'y a rien à signaler, un message vert l'indique.

---

## 4. Gestion des livres (menu 1)

| Choix | Action | À savoir |
|---|---|---|
| 1 | Afficher / rechercher | Tapez un code, un titre, un auteur ou une catégorie, puis Entrée. Laissez vide pour tout afficher. La recherche ignore les majuscules et les accents (`miserables` trouve *Les Misérables*). La colonne **État** indique `Disponible 2/3` (2 exemplaires libres sur 3) ou `Prêté 0/1` (aucun exemplaire libre). |
| 2 | Ajouter un livre | Saisissez le code (unique), le titre, l'auteur, la catégorie (Entrée = « Divers »), l'année et le nombre d'exemplaires. |
| 3 | Modifier un livre | Saisissez le code, puis les nouvelles valeurs. **Appuyez sur Entrée pour conserver une valeur existante.** Le nombre d'exemplaires ne peut pas descendre sous le nombre d'exemplaires actuellement prêtés. |
| 4 | Supprimer un livre | Impossible si un exemplaire est prêté. Une confirmation `(o/n)` est demandée. |

---

## 5. Gestion des adhérents (menu 2)

| Choix | Action | À savoir |
|---|---|---|
| 1 | Afficher / rechercher | Recherche par numéro, nom ou prénom. Les colonnes indiquent le nombre de prêts en cours et le statut (**À jour** / **En retard**). |
| 2 | Inscrire un adhérent | Numéro unique, nom, prénom, téléphone facultatif (chiffres, espaces, `+ - . ( )`, 14 caractères max). La date d'inscription est la date du jour. |
| 3 | Modifier un adhérent | Entrée conserve la valeur existante. |
| 4 | Supprimer un adhérent | Impossible s'il a un prêt en cours. Confirmation demandée. |
| 5 | Historique des prêts | Saisissez le numéro : la fiche de l'adhérent et tous ses prêts (en cours et terminés) s'affichent. |

---

## 6. Enregistrer un prêt (menu 3)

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

## 7. Enregistrer un retour (menu 4)

1. La liste des **prêts en cours** s'affiche avec le numéro de prêt, la date prévue et l'état (`2 j restants`, `Retard 6 j`…).
2. Tapez le **numéro du prêt** à rendre.
3. Le reçu **RETOUR ENREGISTRÉ** indique la date de retour réelle, le retard éventuel et **l'amende à régler** (0,50 € par jour de retard par défaut). Le livre redevient immédiatement disponible.

> Une amende est due pour chaque jour écoulé après la date de retour prévue. Le paiement se fait hors application ; l'application calcule et affiche le montant.

---

## 8. Prolonger un prêt (menu 5)

1. La liste des prêts en cours s'affiche. L'astérisque `*` signale un prêt déjà prolongé.
2. Tapez le **numéro du prêt**.
3. En cas de succès, la nouvelle date de retour est affichée (+7 jours par défaut).

**Refus possibles :** prêt déjà prolongé une fois (R6), prêt en retard, prêt déjà rendu.

---

## 9. Suivi : prêts en cours, retards, échéances (menu 6)

| Choix | Contenu |
|---|---|
| 1 | **Tous les prêts en cours**, classés par date de retour, avec jours restants ou retard |
| 2 | **Prêts en retard** : jours de retard, amende par prêt et **total des amendes potentielles** |
| 3 | **Échéances proches** : prêts à rendre dans 3 jours ou moins |
| 4 | **Prêts terminés** : historique des retours (à temps ou en retard) |
| 5 | **Alertes du jour** : résumé des retards et échéances |

---

## 10. Statistiques (menu 7)

- Cartes de synthèse : nombre total de prêts, prêts en cours, prêts en retard, amendes potentielles.
- **Livres les plus empruntés** (top 5) et **adhérents les plus actifs** (top 5).
- **Prêts par mois** sur les 12 derniers mois, sous forme de graphique en barres.

---

## 11. Paramètres (menu 8)

| Choix | Action |
|---|---|
| 1 | Modifier la **durée de prêt** (1–365 jours), le **nombre maximum de prêts** par adhérent (1–50), la **durée de prolongation** (1–365 jours) et **l'amende par jour** (0–1000 €). Entrée conserve la valeur actuelle. Les nouveaux réglages s'appliquent immédiatement aux nouveaux prêts et aux calculs d'amende. |
| 2 | **Réinitialiser les données d'exemple** : remplace toutes les données par le jeu de démonstration (les dates sont recalculées par rapport à aujourd'hui). Confirmation demandée. |

---

## 12. Quitter (menu 0)

Toutes les données sont enregistrées automatiquement à chaque modification et à la fermeture. Vous pouvez aussi fermer la fenêtre ou appuyer sur `Ctrl+Z` puis Entrée (Windows) / `Ctrl+D` (Linux) : l'application enregistre et s'arrête proprement.

---

## 13. Où sont enregistrées les données ?

| Fichier | Contenu |
|---|---|
| `data/livres.dat` | Catalogue des livres (binaire) |
| `data/adherents.dat` | Fiches des adhérents (binaire) |
| `data/prets.dat` | Prêts et retours (binaire) |
| `data/config.txt` | Paramètres (texte lisible) |
| `data/*.bak` | Copie de sauvegarde automatique du fichier avant chaque écriture |

**Sauvegarde manuelle :** copiez le dossier `data/` sur une clé USB ou dans un autre dossier. Pour restaurer, remplacez le fichier abîmé par son fichier `.bak` (retirez l'extension `.bak`) ou remettez le dossier copié à la place. Si un fichier `.dat` est illisible, l'application tente automatiquement de le recharger depuis son `.bak`.

---

## 14. Questions fréquentes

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

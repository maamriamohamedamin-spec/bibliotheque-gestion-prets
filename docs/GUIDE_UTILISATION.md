# Guide d'utilisation — Application de la Bibliothèque Municipale

Ce manuel s'adresse à **l'agent de la bibliothèque**. Il explique, étape par étape, comment utiliser l'application de gestion des prêts. Aucune connaissance informatique avancée n'est nécessaire.

---

## 1. Lancer l'application

1. Ouvrez le dossier de l'application.
2. Sous Windows, double-cliquez sur `executable\bibliotheque.exe` : l'**application graphique** s'ouvre dans une fenêtre (onglets et boutons).
   Si Windows affiche un avertissement, cliquez sur **Informations complémentaires** puis **Exécuter quand même**.

**Au premier lancement**, l'application crée automatiquement un jeu de données d'exemple (8 livres, 4 adhérents, 4 prêts) dans le dossier `data/`. Vous pouvez le remplacer par vos propres données à tout moment.

---

## 2. Utiliser l'interface (onglets et boutons)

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

---

## 3. Lire le tableau de bord (Accueil)

| Carte | Signification |
|---|---|
| **TITRES** | Nombre de livres différents au catalogue |
| **ADHÉRENTS** | Nombre d'adhérents inscrits |
| **PRÊTS** | Prêts en cours (non encore rendus) |
| **ÉCHÉANCES** | Prêts à rendre dans 3 jours ou moins |
| **RETARDS** | Prêts dont la date de retour est dépassée |

Le panneau **ALERTES DU JOUR** liste les retards (en rouge, avec l'amende) et les échéances proches (en jaune). S'il n'y a rien à signaler, un message vert l'indique.

---

## 4. Gestion des livres (onglet Livres)

- **Rechercher** : tapez un code, un titre, un auteur ou une catégorie dans le champ de recherche. La recherche ignore les majuscules et les accents (`miserables` trouve *Les Misérables*). Chaque carte indique *Disponible x/y* (x exemplaires libres sur y) ou *Prêté* (aucun exemplaire libre).
- **Ajouter un livre** : formulaire en bas de l'onglet. Saisissez le code (unique), le titre, l'auteur, la catégorie, l'année et le nombre d'exemplaires, puis cliquez sur **Ajouter**.
- **Supprimer un livre** : bouton **Supprimer** sur la carte, puis confirmation. Impossible si un exemplaire est prêté (message « Suppression interdite… »).

---

## 5. Gestion des adhérents (onglet Adhérents)

- **Rechercher** : champ de recherche par numéro, nom ou prénom. Le tableau indique le nombre de prêts en cours et le statut (**À jour** / **En retard**).
- **Inscrire un adhérent** : formulaire en bas de l'onglet. Numéro unique, nom, prénom, téléphone facultatif (chiffres, espaces, `+ - . ( )`, 14 caractères max). La date d'inscription est la date du jour.
- **Historique des prêts** : bouton **Historique** sur la ligne de l'adhérent : la fiche et tous ses prêts (en cours et terminés) s'affichent.
- **Supprimer un adhérent** : bouton **Supprimer** + confirmation. Impossible s'il a un prêt en cours.

---

## 6. Enregistrer un prêt (onglet Prêts)

1. Choisissez le **Livre** dans la liste déroulante : seuls les livres ayant au moins un exemplaire libre sont proposés.
2. Choisissez l'**Adhérent** dans la seconde liste déroulante.
3. Cliquez sur **Enregistrer le prêt**.
4. L'application vérifie les règles et affiche une notification avec la date du prêt et la date de retour prévue.

**Motifs de refus possibles** (message explicite affiché) :

| Message | Cause | Solution |
|---|---|---|
| `Livre indisponible : tous les exemplaires de « … » sont déjà sortis.` | Aucun exemplaire libre (R1) | Attendre un retour ou choisir un autre livre |
| `Prêt refusé : … a un retard en cours.` | L'adhérent a un prêt en retard (R3) | Enregistrer d'abord le retour en retard (bouton *Rendre*) |
| `Prêt refusé : quota atteint (3 prêts simultanés maximum…).` | L'adhérent a déjà 3 prêts en cours (R2) | Rendre un livre ou modifier le quota (onglet Paramètres) |

---

## 7. Enregistrer un retour (onglet Prêts)

1. Dans « Prêts en cours », cliquez sur **Rendre** sur la ligne du prêt.
2. La notification indique la date de retour, le retard éventuel et **l'amende à régler** (0,50 € par jour de retard par défaut). Le livre redevient immédiatement disponible et le prêt passe dans « Prêts terminés ».

> Une amende est due pour chaque jour écoulé après la date de retour prévue. Le paiement se fait hors application ; l'application calcule et affiche le montant.

---

## 8. Prolonger un prêt (onglet Prêts)

1. Dans « Prêts en cours », cliquez sur **Prolonger** sur la ligne du prêt.
2. En cas de succès, la notification affiche la nouvelle date de retour (+7 jours par défaut).
3. Le signe `*` signale un prêt déjà prolongé.

**Refus possibles :** prêt déjà prolongé une fois (R6), prêt en retard, prêt déjà rendu.

---

## 9. Suivi : prêts en cours, retards, prêts terminés

- **Prêts en cours** : tableau de l'onglet **Prêts**, avec état en couleur (jours restants ou retard), amende calculée et boutons **Rendre** / **Prolonger**.
- **Retards et échéances** : cartes et **alertes du jour** sur l'onglet **Accueil**.
- **Prêts terminés** : tableau en bas de l'onglet **Prêts** (date de retour, retard éventuel).
- **Historique d'un adhérent** : bouton **Historique** dans l'onglet **Adhérents**.

---

## 10. Paramètres (onglet Paramètres)

- **Modifier** : durée de prêt (1–365 jours), nombre maximum de prêts par adhérent (1–50), durée de prolongation (1–365 jours) et amende par jour (0–1000 €), puis **Enregistrer**. Les nouveaux réglages s'appliquent immédiatement aux nouveaux prêts et aux calculs d'amende.
- **Réinitialiser les données d'exemple** : remplace toutes les données par le jeu de démonstration (les dates sont recalculées par rapport à aujourd'hui). Confirmation demandée.

---

## 11. Où sont enregistrées les données ?

| Fichier | Contenu |
|---|---|
| `data/livres.dat` | Catalogue des livres (binaire) |
| `data/adherents.dat` | Fiches des adhérents (binaire) |
| `data/prets.dat` | Prêts et retours (binaire) |
| `data/config.txt` | Paramètres (texte lisible) |
| `data/*.bak` | Copie de sauvegarde automatique du fichier avant chaque écriture |

**Sauvegarde manuelle :** copiez le dossier `data/` sur une clé USB ou dans un autre dossier. Pour restaurer, remplacez le fichier abîmé par son fichier `.bak` (retirez l'extension `.bak`) ou remettez le dossier copié à la place. Si un fichier `.dat` est illisible, l'application tente automatiquement de le recharger depuis son `.bak`.

---

## 12. Questions fréquentes

**Je veux repartir de zéro.**
Onglet Paramètres → bouton **Réinitialiser les données d'exemple**, ou supprimez le contenu du dossier `data/` puis relancez l'application (le jeu d'exemple sera recréé). Pour un catalogue vide, supprimez les livres et adhérents dans les onglets Livres et Adhérents.

**Ai-je perdu mes données en fermant la fenêtre ?**
Non : chaque ajout, modification, prêt, retour, prolongation ou paramètre est enregistré immédiatement sur le disque.

**Pourquoi le bouton Supprimer est-il refusé ?**
Un livre prêté ou un adhérent avec un prêt en cours ne peut pas être supprimé. Rendez d'abord le livre (onglet Prêts → **Rendre**).

# Carthage Airways · Module 2 « Gestion des vols » (Malak)

Un seul `vol.c`, un seul `vol.h`, un `main.c`. Les écrans et les noms `vol_...` viennent du projet d'origine.

## Compiler et lancer

```sh
make -f Makefile.simple          # ou : chmod +x autogen.sh && ./autogen.sh && make
./src/carthage                   # TOUJOURS depuis ce dossier (les .txt y sont)
```

| Identifiant | Mot de passe | Espace |
|---|---|---|
| `admin` | `admin123` | administrateur |
| `07418529` | `rania` | passager |

## Cahier des charges → fonctions de `vol.c`

| Demande | Fonctions |
|---|---|
| Ajouter, modifier, supprimer, unicité, contrôles | `ajouter_vol`, `modifier_vol`, `supprimer_vol`, `lire_fiche` |
| Rechercher et filtrer | `rechercher_vols` |
| Recherche du passager, détails, durée automatique | `vol_chercher`, `vol_details`, `duree_vol` |
| Affecter un avion (fonction spécifique) | `affecter_avion`, `avion_occupe` |
| Option 1 : cohérence | `ville_ouverte`, `ville_complete`, `lire_fiche` |
| Option 2 : annulation en cascade | `annuler_vol_cascade` |

Combo **statique** : `vol_combo_escales`. Combos **dynamiques** : villes (`vol_combo_depart`, `vol_combo_f_depart`...).

## Ajouté par rapport au projet d'origine

- Enregistrement dans `vols.txt` (avant : 7 vols écrits dans le code, perdus à la fermeture).
- Back et interface réunis dans `vol.c` ; le dossier `back/` et `vol_admin.c` ne servent plus.
- Champs date d'arrivée (vol de nuit), passagers prévus, prix et escales.
- Tableaux au lieu de 3 avions et 3 résultats fixes.
- Vrais nombres de réservations et de membres d'équipage dans la fenêtre d'annulation.

## Choix à valider en équipe

- Un vol annulé est retiré de `vols.txt` ; ses réservations restent, avec le statut `ANNULEE`.
- Un passager ne voit que les vols pas encore partis.
- `avions.txt` a le format du module 5 : `id immat modele constructeur capacite annee etat heures revision`.
  Un avion n'est proposé que s'il est `Operationnel` et si sa révision n'est pas dépassée.
- Si l'horaire ou le nombre de passagers change et que l'avion ne convient plus, il est retiré du vol.
- L'équipage n'est pas revérifié quand l'horaire d'un vol change.

## Format commun de vols.txt

```
id;depart;arrivee;date_dep;date_arr;prix;escales;numero;passagers;avion;iata_dep;iata_arr
2001;Tunis;Paris;2026-11-15 08:00;2026-11-15 11:00;450.00;0;TU101;90;TS-IOL;TUN;CDG
```

Les 7 premiers champs sont ceux du module 3 (Réservations). `-` veut dire « pas encore choisi ».
Les autres modules gardent l'`id` ; le numéro (TU101) est seulement affiché.

## À la fusion

| Fichier | Que faire |
|---|---|
| `src/vol.c`, `src/vol.h` | copier tels quels dans `src/` du projet commun |
| `src/callbacks.c` | copier seulement la partie « MODULE », à la fin du `callbacks.c` commun |
| `carthage.glade` | reprendre `vol_vbox_module` (page Vols de l'admin) et `vol_hbox_epage` (page Rechercher un vol du passager) |
| `main.c`, `connexion.c/.h`, `ui_*`, `support.*` | ne pas copier : déjà dans le projet commun |
| `Makefile` | ajouter `vol.o` ; si les `.txt` sont ailleurs : `-DFICHIER_VOLS='"data/vols.txt"'` |

Appels à ajouter dans le projet commun, après `ui_habiller()` et `shell_attacher()` :

```c
vol_admin_ouvrir(fenetre_admin);
vol_espace_ouvrir(fenetre_passager);
vol_brancher_reservation(ma_fonction);     /* facultatif : bouton « Réserver ce vol » */
```

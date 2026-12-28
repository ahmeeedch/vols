# Carthage Airways — Gestion des vols

Application GTK+ 2 de gestion des vols : création, modification, suppression,
recherche et affectation des avions. Les données sont enregistrées dans les
fichiers texte du projet.

## Compilation et lancement

Avec GCC, `pkg-config` et les bibliothèques de développement GTK+ 2 installés :

```sh
make -f Makefile.simple
./src/carthage
```

Lancer l'application depuis la racine du dépôt afin qu'elle trouve les fichiers
`.txt`. Pour les fonctionnalités détaillées, le format des données et la
configuration, consulter [LISEZMOI.md](LISEZMOI.md).
#ifndef CONNEXION_H
#define CONNEXION_H
#include <gtk/gtk.h>

#define FICHIER_USERS "users.txt"          /* login motdepasse ROLE */
#define ROLE_ESPACE   "PASSAGER"          /* qui ouvre l'espace de ce module, en plus de ADMIN */
#define INDICE_LOGIN  "admin ou votre CIN"

/* connexion.c */
int  verifier_compte(char *filename, char *login, char *mdp, char *role);   /* 1 trouvé, 0 incorrect, -1 fichier absent */
void connexion_ouvrir(void);
void connexion_revenir(void);
void connexion_valider(void);
void connexion_focus_mdp(void);

/* main.c : les fenêtres du module seul */
void        fenetre_admin_ouvrir(void);
void        fenetre_admin_fermer(void);
void        fenetre_espace_ouvrir(char *login);
void        fenetre_espace_fermer(void);
const char *espace_refus(char *login);                  /* NULL = accès accepté, sinon le message */
gboolean    fenetre_touche(GtkWidget *w, GdkEventKey *e);
#endif

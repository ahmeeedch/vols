/*
 * main.c - module 2 « Gestion des vols » seul : démarrage et ouverture des deux espaces.
 * À LA FUSION : ne pas le copier. Il suffit d'appeler vol_admin_ouvrir() et vol_espace_ouvrir()
 * dans la fenêtre du projet commun, comme ci-dessous.
 *
 * Lancer depuis la racine du projet (les .txt et pixmaps/ y sont) :
 *     ./src/carthage            thème Jour
 *     ./src/carthage --nuit     thème Nuit
 */
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <string.h>
#include <locale.h>
#include <gtk/gtk.h>

#include "interface.h"
#include "support.h"
#include "ui_theme.h"
#include "ui_shell.h"
#include "connexion.h"
#include "vol.h"

#define PAGE_ADMIN 1       /* place de la page du module dans le menu */
#define PAGE_ESPACE 2

static Shell *shell_admin = NULL, *shell_espace = NULL;

/* ---------- administrateur ---------- */

void fenetre_admin_ouvrir(void)
{
    static const char *codes[] = {"pa", "vo", "re", "pn", "av", "ae"};
    static const char *sous[] = {
        "Comptes, fidélité, statistiques et blocage — module 1",
        "Programmation et recherche des vols — module 2",
        "Réservations, prix et services — module 3",
        "Membres, statistiques et licences — module 4",
        "Flotte, disponibilité et maintenance — module 5",
        "Aéroports, affectation et charge du jour — module 6",
    };
    GtkWidget *fenetre = create_window_admin();
    ui_habiller(fenetre);
    shell_admin = shell_attacher(fenetre, "adm", codes, sous, 6, "admin", "AD");
    vol_admin_ouvrir(fenetre);                                /* <- la ligne à ajouter dans le projet commun */
    shell_montrer(shell_admin);
    shell_selectionner(shell_admin, PAGE_ADMIN, TRUE);
}

void fenetre_admin_fermer(void)                      /* signal destroy */
{
    if (shell_admin == NULL) return;
    shell_liberer(shell_admin);
    shell_admin = NULL;
    connexion_revenir();
}

/* ---------- passager ---------- */

const char *espace_refus(char *login) { return NULL; }     /* le module 1 vérifiera la fiche du passager */

void fenetre_espace_ouvrir(char *login)
{
    static const char *codes[] = {"fi", "pr", "vo", "re", "ae"};
    static const char *sous[] = {
        "Votre solde, votre niveau et vos avantages — module 1",
        "Identité et coordonnées — module 1",
        "Recherche par ville et par date — module 2",
        "Consulter et modifier vos réservations — module 3",
        "Recherche par ville ou par code IATA — module 6",
    };
    char initiales[4];
    GtkWidget *fenetre = create_window_passager();
    ui_habiller(fenetre);
    g_snprintf(initiales, sizeof initiales, "%.2s", login);
    shell_espace = shell_attacher(fenetre, "esp", codes, sous, 5, login, initiales);
    vol_espace_ouvrir(fenetre);                               /* <- la ligne à ajouter dans le projet commun */
    shell_montrer(shell_espace);
    shell_selectionner(shell_espace, PAGE_ESPACE, TRUE);
}

void fenetre_espace_fermer(void)
{
    if (shell_espace == NULL) return;
    shell_liberer(shell_espace);
    shell_espace = NULL;
    connexion_revenir();
}

gboolean fenetre_touche(GtkWidget *w, GdkEventKey *e)
{
    Shell *s = shell_de(w);
    return s != NULL ? shell_touche(s, e) : FALSE;
}

/* ---------- démarrage ---------- */

int
main (int argc, char *argv[])
{
  gboolean nuit = FALSE;
  int i;

#ifdef ENABLE_NLS
  bindtextdomain (GETTEXT_PACKAGE, PACKAGE_LOCALE_DIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);
#endif

  gtk_set_locale ();
  gtk_init (&argc, &argv);
  setlocale (LC_NUMERIC, "C");   /* 12.5 et non 12,5 dans les fichiers texte */

#ifdef PACKAGE_DATA_DIR
  add_pixmap_directory (PACKAGE_DATA_DIR "/" PACKAGE "/pixmaps");
#endif
  add_pixmap_directory ("pixmaps");

  for (i = 1; i < argc; i++)
    if (strcmp (argv[i], "--nuit") == 0)
      nuit = TRUE;

  theme_init (nuit);        /* palette AVANT de créer la 1re fenêtre */
  connexion_ouvrir ();

  gtk_main ();
  return 0;
}

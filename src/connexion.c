/*
 * connexion.c - écran de connexion, le même dans tous les modules.
 * Il sert à essayer le module seul. À LA FUSION : ne pas le copier, garder la connexion du projet commun.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "connexion.h"
#include "interface.h"
#include "support.h"
#include "ui_theme.h"
#include "ui_anim.h"

#define NB_AVIONS 22          /* avion_00.png = -70°, avion_21.png = +35° */

static GtkWidget *fen_cnx = NULL;
static GdkPixbuf *avions[NB_AVIONS], *fond_jour = NULL, *fond_nuit = NULL;
static double avion_t = 0;
static guint avion_id = 0;
static int avion_image = -1;
static gboolean en_cours = FALSE;

static GtkWidget *Wc(const char *nom) { return ui_w(fen_cnx, nom); }

/* ---------- lecture de users.txt : une ligne par compte, "login motdepasse ROLE" ---------- */
int verifier_compte(char *filename, char *login, char *mdp, char *role)
{
    char l[32], m[32], r[20];
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return -1;
    while (fscanf(f, "%31s %31s %19s", l, m, r) == 3)
    {
        if (strcmp(l, login) == 0 && strcmp(m, mdp) == 0)
        {
            strcpy(role, r);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

/* affiche les 3 premiers comptes de users.txt en bas de la fenetre (demonstration).
   AVANT LE RENDU FINAL : mettre l'appel en commentaire dans connexion_ouvrir() */
static void afficher_comptes(char *filename)
{
    char l[32], m[32], r[20], une[100], texte[500] = "Comptes de test :";
    int n = 0;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return;
    while (n < 3 && fscanf(f, "%31s %31s %19s", l, m, r) == 3)
    {
        sprintf(une, "\n%-9s %-9s %s", l, m, r);
        strcat(texte, une);
        n++;
    }
    fclose(f);
    gtk_label_set_text(GTK_LABEL(Wc("cnx_mono_essais")), texte);
}

/* courbe de Bézier quadratique sur le panneau de 380 x 540 */
static void point_courbe(double t, double *x, double *y, double *angle)
{
    const double Wp = 380, Hp = 540;
    double x0 = 34, y0 = Hp - 150, x1 = Wp * 0.50, y1 = Hp * 0.12, x2 = Wp - 44, y2 = 150, u = 1 - t;
    *x = u * u * x0 + 2 * u * t * x1 + t * t * x2;
    *y = u * u * y0 + 2 * u * t * y1 + t * t * y2;
    *angle = atan2(2 * u * (y1 - y0) + 2 * t * (y2 - y1), 2 * u * (x1 - x0) + 2 * t * (x2 - x1));
}

static double avion_progression(void)    /* accélère puis ralentit (ease-in-out) */
{
    return avion_t < 0.5 ? 4 * avion_t * avion_t * avion_t : 1 - pow(-2 * avion_t + 2, 3) / 2;
}

/* trajectoire déjà parcourue, dessinée APRÈS le PNG de fond (connect_after) */
static gboolean trace_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    static const double tirets[] = {2.0, 7.0};
    GtkAllocation a;
    cairo_t *cr = gdk_cairo_create(e->window);
    double x, y, ang, t, fin = avion_progression();
    gtk_widget_get_allocation(w, &a);
    gdk_cairo_region(cr, e->region);
    cairo_clip(cr);
    cairo_translate(cr, a.x, a.y);
    cairo_set_line_width(cr, 1.6);
    cairo_set_dash(cr, tirets, 2, 0);
    for (t = 0; t <= fin + 0.0001; t += 0.02) {
        point_courbe(t, &x, &y, &ang);
        if (t == 0) cairo_move_to(cr, x, y); else cairo_line_to(cr, x, y);
    }
    cairo_set_source_rgba(cr, 0.92, 0.80, 0.55, 0.85);
    cairo_stroke(cr);
    cairo_destroy(cr);
    return FALSE;
}

static void avion_placer(void)
{
    double x, y, ang;
    int k;
    point_courbe(avion_progression(), &x, &y, &ang);
    k = (int) lround((ang * 180.0 / M_PI + 70.0) / 5.0);
    k = CLAMP(k, 0, NB_AVIONS - 1);
    if (k != avion_image && avions[k] != NULL) {
        gtk_image_set_from_pixbuf(GTK_IMAGE(Wc("cnx_img_avion")), avions[k]);
        avion_image = k;
    }
    gtk_fixed_move(GTK_FIXED(Wc("cnx_fixed_panneau")), Wc("cnx_img_avion"), (int) x - 22, (int) y - 22);
    gtk_widget_queue_draw(Wc("cnx_img_fond"));
}

static gboolean avion_tick(gpointer d)
{
    avion_t += 1.0 / 130;                       /* ≈ 2 secondes de vol */
    if (avion_t >= 1) { avion_t = 1; avion_id = 0; avion_placer(); return FALSE; }
    avion_placer();
    return TRUE;
}

static void avion_decoller(void)
{
    avion_t = 0;
    avion_placer();
    if (avion_id == 0) avion_id = g_timeout_add(16, avion_tick, NULL);
}

static void theme_change_cnx(void)                  /* le panneau a sa version Nuit */
{
    GdkPixbuf *p = theme_est_nuit() ? fond_nuit : fond_jour;
    if (fen_cnx != NULL && p != NULL) gtk_image_set_from_pixbuf(GTK_IMAGE(Wc("cnx_img_fond")), p);
}

void connexion_ouvrir(void)
{
    int i;
    char nom[32];

    fen_cnx = create_window_connexion();
    ui_habiller(fen_cnx);

    for (i = 0; i < NB_AVIONS; i++) {
        g_snprintf(nom, sizeof nom, "avion_%02d.png", i);
        avions[i] = create_pixbuf(nom);
    }
    fond_jour = create_pixbuf("fond_connexion_jour.png");
    fond_nuit = create_pixbuf("fond_connexion_nuit.png");
    theme_change_cnx();
    theme_ecouter(theme_change_cnx);
    g_signal_connect_after(Wc("cnx_img_fond"), "expose-event", G_CALLBACK(trace_expose), NULL);

    ui_indice(Wc("cnx_entry_login"), INDICE_LOGIN);
    afficher_comptes(FICHIER_USERS);
    gtk_widget_show(fen_cnx);
    gtk_widget_grab_focus(Wc("cnx_entry_login"));
    anim_titre(Wc("cnx_titre_connexion"), "Connexion");
    avion_decoller();
}

void connexion_revenir(void)
{
    if (fen_cnx == NULL) return;
    gtk_entry_set_text(GTK_ENTRY(Wc("cnx_entry_mdp")), "");
    gtk_label_set_text(GTK_LABEL(Wc("cnx_err_message")), "");
    gtk_widget_show(fen_cnx);
    gtk_window_present(GTK_WINDOW(fen_cnx));
    gtk_widget_grab_focus(Wc("cnx_entry_login"));
    anim_titre(Wc("cnx_titre_connexion"), "Connexion");
    avion_decoller();
}

void connexion_focus_mdp(void) { gtk_widget_grab_focus(Wc("cnx_entry_mdp")); }

static void erreur(const char *message, const char *champ)
{
    gtk_label_set_text(GTK_LABEL(Wc("cnx_err_message")), message);
    ui_marquer_erreur(Wc(champ));
    anim_secouer(fen_cnx);
}

/* ouverture différée de 350 ms : on voit le bouton s'enfoncer avant le changement de fenêtre */
static gboolean ouvrir_espace(gpointer data)
{
    char *identifiant = data;              /* NULL = administrateur */
    if (identifiant == NULL) fenetre_admin_ouvrir();
    else { fenetre_espace_ouvrir(identifiant); g_free(identifiant); }
    gtk_widget_hide(fen_cnx);
    en_cours = FALSE;
    return FALSE;
}

/* ---------- validation ---------- */

void connexion_valider(void)
{
    char login[32], mdp[32], role[20];
    const char *refus;
    int r;

    if (en_cours) return;
    g_strlcpy(login, gtk_entry_get_text(GTK_ENTRY(Wc("cnx_entry_login"))), sizeof login);
    g_strlcpy(mdp, gtk_entry_get_text(GTK_ENTRY(Wc("cnx_entry_mdp"))), sizeof mdp);
    g_strstrip(login);
    gtk_entry_set_text(GTK_ENTRY(Wc("cnx_entry_mdp")), "");

    if (login[0] == '\0' || mdp[0] == '\0') {
        erreur("Saisissez votre identifiant et votre mot de passe.", login[0] ? "cnx_entry_mdp" : "cnx_entry_login");
        return;
    }
    r = verifier_compte(FICHIER_USERS, login, mdp, role);              /* 1. le compte existe-t-il ? */
    if (r == -1) { erreur("Fichier users.txt introuvable (lancer depuis la racine du projet).", "cnx_entry_login"); return; }
    if (r == 0)  { erreur("Identifiant ou mot de passe incorrect.", "cnx_entry_mdp"); return; }
    gtk_label_set_text(GTK_LABEL(Wc("cnx_err_message")), "");

    if (strcmp(role, "ADMIN") == 0) {                                  /* 2. administrateur */
        en_cours = TRUE;
        g_timeout_add(350, ouvrir_espace, NULL);
    }
    else if (strcmp(role, ROLE_ESPACE) == 0) {                         /* 3. passager ou personnel, selon le module */
        refus = espace_refus(login);
        if (refus != NULL) { erreur(refus, "cnx_entry_login"); return; }
        en_cours = TRUE;
        g_timeout_add(350, ouvrir_espace, g_strdup(login));
    }
    else erreur("Ce rôle n'a pas d'espace dans ce module.", "cnx_entry_login");
}

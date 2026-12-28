#include <gtk/gtk.h>


gboolean
on_window_connexion_delete_event       (GtkWidget *widget,
                                        GdkEvent *event,
                                        gpointer user_data);

gboolean
on_bascule_theme_button_press_event    (GtkWidget *widget,
                                        GdkEventButton *event,
                                        gpointer user_data);

void
on_cnx_entry_login_activate            (GtkEntry *entry,
                                        gpointer user_data);

void
on_cnx_entry_mdp_activate              (GtkEntry *entry,
                                        gpointer user_data);

void
on_cnx_btnp_connecter_clicked          (GtkButton *button,
                                        gpointer user_data);

void
on_cnx_btnf_quitter_clicked            (GtkButton *button,
                                        gpointer user_data);

void
on_window_admin_destroy                (GtkObject *object,
                                        gpointer user_data);

gboolean
on_window_admin_key_press_event        (GtkWidget *widget,
                                        GdkEventKey *event,
                                        gpointer user_data);

gboolean
on_icone_burger_button_press_event     (GtkWidget *widget,
                                        GdkEventButton *event,
                                        gpointer user_data);

void
on_btnf_deconnexion_clicked            (GtkButton *button,
                                        gpointer user_data);

gboolean
on_nav_button_press_event              (GtkWidget *widget,
                                        GdkEventButton *event,
                                        gpointer user_data);

void
on_vol_entry_filtre_activate           (GtkEntry *entry,
                                        gpointer user_data);

void
on_vol_btn_filtrer_clicked             (GtkButton *button,
                                        gpointer user_data);

void
on_vol_btnp_nouveau_clicked            (GtkButton *button,
                                        gpointer user_data);

void
on_vol_btn_modifier_clicked            (GtkButton *button,
                                        gpointer user_data);

void
on_vol_btnd_supprimer_clicked          (GtkButton *button,
                                        gpointer user_data);

void
on_vol_btn_affecter_clicked            (GtkButton *button,
                                        gpointer user_data);

void
on_vol_entry_heure_changed             (GtkEditable *editable,
                                        gpointer user_data);

void
on_vol_combo_ville_changed             (GtkComboBox *combobox,
                                        gpointer user_data);

void
on_vol_btnp_enregistrer_clicked        (GtkButton *button,
                                        gpointer user_data);

void
on_vol_btnf_retour_clicked             (GtkButton *button,
                                        gpointer user_data);

void
on_vol_entry_passagers_changed         (GtkEditable *editable,
                                        gpointer user_data);

void
on_vol_table_avions_cursor_changed     (GtkTreeView *treeview,
                                        gpointer user_data);

void
on_vol_btnp_affecter_clicked           (GtkButton *button,
                                        gpointer user_data);

void
on_vol_btnp_confirmer_clicked          (GtkButton *button,
                                        gpointer user_data);

void
on_window_passager_destroy             (GtkObject *object,
                                        gpointer user_data);

gboolean
on_window_passager_key_press_event     (GtkWidget *widget,
                                        GdkEventKey *event,
                                        gpointer user_data);

void
on_vol_btnp_chercher_clicked           (GtkButton *button,
                                        gpointer user_data);

void
on_vol_table_res_cursor_changed        (GtkTreeView *treeview,
                                        gpointer user_data);

void
on_vol_btnp_reserver_clicked           (GtkButton *button,
                                        gpointer user_data);

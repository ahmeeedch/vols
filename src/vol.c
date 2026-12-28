/*
 * vol.c - module 2 « Gestion des vols » (un seul .c, un seul .h)
 *
 *   1. back                    vols.txt, avions.txt, aeroports.txt, reservations.txt, affectations.txt
 *   2. espace administrateur   liste, fiche, affectation d'un avion, annulation en cascade
 *   3. espace passager         recherche et détails d'un vol
 *
 * vols.txt : id;depart;arrivee;date_dep;date_arr;prix;escales;numero;passagers;avion;iata_dep;iata_arr
 * Les 7 premiers champs sont ceux du module 3 (réservations). Une ligne de 7 champs est acceptée.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "vol.h"
#include "ui_theme.h"
#include "ui_anim.h"
#include "ui_shell.h"

#define LIGNE_VOL 512

/* #####################################################################
 * 1. BACK : fonctions sur les fichiers .txt
 * ##################################################################### */

/* ---------- lire et écrire une ligne ---------- */

/* coupe "a;b;c" en 3 champs ; retourne leur nombre */
static int decouper(char *ligne, char *champs[], int max)
{
    int n = 0;
    char *p = ligne;
    ligne[strcspn(ligne, "\r\n")] = '\0';
    while (n < max)
    {
        champs[n] = p;
        n++;
        p = strchr(p, ';');
        if (p == NULL)
            break;
        *p = '\0';
        p++;
    }
    return n;
}

static void copier(char *dest, char *src, int taille)
{
    strncpy(dest, src, taille - 1);
    dest[taille - 1] = '\0';
}

/* une ligne de vols.txt -> un Vol ; 0 si la ligne n'est pas un vol */
static int lire_ligne_vol(char *ligne, Vol *v)
{
    char *c[12];
    int n = decouper(ligne, c, 12);
    if (n < 5 || atoi(c[0]) <= 0)
        return 0;
    memset(v, 0, sizeof *v);
    v->id = atoi(c[0]);
    copier(v->depart, c[1], sizeof v->depart);
    copier(v->arrivee, c[2], sizeof v->arrivee);
    copier(v->date_dep, c[3], sizeof v->date_dep);
    copier(v->date_arr, c[4], sizeof v->date_arr);
    v->prix = n > 5 ? atof(c[5]) : 0;
    v->escales = n > 6 ? atoi(c[6]) : 0;
    if (n > 7 && c[7][0] != '\0')
        copier(v->numero, c[7], sizeof v->numero);
    else
        snprintf(v->numero, sizeof v->numero, "TU%d", v->id);      /* vol écrit par un autre module */
    v->passagers = n > 8 ? atoi(c[8]) : 0;
    copier(v->avion, n > 9 && c[9][0] != '\0' ? c[9] : "-", sizeof v->avion);
    copier(v->iata_dep, n > 10 && c[10][0] != '\0' ? c[10] : "-", sizeof v->iata_dep);
    copier(v->iata_arr, n > 11 && c[11][0] != '\0' ? c[11] : "-", sizeof v->iata_arr);
    return 1;
}

static void ecrire_ligne_vol(FILE *f, Vol v)
{
    fprintf(f, "%d;%s;%s;%s;%s;%.2f;%d;%s;%d;%s;%s;%s\n", v.id, v.depart, v.arrivee, v.date_dep, v.date_arr,
            v.prix, v.escales, v.numero, v.passagers, v.avion, v.iata_dep, v.iata_arr);
}

/* ---------- vols ---------- */

int charger_vols(char *filename, Vol t[], int max)
{
    char ligne[LIGNE_VOL];
    int n = 0;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    while (n < max && fgets(ligne, LIGNE_VOL, f) != NULL)
    {
        if (lire_ligne_vol(ligne, &t[n]) == 1)
            n++;
    }
    fclose(f);
    return n;
}

Vol chercher_vol(char *filename, int id)
{
    char ligne[LIGNE_VOL];
    Vol v, absent;
    FILE *f = fopen(filename, "r");
    memset(&absent, 0, sizeof absent);
    absent.id = -1;
    if (f == NULL)
        return absent;
    while (fgets(ligne, LIGNE_VOL, f) != NULL)
    {
        if (lire_ligne_vol(ligne, &v) == 1 && v.id == id)
        {
            fclose(f);
            return v;
        }
    }
    fclose(f);
    return absent;
}

Vol chercher_numero_vol(char *filename, char *numero)
{
    char ligne[LIGNE_VOL];
    Vol v, absent;
    FILE *f = fopen(filename, "r");
    memset(&absent, 0, sizeof absent);
    absent.id = -1;
    if (f == NULL)
        return absent;
    while (fgets(ligne, LIGNE_VOL, f) != NULL)
    {
        if (lire_ligne_vol(ligne, &v) == 1 && g_ascii_strcasecmp(v.numero, numero) == 0)
        {
            fclose(f);
            return v;
        }
    }
    fclose(f);
    return absent;
}

int nouvel_id_vol(char *filename)       /* le plus grand id + 1 */
{
    static Vol t[MAX_VOLS];
    int i, max = 2000, n = charger_vols(filename, t, MAX_VOLS);
    for (i = 0; i < n; i++)
    {
        if (t[i].id > max)
            max = t[i].id;
    }
    return max + 1;
}

/* Recopie vols.txt dans un fichier temporaire en remplaçant (ou en sautant, si nouv vaut NULL)
   le vol demandé, puis le fichier temporaire prend la place de l'ancien. */
static int reecrire_vol(char *filename, int id, Vol *nouv)
{
    char ligne[LIGNE_VOL], copie[LIGNE_VOL], temp[1024];
    int trouve = 0;
    Vol v;
    FILE *f, *g;
    snprintf(temp, sizeof temp, "%s.tmp", filename);
    f = fopen(filename, "r");
    if (f == NULL)
        return -1;
    g = fopen(temp, "w");
    if (g == NULL)
    {
        fclose(f);
        return -1;
    }
    while (fgets(ligne, LIGNE_VOL, f) != NULL)
    {
        strcpy(copie, ligne);                        /* lire_ligne_vol() coupe la ligne */
        if (lire_ligne_vol(copie, &v) == 1 && v.id == id)
        {
            trouve = 1;
            if (nouv != NULL)
                ecrire_ligne_vol(g, *nouv);
        }
        else
        {
            fputs(ligne, g);
            if (strchr(ligne, '\n') == NULL)
                fputc('\n', g);
        }
    }
    fclose(f);
    if (fclose(g) != 0)
        return -1;
    if (rename(temp, filename) != 0)
        return -1;
    return trouve;
}

int ajouter_vol(char *filename, Vol v)
{
    int c = '\n';
    FILE *f;
    if (chercher_numero_vol(filename, v.numero).id != -1 || chercher_vol(filename, v.id).id != -1)
        return 0;
    f = fopen(filename, "r");
    if (f != NULL)                                   /* la dernière ligne finit-elle par un retour ? */
    {
        if (fseek(f, -1, SEEK_END) == 0)
            c = fgetc(f);
        fclose(f);
    }
    f = fopen(filename, "a");
    if (f == NULL)
        return -1;
    if (c != '\n')
        fputc('\n', f);
    ecrire_ligne_vol(f, v);
    if (fclose(f) != 0)
        return -1;
    return 1;
}

int modifier_vol(char *filename, int id, Vol nouv)
{
    Vol autre = chercher_numero_vol(filename, nouv.numero);
    if (autre.id != -1 && autre.id != id)
        return 0;
    nouv.id = id;                                    /* l'id ne change jamais */
    return reecrire_vol(filename, id, &nouv);
}

int supprimer_vol(char *filename, int id)
{
    return reecrire_vol(filename, id, NULL);
}

/* 1 si "texte" contient "mot", sans tenir compte des majuscules */
static int contient(char *texte, char *mot)
{
    char *a = g_utf8_strdown(texte, -1), *b = g_utf8_strdown(mot, -1);
    int oui = strstr(a, b) != NULL;
    g_free(a);
    g_free(b);
    return oui;
}

/* un critère vide ("") n'est pas pris en compte ; jour au format "AAAA-MM-JJ" ; tri par date de départ */
int rechercher_vols(char *filename, char *mot, char *depart, char *arrivee, char *jour, Vol r[])
{
    static Vol t[MAX_VOLS];
    int i, j, k = 0, n = charger_vols(filename, t, MAX_VOLS);
    Vol x;
    for (i = 0; i < n; i++)
    {
        if (mot[0] != '\0' && !contient(t[i].numero, mot) && !contient(t[i].depart, mot) && !contient(t[i].arrivee, mot))
            continue;
        if (depart[0] != '\0' && strcmp(depart, t[i].depart) != 0)
            continue;
        if (arrivee[0] != '\0' && strcmp(arrivee, t[i].arrivee) != 0)
            continue;
        if (jour[0] != '\0' && strncmp(jour, t[i].date_dep, 10) != 0)
            continue;
        r[k] = t[i];
        k++;
    }
    for (i = 0; i < k - 1; i++)                      /* tri à bulles */
    {
        for (j = 0; j < k - 1 - i; j++)
        {
            if (strcmp(r[j].date_dep, r[j + 1].date_dep) > 0)
            {
                x = r[j];
                r[j] = r[j + 1];
                r[j + 1] = x;
            }
        }
    }
    return k;
}

/* ---------- dates et heures ---------- */

int jour_vers_iso(char *jour, char *iso)
{
    int j, m, a;
    char reste;
    if (strlen(jour) != 10 || sscanf(jour, "%2d/%2d/%4d%c", &j, &m, &a, &reste) != 3)
        return 0;
    if (a < 2000 || a > 2100 || m < 1 || m > 12 || j < 1 || !g_date_valid_dmy(j, m, a))
        return 0;
    sprintf(iso, "%04d-%02d-%02d", a, m, j);
    return 1;
}

void iso_vers_jour(char *iso, char *jour)
{
    sprintf(jour, "%.2s/%.2s/%.4s", iso + 8, iso + 5, iso);
}

int heure_vol_valide(char *heure)
{
    int h, m;
    char reste;
    if (strlen(heure) != 5 || sscanf(heure, "%2d:%2d%c", &h, &m, &reste) != 2)
        return 0;
    return h >= 0 && h <= 23 && m >= 0 && m <= 59;
}

static time_t secondes(char *texte)                  /* "2026-11-03 08:15" -> secondes */
{
    struct tm d;
    memset(&d, 0, sizeof d);
    sscanf(texte, "%d-%d-%d %d:%d", &d.tm_year, &d.tm_mon, &d.tm_mday, &d.tm_hour, &d.tm_min);
    d.tm_year -= 1900;
    d.tm_mon -= 1;
    return mktime(&d);
}

int duree_vol(Vol v)
{
    return (int) (difftime(secondes(v.date_arr), secondes(v.date_dep)) / 60);
}

/* deux vols se chevauchent si chacun part avant l'arrivée de l'autre */
static int chevauche(Vol a, Vol b)
{
    return strcmp(a.date_dep, b.date_arr) < 0 && strcmp(b.date_dep, a.date_arr) < 0;
}

/* ---------- aéroports (fichier du module 6) ---------- */

/* aeroports.txt : id code nom ville pays capacite type statut
   Champs séparés par des tabulations, ou par des espaces si aucun nom n'en contient. */
int charger_aeroports_vol(char *filename, AeroportVol t[], int max)
{
    char ligne[LIGNE_VOL], code[8], ville[64];
    int n = 0, cap, lu;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    while (n < max && fgets(ligne, LIGNE_VOL, f) != NULL)
    {
        if (strchr(ligne, '\t') != NULL)
            lu = sscanf(ligne, "%*d\t%7[^\t]\t%*[^\t]\t%63[^\t]\t%*[^\t]\t%d", code, ville, &cap);
        else
            lu = sscanf(ligne, "%*d %7s %*s %63s %*s %d", code, ville, &cap);
        if (lu != 3)
            continue;
        copier(t[n].code, code, sizeof t[n].code);
        copier(t[n].ville, ville, sizeof t[n].ville);
        t[n].capacite = cap;
        t[n].ouvert = strstr(ligne, "Fermé") == NULL && strstr(ligne, "En travaux") == NULL;
        n++;
    }
    fclose(f);
    return n;
}

int ville_ouverte(char *fic_aeroports, char *ville)
{
    AeroportVol t[MAX_AEROPORTS_VOL];
    int i, etat = -1, n = charger_aeroports_vol(fic_aeroports, t, MAX_AEROPORTS_VOL);
    for (i = 0; i < n; i++)
    {
        if (strcmp(t[i].ville, ville) == 0)
        {
            if (t[i].ouvert)
                return 1;                            /* un aéroport ouvert suffit */
            etat = 0;
        }
    }
    return etat;
}

/* 1 si les aéroports ouverts de la ville ont déjà leur nombre maximum de vols ce jour-là */
int ville_complete(char *fic_vols, char *fic_aeroports, char *ville, char *jour, int id_ignore)
{
    static Vol t[MAX_VOLS];
    AeroportVol a[MAX_AEROPORTS_VOL];
    int i, n, total = 0, places = 0;
    n = charger_aeroports_vol(fic_aeroports, a, MAX_AEROPORTS_VOL);
    for (i = 0; i < n; i++)
    {
        if (a[i].ouvert && strcmp(a[i].ville, ville) == 0)
            places = places + a[i].capacite;
    }
    n = charger_vols(fic_vols, t, MAX_VOLS);
    for (i = 0; i < n; i++)
    {
        if (t[i].id == id_ignore)
            continue;
        if (strcmp(t[i].depart, ville) == 0 && strncmp(t[i].date_dep, jour, 10) == 0)
            total++;
        if (strcmp(t[i].arrivee, ville) == 0 && strncmp(t[i].date_arr, jour, 10) == 0)
            total++;
    }
    return total >= places;
}

/* ---------- avions (fichier du module 5) ---------- */

/* avions.txt, format du module 5, champs séparés par des espaces :
   id immatriculation modele constructeur capacite annee etat heures_vol prochaine_revision
   AV001 TS-IMA A320-neo Airbus 180 2018 Operationnel 12450 2027-03-15 */
int charger_avions_vol(char *filename, AvionVol t[], int max)
{
    char ligne[LIGNE_VOL], immat[30], modele[50], constructeur[50], etat[30], revision[20], jour[11];
    int n = 0, capacite;
    time_t maintenant = time(NULL);
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    strftime(jour, sizeof jour, "%Y-%m-%d", localtime(&maintenant));
    while (n < max && fgets(ligne, LIGNE_VOL, f) != NULL)
    {
        if (sscanf(ligne, "%*s %29s %49s %49s %d %*d %29s %*d %19s", immat, modele, constructeur, &capacite, etat, revision) != 6)
            continue;
        copier(t[n].immat, immat, sizeof t[n].immat);
        snprintf(t[n].modele, sizeof t[n].modele, "%.14s %.15s", constructeur, modele);
        t[n].capacite = capacite;
        /* une révision déjà passée met aussi l'avion en maintenance (module 5, option 1) */
        t[n].operationnel = strcmp(etat, "Operationnel") == 0 && strcmp(revision, jour) > 0;
        n++;
    }
    fclose(f);
    return n;
}

AvionVol chercher_avion_vol(char *filename, char *immat)
{
    AvionVol t[MAX_AVIONS_VOL], absent;
    int i, n = charger_avions_vol(filename, t, MAX_AVIONS_VOL);
    for (i = 0; i < n; i++)
    {
        if (strcmp(t[i].immat, immat) == 0)
            return t[i];
    }
    memset(&absent, 0, sizeof absent);
    strcpy(absent.immat, "-1");
    return absent;
}

/* numero (peut être NULL) reçoit le vol qui occupe déjà l'avion */
int avion_occupe(char *fic_vols, char *immat, Vol v, char *numero)
{
    static Vol t[MAX_VOLS];
    int i, n = charger_vols(fic_vols, t, MAX_VOLS);
    for (i = 0; i < n; i++)
    {
        if (t[i].id != v.id && strcmp(t[i].avion, immat) == 0 && chevauche(t[i], v))
        {
            if (numero != NULL)
                strcpy(numero, t[i].numero);
            return 1;
        }
    }
    return 0;
}

/* 1 = affecté, -1 = fichier, -2 = vol absent, -3 = avion absent, -4 = maintenance,
   -5 = capacité, -6 = déjà pris à ce moment, -7 = nombre de passagers faux, -8 = plus de réservations que prévu */
int affecter_avion(char *fic_vols, char *fic_avions, char *fic_resa, int id, char *immat, int passagers)
{
    Vol v = chercher_vol(fic_vols, id);
    AvionVol a = chercher_avion_vol(fic_avions, immat);
    if (v.id == -1)
        return -2;
    if (strcmp(a.immat, "-1") == 0)
        return -3;
    if (passagers <= 0)
        return -7;
    if (a.operationnel == 0)
        return -4;
    if (a.capacite < passagers)
        return -5;
    if (compter_reservations_vol(fic_resa, id) > a.capacite)
        return -8;
    if (avion_occupe(fic_vols, immat, v, NULL) == 1)
        return -6;
    strcpy(v.avion, immat);
    v.passagers = passagers;
    return modifier_vol(fic_vols, id, v) == 1 ? 1 : -1;
}

char *message_avion(int code)
{
    if (code == 1)  return "Avion affecté et enregistré";
    if (code == -2) return "Ce vol n'existe plus";
    if (code == -3) return "Choisissez un avion dans la liste";
    if (code == -4) return "Cet avion est en maintenance ou hors service";
    if (code == -5) return "Capacité insuffisante pour les passagers prévus";
    if (code == -6) return "Cet avion est déjà pris à ce moment";
    if (code == -7) return "Indiquez le nombre de passagers prévus";
    if (code == -8) return "Le vol a déjà plus de réservations que de places";
    return "Erreur d'accès à vols.txt";
}

/* ---------- option 2 : annulation en cascade ---------- */

/* reservations.txt (module 3) : id;id_passager;id_vol;classe;siege;repas;pmr;bagage;prix;statut;date
   Compte les réservations actives du vol. Si annuler vaut 1, leur statut devient ANNULEE. */
static int parcourir_reservations(char *filename, int id, int annuler)
{
    char ligne[LIGNE_VOL], copie[LIGNE_VOL], temp[1024], *c[16];
    int i, nc, nb = 0;
    FILE *f, *g = NULL;
    f = fopen(filename, "r");
    if (f == NULL)
        return 0;                                    /* pas de fichier : aucune réservation */
    if (annuler)
    {
        snprintf(temp, sizeof temp, "%s.tmp", filename);
        g = fopen(temp, "w");
        if (g == NULL)
        {
            fclose(f);
            return -1;
        }
    }
    while (fgets(ligne, LIGNE_VOL, f) != NULL)
    {
        strcpy(copie, ligne);
        nc = decouper(copie, c, 16);
        if (nc >= 10 && atoi(c[2]) == id && strcmp(c[9], "ANNULEE") != 0)
        {
            nb++;
            if (g != NULL)
            {
                c[9] = "ANNULEE";
                for (i = 0; i < nc; i++)
                    fprintf(g, "%s%c", c[i], i < nc - 1 ? ';' : '\n');
            }
        }
        else if (g != NULL)
            fputs(ligne, g);
    }
    fclose(f);
    if (g != NULL && (fclose(g) != 0 || rename(temp, filename) != 0))
        return -1;
    return nb;
}

int compter_reservations_vol(char *fic_resa, int id)  { return parcourir_reservations(fic_resa, id, 0); }
int annuler_reservations_vol(char *fic_resa, int id)  { return parcourir_reservations(fic_resa, id, 1); }

/* affectations.txt (module 4) : matricule;id_vol */
static int parcourir_equipage(char *filename, int id, int liberer)
{
    char ligne[LIGNE_VOL], temp[1024], *p;
    int nb = 0;
    FILE *f, *g = NULL;
    f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    if (liberer)
    {
        snprintf(temp, sizeof temp, "%s.tmp", filename);
        g = fopen(temp, "w");
        if (g == NULL)
        {
            fclose(f);
            return -1;
        }
    }
    while (fgets(ligne, LIGNE_VOL, f) != NULL)
    {
        p = strchr(ligne, ';');
        if (p != NULL && atoi(p + 1) == id)
            nb++;
        else if (g != NULL)
            fputs(ligne, g);
    }
    fclose(f);
    if (g != NULL && (fclose(g) != 0 || rename(temp, filename) != 0))
        return -1;
    return nb;
}

int compter_equipage_vol(char *fic_affect, int id) { return parcourir_equipage(fic_affect, id, 0); }
int liberer_equipage_vol(char *fic_affect, int id) { return parcourir_equipage(fic_affect, id, 1); }

/* 1. les réservations deviennent ANNULEE   2. l'équipage est libéré
   3. la ligne du vol est retirée : l'avion n'est donc plus occupé */
int annuler_vol_cascade(char *fic_vols, char *fic_resa, char *fic_affect, int id)
{
    if (chercher_vol(fic_vols, id).id == -1)
        return 0;
    if (annuler_reservations_vol(fic_resa, id) == -1)
        return -1;
    if (liberer_equipage_vol(fic_affect, id) == -1)
        return -1;
    return supprimer_vol(fic_vols, id);
}

/* #####################################################################
 * 2. ESPACE ADMINISTRATEUR
 * ##################################################################### */

enum { P_LISTE, P_FICHE, P_AVION, P_ANNUL };         /* pages de vol_notebook_onglets */

static GtkWidget *fa = NULL, *fe = NULL;             /* fenêtres administrateur et passager */
static int courant = -1;                             /* id du vol ouvert (-1 : ajout) */
static Vol tab_vols[MAX_VOLS];
static gboolean remplissage = FALSE;                 /* vrai pendant qu'on remplit les champs */
static void (*suite_admin)(Shell *s, int index) = NULL;

static GtkWidget *Wa(const char *nom) { return ui_w(fa, nom); }
static GtkWidget *We(const char *nom) { return ui_w(fe, nom); }

/* ---------- petits outils communs aux deux espaces ---------- */

static void texte_de(GtkWidget *entry, char *dest, size_t taille)     /* sans espaces au début ni à la fin */
{
    g_strlcpy(dest, gtk_entry_get_text(GTK_ENTRY(entry)), taille);
    g_strstrip(dest);
}

static void ecrire(const char *nom, const char *texte) { gtk_entry_set_text(GTK_ENTRY(Wa(nom)), texte); }
static void label(GtkWidget *f, const char *nom, const char *texte) { gtk_label_set_text(GTK_LABEL(ui_w(f, nom)), texte); }

static void toast(GtkWidget *f, gboolean ok, const char *texte)
{
    Shell *s = shell_de(f);
    if (s != NULL) anim_toast(&s->toast, ok, texte);
}

/* texte choisi dans une combo ; "" si rien ou si la 1re ligne est « Toutes » */
static void combo_texte(GtkWidget *combo, char *dest, size_t taille)
{
    gchar *t = gtk_combo_box_get_active_text(GTK_COMBO_BOX(combo));
    g_strlcpy(dest, t != NULL && strcmp(t, "Toutes") != 0 ? t : "", taille);
    g_free(t);
}

static void combo_choisir(GtkWidget *combo, const char *texte)
{
    GtkTreeModel *m = gtk_combo_box_get_model(GTK_COMBO_BOX(combo));
    GtkTreeIter it;
    gchar *t;
    int i = 0, trouve = -1;
    gboolean ok = gtk_tree_model_get_iter_first(m, &it);
    while (ok) {
        gtk_tree_model_get(m, &it, 0, &t, -1);
        if (t != NULL && strcmp(t, texte) == 0) trouve = i;
        g_free(t);
        i++;
        ok = gtk_tree_model_iter_next(m, &it);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), trouve);
}

static int ville_deja(char villes[][41], int n, char *ville)
{
    int i;
    for (i = 0; i < n; i++)
        if (strcmp(villes[i], ville) == 0) return 1;
    return 0;
}

static int comparer_villes(const void *a, const void *b) { return g_utf8_collate(a, b); }

/* combo box DYNAMIQUE : vide dans Glade, remplie avec les villes des fichiers.
   source 0 = villes de départ des vols, 1 = villes d'arrivée, 2 = villes de aeroports.txt */
static void combo_villes(GtkWidget *combo, int source, gboolean toutes)
{
    char villes[MAX_VOLS][41], avant[41];
    AeroportVol a[MAX_AEROPORTS_VOL];
    int i, n, k = 0;
    combo_texte(combo, avant, sizeof avant);                             /* choix actuel, gardé si possible */
    if (source == 2) {
        n = charger_aeroports_vol(FICHIER_AEROPORTS, a, MAX_AEROPORTS_VOL);
        for (i = 0; i < n; i++)
            if (!ville_deja(villes, k, a[i].ville)) strcpy(villes[k++], a[i].ville);
    } else {
        n = charger_vols(FICHIER_VOLS, tab_vols, MAX_VOLS);
        for (i = 0; i < n; i++) {
            char *v = source == 0 ? tab_vols[i].depart : tab_vols[i].arrivee;
            if (!ville_deja(villes, k, v)) strcpy(villes[k++], v);
        }
    }
    qsort(villes, k, sizeof villes[0], comparer_villes);
    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(GTK_COMBO_BOX(combo))));
    if (toutes) gtk_combo_box_append_text(GTK_COMBO_BOX(combo), "Toutes");
    for (i = 0; i < k; i++) gtk_combo_box_append_text(GTK_COMBO_BOX(combo), villes[i]);
    combo_choisir(combo, avant);
    if (toutes && gtk_combo_box_get_active(GTK_COMBO_BOX(combo)) < 0) gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
}

static void duree_texte(Vol v, char *out, size_t taille)
{
    int d = duree_vol(v);
    g_snprintf(out, taille, "%d h %02d", d / 60, d % 60);
}

/* "11:00", ou "01:15 +1" quand le vol arrive le lendemain */
static void arrivee_texte(Vol v, char *out, size_t taille)
{
    g_snprintf(out, taille, "%.5s%s", v.date_arr + 11, strncmp(v.date_dep, v.date_arr, 10) == 0 ? "" : " +1");
}

static const char *escales_texte(int n)
{
    static char t[24];
    if (n == 0) return "direct";
    g_snprintf(t, sizeof t, "%d escale%s", n, n > 1 ? "s" : "");
    return t;
}

/* "Vol TU101 · Tunis → Paris · 03/11/2026 · 08:15 – 11:00" */
static void resume_vol(Vol v, char *out, size_t taille)
{
    char jour[11], arr[16];
    iso_vers_jour(v.date_dep, jour);
    arrivee_texte(v, arr, sizeof arr);
    g_snprintf(out, taille, "Vol %s · %s → %s · %s · %.5s – %s", v.numero, v.depart, v.arrivee, jour, v.date_dep + 11, arr);
}

/* date d'un champ : 1 = correcte (iso rempli), 0 = fausse ; un champ vide donne iso = "" et 1 */
static int lire_jour(GtkWidget *entry, char *iso)
{
    char t[24];
    texte_de(entry, t, sizeof t);
    iso[0] = '\0';
    if (t[0] == '\0') return 1;
    return jour_vers_iso(t, iso);
}

/* ---------- liste ---------- */

enum { L_NUM, L_DEP, L_ARR, L_DATE, L_HDEP, L_HARR, L_DUREE, L_AVION, L_AVION_COUL, L_ID, L_N };

static int selection(void)                           /* id du vol choisi, -1 si aucun */
{
    GtkTreeModel *m;
    GtkTreeIter it;
    int id;
    GtkTreeSelection *s = gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("vol_table_liste")));
    if (!gtk_tree_selection_get_selected(s, &m, &it)) return -1;
    gtk_tree_model_get(m, &it, L_ID, &id, -1);
    return id;
}

static void compte(void)
{
    int n, id;
    char t[128];
    if (fa == NULL) return;
    n = gtk_tree_model_iter_n_children(gtk_tree_view_get_model(GTK_TREE_VIEW(Wa("vol_table_liste"))), NULL);
    id = selection();
    if (id != -1) g_snprintf(t, sizeof t, "%d vol%s · ligne choisie : %s", n, n > 1 ? "s" : "", chercher_vol(FICHIER_VOLS, id).numero);
    else if (n == 0) g_strlcpy(t, "Aucun vol trouvé", sizeof t);
    else g_snprintf(t, sizeof t, "%d vol%s", n, n > 1 ? "s" : "");
    label(fa, "vol_t2_compte", t);
}

static void remplir_liste(int choisir)               /* choisir = id à sélectionner, -1 = la première ligne */
{
    GtkTreeView *tv = GTK_TREE_VIEW(Wa("vol_table_liste"));
    GtkListStore *st = GTK_LIST_STORE(gtk_tree_view_get_model(tv));
    char mot[64], dep[41], arr[41], jour[11], d[16], h1[6], h2[16], date[11];
    GtkTreeIter it, garde;
    gboolean trouve = FALSE;
    int i, n;
    texte_de(Wa("vol_entry_recherche"), mot, sizeof mot);
    combo_texte(Wa("vol_combo_f_depart"), dep, sizeof dep);
    combo_texte(Wa("vol_combo_f_dest"), arr, sizeof arr);
    if (!lire_jour(Wa("vol_entry_f_date"), jour)) {
        ui_marquer_erreur(Wa("vol_entry_f_date"));
        toast(fa, FALSE, "Date : jj/mm/aaaa");
        return;
    }
    n = rechercher_vols(FICHIER_VOLS, mot, dep, arr, jour, tab_vols);
    gtk_list_store_clear(st);
    for (i = 0; i < n; i++) {
        Vol v = tab_vols[i];
        gboolean sans = strcmp(v.avion, "-") == 0;
        duree_texte(v, d, sizeof d);
        g_snprintf(h1, sizeof h1, "%.5s", v.date_dep + 11);
        arrivee_texte(v, h2, sizeof h2);
        iso_vers_jour(v.date_dep, date);
        gtk_list_store_append(st, &it);
        gtk_list_store_set(st, &it, L_NUM, v.numero, L_DEP, v.depart, L_ARR, v.arrivee, L_DATE, date, L_HDEP, h1, L_HARR, h2,
                           L_DUREE, d, L_AVION, sans ? "Non affecté" : v.avion,
                           L_AVION_COUL, theme_couleur(sans ? C_TEXTE3 : C_TEXTE), L_ID, v.id, -1);
        if (i == 0 || v.id == choisir) { garde = it; trouve = TRUE; }
    }
    if (trouve) {
        GtkTreePath *p = gtk_tree_model_get_path(GTK_TREE_MODEL(st), &garde);
        gtk_tree_view_set_cursor(tv, p, NULL, FALSE);
        gtk_tree_view_scroll_to_cell(tv, p, NULL, FALSE, 0, 0);
        gtk_tree_path_free(p);
    }
    compte();
}

static void filtres_remplir(void)
{
    combo_villes(Wa("vol_combo_f_depart"), 0, TRUE);
    combo_villes(Wa("vol_combo_f_dest"), 1, TRUE);
}

void vol_filtrer(void) { if (fa != NULL) remplir_liste(-1); }

/* ---------- navigation : le titre « Vols » n'apparaît que sur la liste ---------- */

static void titres(Shell *s)
{
    gboolean ici = gtk_notebook_get_nth_page(GTK_NOTEBOOK(s->pages), s->actif) == Wa("vol_vbox_module");
    int page = gtk_notebook_get_current_page(GTK_NOTEBOOK(Wa("vol_notebook_onglets")));
    if (ici && page != P_LISTE) { gtk_widget_hide(s->titre); gtk_widget_hide(s->sous_titre); }
    else { gtk_widget_show(s->titre); gtk_widget_show(s->sous_titre); }
}

/* appelée par la coquille quand on change de page dans le menu */
static void page_montree(Shell *s, int index)
{
    if (suite_admin != NULL) suite_admin(s, index);            /* la fonction d'un autre module, s'il y en a une */
    if (fa == NULL) return;
    if (gtk_notebook_get_nth_page(GTK_NOTEBOOK(s->pages), index) == Wa("vol_vbox_module")
        && gtk_notebook_get_current_page(GTK_NOTEBOOK(Wa("vol_notebook_onglets"))) == P_LISTE) {
        filtres_remplir();                                     /* un autre module a pu changer vols.txt */
        remplir_liste(selection());
    }
    titres(s);
}

static void montrer(int page)
{
    Shell *s = shell_de(fa);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(Wa("vol_notebook_onglets")), page);
    if (s != NULL) titres(s);
}

void vol_retour(void) { montrer(P_LISTE); }

/* ---------- ajouter / modifier ---------- */

/*
 * Lit la fiche dans v et affiche les contrôles de cohérence (option 1).
 * Retourne NULL si tout est bon, sinon le message ; champ reçoit le nom du champ faux ("" = aucun).
 */
static const char *lire_fiche(Vol *v, const char **champ)
{
    static char msg[160];
    char numero[64], jdep[11], jarr[11], hdep[16], harr[16], nb[24], prix[24], t[200], *fin;
    int i, bon_dep, bon_arr, villes, heures, o1, o2;
    Vol autre;

    memset(v, 0, sizeof *v);
    v->id = courant;
    texte_de(Wa("vol_entry_num"), numero, sizeof numero);
    texte_de(Wa("vol_entry_hdep"), hdep, sizeof hdep);
    texte_de(Wa("vol_entry_harr"), harr, sizeof harr);
    texte_de(Wa("vol_entry_prevus"), nb, sizeof nb);
    texte_de(Wa("vol_entry_prix"), prix, sizeof prix);
    combo_texte(Wa("vol_combo_depart"), v->depart, sizeof v->depart);
    combo_texte(Wa("vol_combo_dest"), v->arrivee, sizeof v->arrivee);
    v->escales = gtk_combo_box_get_active(GTK_COMBO_BOX(Wa("vol_combo_escales")));     /* combo STATIQUE */
    if (v->escales < 0) v->escales = 0;

    /* contrôle 1 : villes */
    villes = v->depart[0] != '\0' && v->arrivee[0] != '\0' && strcmp(v->depart, v->arrivee) != 0;
    label(fa, "vol_t2_ctrl1", villes ? "✓ Départ différent de la destination" : "✗ Choisissez deux villes différentes");

    /* contrôle 2 : dates et heures. Date d'arrivée vide = même jour que le départ */
    bon_dep = lire_jour(Wa("vol_entry_date"), jdep) && jdep[0] != '\0';
    bon_arr = lire_jour(Wa("vol_entry_date_arr"), jarr);
    if (jarr[0] == '\0') strcpy(jarr, jdep);
    g_snprintf(v->date_dep, sizeof v->date_dep, "%s %s", jdep, hdep);
    g_snprintf(v->date_arr, sizeof v->date_arr, "%s %s", jarr, harr);
    heures = bon_dep && bon_arr && heure_vol_valide(hdep) && heure_vol_valide(harr) && strcmp(v->date_arr, v->date_dep) > 0;
    label(fa, "vol_t2_ctrl2", heures ? "✓ Arrivée après le départ" : "✗ L'arrivée doit suivre le départ (jj/mm/aaaa et hh:mm)");
    if (heures) duree_texte(*v, t, sizeof t); else t[0] = '\0';
    ecrire("vol_entry_duree", t);

    /* contrôle 3 : aéroports ouverts et pas complets (module 6) */
    o1 = ville_ouverte(FICHIER_AEROPORTS, v->depart);
    o2 = ville_ouverte(FICHIER_AEROPORTS, v->arrivee);
    msg[0] = '\0';
    if (villes) {
        if (o1 != 1) g_snprintf(msg, sizeof msg, "Aéroport de %s %s", v->depart, o1 == 0 ? "fermé" : "inconnu");
        else if (o2 != 1) g_snprintf(msg, sizeof msg, "Aéroport de %s %s", v->arrivee, o2 == 0 ? "fermé" : "inconnu");
        else if (heures && ville_complete(FICHIER_VOLS, FICHIER_AEROPORTS, v->depart, jdep, courant))
            g_snprintf(msg, sizeof msg, "%s : nombre maximum de vols atteint ce jour-là", v->depart);
        else if (heures && ville_complete(FICHIER_VOLS, FICHIER_AEROPORTS, v->arrivee, jarr, courant))
            g_snprintf(msg, sizeof msg, "%s : nombre maximum de vols atteint ce jour-là", v->arrivee);
        if (msg[0] != '\0') g_snprintf(t, sizeof t, "✗ %s", msg);
        else g_snprintf(t, sizeof t, "✓ Aéroports de %s et de %s ouverts", v->depart, v->arrivee);
    } else g_strlcpy(t, "– Aéroports : choisissez les villes", sizeof t);
    label(fa, "vol_t2_ctrl3", t);

    /* ce qui empêche d'enregistrer, dans l'ordre des champs */
    *champ = "vol_entry_num";
    for (i = 0; numero[i] != '\0'; i++) {
        numero[i] = g_ascii_toupper(numero[i]);
        if (!g_ascii_isalnum(numero[i])) return "N° de vol : lettres et chiffres seulement";
    }
    if (i < 3 || i > 10) return "N° de vol : 3 à 10 caractères";
    strcpy(v->numero, numero);
    autre = chercher_numero_vol(FICHIER_VOLS, numero);
    if (autre.id != -1 && autre.id != courant) return "Ce n° de vol existe déjà";
    *champ = "vol_entry_date";
    if (!bon_dep) return "Date de départ : jj/mm/aaaa";
    *champ = "";
    if (!villes) return "Choisissez deux villes différentes";
    *champ = "vol_entry_hdep";
    if (!heure_vol_valide(hdep)) return "Heure de départ : hh:mm";
    *champ = "vol_entry_date_arr";
    if (!bon_arr) return "Date d'arrivée : jj/mm/aaaa";
    *champ = "vol_entry_harr";
    if (!heure_vol_valide(harr)) return "Heure d'arrivée : hh:mm";
    if (!heures) return "L'arrivée doit suivre le départ";
    if (duree_vol(*v) > 24 * 60) return "Durée de plus de 24 h : vérifiez les dates";
    *champ = "vol_entry_prevus";
    v->passagers = (int) strtol(nb, &fin, 10);
    if (nb[0] == '\0' || *fin != '\0' || v->passagers < 1 || v->passagers > 900) return "Passagers prévus : entre 1 et 900";
    *champ = "vol_entry_prix";
    for (i = 0; prix[i] != '\0'; i++) if (prix[i] == ',') prix[i] = '.';
    v->prix = strtod(prix, &fin);
    if (prix[0] == '\0' || *fin != '\0' || !(v->prix > 0 && v->prix < 100000)) return "Prix : un nombre plus grand que 0";
    *champ = "";
    return msg[0] != '\0' ? msg : NULL;
}

void vol_controler(void)                             /* à chaque changement de ville, de date ou d'heure */
{
    Vol v;
    const char *champ;
    if (fa != NULL && !remplissage) lire_fiche(&v, &champ);
}

static void ouvrir_fiche(int id)
{
    char t[64], jour[11];
    Vol v;
    memset(&v, 0, sizeof v);
    if (id != -1) {
        v = chercher_vol(FICHIER_VOLS, id);
        if (v.id == -1) { toast(fa, FALSE, "Ce vol n'existe plus"); vol_filtrer(); return; }
    }
    courant = id;
    remplissage = TRUE;
    combo_villes(Wa("vol_combo_depart"), 2, FALSE);
    combo_villes(Wa("vol_combo_dest"), 2, FALSE);
    ecrire("vol_entry_num", v.numero);
    combo_choisir(Wa("vol_combo_depart"), v.depart);
    combo_choisir(Wa("vol_combo_dest"), v.arrivee);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("vol_combo_escales")), v.escales);
    if (id == -1) {
        ecrire("vol_entry_date", ""); ecrire("vol_entry_date_arr", ""); ecrire("vol_entry_hdep", ""); ecrire("vol_entry_harr", "");
        ecrire("vol_entry_prevus", ""); ecrire("vol_entry_prix", "");
        g_strlcpy(t, "Ajouter un vol", sizeof t);
    } else {
        iso_vers_jour(v.date_dep, jour); ecrire("vol_entry_date", jour);
        iso_vers_jour(v.date_arr, jour); ecrire("vol_entry_date_arr", jour);
        g_snprintf(t, sizeof t, "%.5s", v.date_dep + 11); ecrire("vol_entry_hdep", t);
        g_snprintf(t, sizeof t, "%.5s", v.date_arr + 11); ecrire("vol_entry_harr", t);
        g_snprintf(t, sizeof t, "%d", v.passagers); ecrire("vol_entry_prevus", v.passagers > 0 ? t : "");
        g_snprintf(t, sizeof t, "%.2f", v.prix); ecrire("vol_entry_prix", t);
        g_snprintf(t, sizeof t, "Modifier le vol %s", v.numero);
    }
    label(fa, "vol_stitre_fiche", t);
    remplissage = FALSE;
    vol_controler();
    montrer(P_FICHE);
    gtk_widget_grab_focus(Wa("vol_entry_num"));
}

void vol_nouveau(void) { ouvrir_fiche(-1); }

void vol_modifier(void)
{
    int id = selection();
    if (id == -1) toast(fa, FALSE, "Choisissez d'abord un vol");
    else ouvrir_fiche(id);
}

void vol_enregistrer(void)
{
    Vol v, ancien;
    const char *champ, *faux = lire_fiche(&v, &champ), *texte = "Vol enregistré";
    AvionVol a;
    int r;
    if (faux != NULL) {
        if (champ[0] != '\0') ui_marquer_erreur(Wa(champ));
        toast(fa, FALSE, faux);
        return;
    }
    strcpy(v.avion, "-");
    strcpy(v.iata_dep, "-");
    strcpy(v.iata_arr, "-");
    if (courant == -1) {
        v.id = nouvel_id_vol(FICHIER_VOLS);
        r = ajouter_vol(FICHIER_VOLS, v);
    } else {
        ancien = chercher_vol(FICHIER_VOLS, courant);
        /* l'aéroport choisi par le module 6 reste valable tant que la ville ne change pas */
        if (strcmp(ancien.depart, v.depart) == 0) strcpy(v.iata_dep, ancien.iata_dep);
        if (strcmp(ancien.arrivee, v.arrivee) == 0) strcpy(v.iata_arr, ancien.iata_arr);
        if (ancien.id != -1 && strcmp(ancien.avion, "-") != 0) {      /* l'avion convient-il encore ? */
            a = chercher_avion_vol(FICHIER_AVIONS, ancien.avion);
            if (a.capacite >= v.passagers && !avion_occupe(FICHIER_VOLS, ancien.avion, v, NULL)) strcpy(v.avion, ancien.avion);
            else texte = "Vol enregistré · l'avion ne convient plus, choisissez-en un autre";
        }
        r = modifier_vol(FICHIER_VOLS, courant, v);
    }
    if (r != 1) { toast(fa, FALSE, r == 0 ? "Vol absent ou n° déjà utilisé" : "Erreur d'accès à vols.txt"); return; }
    filtres_remplir();
    remplir_liste(v.id);
    montrer(P_LISTE);
    toast(fa, TRUE, texte);
}

/* ---------- affecter un avion ---------- */

enum { A_MODELE, A_IMMAT, A_CAP, A_ETAT, A_COUL, A_OK, A_N };

/* immatriculation de la ligne choisie ; 1 si cet avion peut être affecté */
static int avion_selection(char *immat)
{
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *t;
    int ok;
    GtkTreeSelection *s = gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("vol_table_avions")));
    immat[0] = '\0';
    if (!gtk_tree_selection_get_selected(s, &m, &it)) return 0;
    gtk_tree_model_get(m, &it, A_IMMAT, &t, A_OK, &ok, -1);
    g_strlcpy(immat, t, 12);
    g_free(t);
    return ok;
}

void vol_avion_choisi(void)                          /* message sous le tableau */
{
    char t[200], immat[12], nb[24];
    AvionVol a;
    int p;
    if (fa == NULL || remplissage) return;
    texte_de(Wa("vol_entry_passagers"), nb, sizeof nb);
    p = atoi(nb);
    if (p <= 0) g_strlcpy(t, "Indiquez le nombre de passagers prévus.", sizeof t);
    else if (avion_selection(immat) == 0) g_strlcpy(t, "✗ Choisissez un avion « Disponible ».", sizeof t);
    else {
        a = chercher_avion_vol(FICHIER_AVIONS, immat);
        g_snprintf(t, sizeof t, "✓ Capacité de l'avion %s (%d) suffisante pour les passagers prévus (%d).", immat, a.capacite, p);
    }
    label(fa, "vol_t2_capmsg", t);
}

void vol_passagers(void)                             /* remplit le tableau selon le nombre de passagers */
{
    AvionVol t[MAX_AVIONS_VOL];
    Vol v;
    GtkTreeView *tv;
    GtkListStore *st;
    GtkTreeIter it, garde;
    char immat[12], numero[12], etat[40], cap[12], nb[24];
    int i, n, p, resa, ok, trouve = 0;
    if (fa == NULL || courant == -1) return;
    tv = GTK_TREE_VIEW(Wa("vol_table_avions"));
    st = GTK_LIST_STORE(gtk_tree_view_get_model(tv));
    avion_selection(immat);
    v = chercher_vol(FICHIER_VOLS, courant);
    if (immat[0] == '\0') strcpy(immat, v.avion);
    texte_de(Wa("vol_entry_passagers"), nb, sizeof nb);
    p = atoi(nb);
    resa = compter_reservations_vol(FICHIER_RESAS, courant);
    n = charger_avions_vol(FICHIER_AVIONS, t, MAX_AVIONS_VOL);
    remplissage = TRUE;
    gtk_list_store_clear(st);
    for (i = 0; i < n; i++) {
        ok = 0;
        if (!t[i].operationnel) strcpy(etat, "Pas en service");
        else if (avion_occupe(FICHIER_VOLS, t[i].immat, v, numero)) g_snprintf(etat, sizeof etat, "Pris par le vol %s", numero);
        else if (t[i].capacite < p || t[i].capacite < resa) strcpy(etat, "Capacité insuffisante");
        else { strcpy(etat, "Disponible"); ok = 1; }
        g_snprintf(cap, sizeof cap, "%d", t[i].capacite);
        gtk_list_store_append(st, &it);
        gtk_list_store_set(st, &it, A_MODELE, t[i].modele, A_IMMAT, t[i].immat, A_CAP, cap, A_ETAT, etat,
                           A_COUL, theme_couleur(ok ? C_SUCCES : C_ERREUR), A_OK, ok, -1);
        if (ok && (trouve == 0 || strcmp(t[i].immat, immat) == 0)) { garde = it; trouve = 1; }
    }
    if (trouve) {
        GtkTreePath *chemin = gtk_tree_model_get_path(GTK_TREE_MODEL(st), &garde);
        gtk_tree_selection_select_iter(gtk_tree_view_get_selection(tv), &garde);
        gtk_tree_view_scroll_to_cell(tv, chemin, NULL, FALSE, 0, 0);      /* la ligne choisie reste visible */
        gtk_tree_path_free(chemin);
    }
    remplissage = FALSE;
    vol_avion_choisi();
    if (n == 0) label(fa, "vol_t2_capmsg", "✗ Aucun avion dans avions.txt (module 5).");
}

void vol_ouvrir_affectation(void)
{
    char t[200];
    int id = selection();
    Vol v;
    if (id == -1) { toast(fa, FALSE, "Choisissez d'abord un vol"); return; }
    v = chercher_vol(FICHIER_VOLS, id);
    courant = id;
    resume_vol(v, t, sizeof t);
    label(fa, "vol_t2_avion", t);
    gtk_list_store_clear(GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(Wa("vol_table_avions")))));
    g_snprintf(t, sizeof t, "%d", v.passagers);
    ecrire("vol_entry_passagers", v.passagers > 0 ? t : "");
    vol_passagers();
    montrer(P_AVION);
}

void vol_affecter(void)
{
    char immat[12], nb[24], *fin;
    int p, r;
    texte_de(Wa("vol_entry_passagers"), nb, sizeof nb);
    p = (int) strtol(nb, &fin, 10);
    if (*fin != '\0') p = 0;
    avion_selection(immat);
    r = affecter_avion(FICHIER_VOLS, FICHIER_AVIONS, FICHIER_RESAS, courant, immat, p);
    toast(fa, r == 1, message_avion(r));
    if (r == -7) ui_marquer_erreur(Wa("vol_entry_passagers"));
    if (r != 1) return;
    remplir_liste(courant);
    montrer(P_LISTE);
}

/* ---------- annulation ---------- */

void vol_demander_annulation(void)
{
    char t[200];
    int id = selection();
    Vol v;
    if (id == -1) { toast(fa, FALSE, "Choisissez d'abord un vol"); return; }
    v = chercher_vol(FICHIER_VOLS, id);
    courant = id;
    g_snprintf(t, sizeof t, "Annuler le vol %s ?", v.numero);
    label(fa, "vol_stitre_annul", t);
    resume_vol(v, t, sizeof t);
    label(fa, "vol_t2_annul", t);
    g_snprintf(t, sizeof t, "%d", compter_reservations_vol(FICHIER_RESAS, id));     /* module 3 */
    label(fa, "vol_val_resa", t);
    label(fa, "vol_val_avion", strcmp(v.avion, "-") == 0 ? "Aucun" : v.avion);
    g_snprintf(t, sizeof t, "%d", compter_equipage_vol(FICHIER_AFFECTATIONS, id));         /* module 4 */
    label(fa, "vol_val_equipage", t);
    montrer(P_ANNUL);
}

void vol_confirmer_annulation(void)
{
    int r = annuler_vol_cascade(FICHIER_VOLS, FICHIER_RESAS, FICHIER_AFFECTATIONS, courant);
    courant = -1;
    filtres_remplir();
    remplir_liste(-1);
    montrer(P_LISTE);
    if (r == 1) toast(fa, TRUE, "Vol annulé, réservations et équipage mis à jour");
    else toast(fa, FALSE, r == 0 ? "Ce vol n'existe plus" : "Erreur d'accès aux fichiers");
}

/* ---------- ouverture ---------- */

static void theme_change_vol(void) { if (fa != NULL) remplir_liste(selection()); }   /* couleurs de la liste */

static void fermeture_admin(GtkWidget *w, gpointer d)
{
    theme_oublier(theme_change_vol);
    fa = NULL;
}

void vol_admin_ouvrir(GtkWidget *fenetre)
{
    static const char *cols[] = {"N° VOL", "DÉPART", "DESTINATION", "DATE", "DÉP.", "ARR.", "DURÉE", "AVION"};
    static const char *cols_av[] = {"MODÈLE", "IMMATRICULATION", "CAPACITÉ", "ÉTAT"};
    GtkTreeView *tv;
    GtkListStore *st;
    Shell *s;
    int i;
    fa = fenetre;
    courant = -1;
    g_signal_connect(fenetre, "destroy", G_CALLBACK(fermeture_admin), NULL);

    tv = GTK_TREE_VIEW(Wa("vol_table_liste"));
    for (i = 0; i < 8; i++) ui_colonne(tv, cols[i], i, i == L_AVION ? L_AVION_COUL : -1, 0, i == 0);
    st = gtk_list_store_new(L_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                            G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    gtk_tree_view_set_model(tv, GTK_TREE_MODEL(st));
    g_object_unref(st);
    g_signal_connect_swapped(gtk_tree_view_get_selection(tv), "changed", G_CALLBACK(compte), NULL);

    tv = GTK_TREE_VIEW(Wa("vol_table_avions"));
    for (i = 0; i < 4; i++) ui_colonne(tv, cols_av[i], i, i == A_ETAT ? A_COUL : -1, 0, i == 0 || i == A_ETAT);
    st = gtk_list_store_new(A_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    gtk_tree_view_set_model(tv, GTK_TREE_MODEL(st));
    g_object_unref(st);

    gtk_editable_set_editable(GTK_EDITABLE(Wa("vol_entry_duree")), FALSE);     /* calculée, jamais saisie */
    ui_indice(Wa("vol_entry_recherche"), "N° de vol, ville");
    ui_indice(Wa("vol_entry_f_date"), "jj/mm/aaaa");
    ui_indice(Wa("vol_entry_date_arr"), "vide = même jour");
    ui_indice(Wa("vol_entry_hdep"), "hh:mm");
    ui_indice(Wa("vol_entry_harr"), "hh:mm");
    filtres_remplir();
    remplir_liste(-1);
    theme_ecouter(theme_change_vol);
    s = shell_de(fenetre);
    if (s != NULL) {
        suite_admin = s->montree;                              /* on garde la fonction déjà branchée */
        s->montree = page_montree;
    }
}

/* #####################################################################
 * 3. ESPACE PASSAGER
 * ##################################################################### */

enum { R_NUM, R_DEP, R_ARR, R_DATE, R_HDEP, R_HARR, R_ID, R_N };

static void (*ouvrir_reservation)(int id_vol) = NULL;

void vol_brancher_reservation(void (*ouvrir)(int id_vol)) { ouvrir_reservation = ouvrir; }

static int vol_choisi(void)
{
    GtkTreeModel *m;
    GtkTreeIter it;
    int id;
    GtkTreeSelection *s = gtk_tree_view_get_selection(GTK_TREE_VIEW(We("vol_table_res")));
    if (!gtk_tree_selection_get_selected(s, &m, &it)) return -1;
    gtk_tree_model_get(m, &it, R_ID, &id, -1);
    return id;
}

void vol_details(void)                               /* carte de droite : le vol de la ligne choisie */
{
    char t[160], jour[11], prix[32];
    int id, d;
    Vol v;
    if (fe == NULL) return;
    id = vol_choisi();
    v = chercher_vol(FICHIER_VOLS, id);
    if (id == -1 || v.id == -1) { gtk_widget_hide(We("vol_carte_details")); return; }
    g_snprintf(t, sizeof t, "Détails du vol %s", v.numero);
    label(fe, "vol_stitre_det", t);
    iso_vers_jour(v.date_dep, jour);
    g_snprintf(t, sizeof t, "%s · %s · %.5s", v.depart, jour, v.date_dep + 11);
    label(fe, "vol_val_ddep", t);
    iso_vers_jour(v.date_arr, jour);
    g_snprintf(t, sizeof t, "%s · %s · %.5s", v.arrivee, jour, v.date_arr + 11);
    label(fe, "vol_val_darr", t);
    d = duree_vol(v);
    g_snprintf(t, sizeof t, "%d h %02d min", d / 60, d % 60);
    label(fe, "vol_val_ddur", t);
    ui_montant(v.prix, prix, sizeof prix);
    g_snprintf(t, sizeof t, "%s · %s", prix, escales_texte(v.escales));
    label(fe, "vol_val_dprix", t);
    gtk_widget_show(We("vol_carte_details"));
}

/* seulement les vols qui ne sont pas encore partis */
void vol_chercher(void)
{
    GtkTreeView *tv = GTK_TREE_VIEW(We("vol_table_res"));
    GtkListStore *st = GTK_LIST_STORE(gtk_tree_view_get_model(tv));
    char dep[41], arr[41], jour[11], date[11], h1[6], h2[16], t[80], maintenant[20];
    time_t now = time(NULL);
    GtkTreeIter it;
    int i, n, k = 0;
    combo_texte(We("vol_combo_e_depart"), dep, sizeof dep);
    combo_texte(We("vol_combo_e_dest"), arr, sizeof arr);
    if (!lire_jour(We("vol_entry_e_date"), jour)) {
        ui_marquer_erreur(We("vol_entry_e_date"));
        toast(fe, FALSE, "Date : jj/mm/aaaa");
        return;
    }
    strftime(maintenant, sizeof maintenant, "%Y-%m-%d %H:%M", localtime(&now));
    n = rechercher_vols(FICHIER_VOLS, "", dep, arr, jour, tab_vols);
    gtk_list_store_clear(st);
    for (i = 0; i < n; i++) {
        Vol v = tab_vols[i];
        if (strcmp(v.date_dep, maintenant) <= 0) continue;
        g_snprintf(h1, sizeof h1, "%.5s", v.date_dep + 11);
        arrivee_texte(v, h2, sizeof h2);
        iso_vers_jour(v.date_dep, date);
        gtk_list_store_append(st, &it);
        gtk_list_store_set(st, &it, R_NUM, v.numero, R_DEP, v.depart, R_ARR, v.arrivee, R_DATE, date,
                           R_HDEP, h1, R_HARR, h2, R_ID, v.id, -1);
        k++;
    }
    if (k == 0) g_strlcpy(t, "Aucun vol à venir pour cette recherche", sizeof t);
    else g_snprintf(t, sizeof t, "%d vol%s à venir · cliquez sur une ligne pour voir les détails", k, k > 1 ? "s" : "");
    label(fe, "vol_t2_nb", t);
    if (gtk_tree_model_get_iter_first(GTK_TREE_MODEL(st), &it))
        gtk_tree_selection_select_iter(gtk_tree_view_get_selection(tv), &it);
    vol_details();
}

void vol_reserver(void)
{
    int id = vol_choisi();
    if (id == -1) return;
    if (ouvrir_reservation != NULL) ouvrir_reservation(id);
    else toast(fe, TRUE, "La réservation s'ouvrira ici après la fusion (module 3)");
}

static void fermeture_espace(GtkWidget *w, gpointer d) { fe = NULL; }

void vol_espace_ouvrir(GtkWidget *fenetre)
{
    static const char *cols[] = {"N° VOL", "DÉPART", "DESTINATION", "DATE", "DÉP.", "ARR."};      /* la durée est dans la carte de détails */
    GtkTreeView *tv;
    GtkListStore *st;
    int i;
    fe = fenetre;
    g_signal_connect(fenetre, "destroy", G_CALLBACK(fermeture_espace), NULL);
    tv = GTK_TREE_VIEW(We("vol_table_res"));
    for (i = 0; i < 6; i++) ui_colonne(tv, cols[i], i, -1, 0, i == 0);
    st = gtk_list_store_new(R_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                            G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    gtk_tree_view_set_model(tv, GTK_TREE_MODEL(st));
    g_object_unref(st);
    combo_villes(We("vol_combo_e_depart"), 0, TRUE);
    combo_villes(We("vol_combo_e_dest"), 1, TRUE);
    ui_indice(We("vol_entry_e_date"), "jj/mm/aaaa");
    vol_chercher();
}

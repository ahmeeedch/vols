#ifndef VOL_H_INCLUDED
#define VOL_H_INCLUDED
#include <gtk/gtk.h>

/*
 * Carthage Airways - module 2 : gestion des vols
 * Un seul .h (ce fichier) et un seul .c (vol.c) pour tout le module.
 *   1. back                    structures + fonctions sur les fichiers .txt
 *   2. espace administrateur   liste, fiche, affectation d'un avion, annulation
 *   3. espace passager         recherche et details d'un vol
 */

#define MAX_VOLS 500
#define MAX_AVIONS_VOL 100
#define MAX_AEROPORTS_VOL 100

/* Fichiers de donnees. A la fusion, le Makefile peut donner d'autres chemins (-DFICHIER_VOLS=...). */
#ifndef FICHIER_VOLS
#define FICHIER_VOLS         "vols.txt"          /* fichier commun aux modules 2, 3, 4 et 6 */
#endif
#ifndef FICHIER_AVIONS
#define FICHIER_AVIONS       "avions.txt"        /* module 5 */
#endif
#ifndef FICHIER_AEROPORTS
#define FICHIER_AEROPORTS    "aeroports.txt"     /* module 6 */
#endif
#ifndef FICHIER_RESAS
#define FICHIER_RESAS "reservations.txt"  /* module 3 : le statut est le 10e champ */
#endif
#ifndef FICHIER_AFFECTATIONS
#define FICHIER_AFFECTATIONS "affectations.txt"  /* module 4 : matricule;id_vol */
#endif

typedef struct
{
    int id;                    /* cle interne : c'est elle que gardent les reservations et le personnel */
    char numero[12];           /* TU101 : unique aussi */
    char depart[41];
    char arrivee[41];
    char date_dep[17];         /* "AAAA-MM-JJ HH:MM" : strcmp suffit pour comparer deux dates */
    char date_arr[17];
    double prix;
    int escales;
    int passagers;             /* nombre de passagers prevus */
    char avion[12];            /* immatriculation, "-" = pas d'avion */
    char iata_dep[4];          /* rempli par le module 6, "-" = pas encore choisi */
    char iata_arr[4];
} Vol;

typedef struct
{
    char immat[12];
    char modele[31];
    int capacite;
    int operationnel;          /* 0 = en maintenance ou hors service */
} AvionVol;

typedef struct
{
    char code[4];
    char ville[41];
    int capacite;              /* vols par jour */
    int ouvert;
} AeroportVol;

/* ===================== 1. back ===================== */

// sauf indication : 1 = reussi, 0 = non, -1 = fichier inaccessible

// vols
int charger_vols(char *filename, Vol t[], int max);                  // retourne le nombre de vols lus
int ajouter_vol(char *filename, Vol v);                              // 0 = numero deja utilise
int modifier_vol(char *filename, int id, Vol nouv);                  // 0 = numero deja utilise ou vol absent
int supprimer_vol(char *filename, int id);
Vol chercher_vol(char *filename, int id);                            // id -1 si introuvable
Vol chercher_numero_vol(char *filename, char *numero);               // id -1 si introuvable
int nouvel_id_vol(char *filename);
int rechercher_vols(char *filename, char *mot, char *depart, char *arrivee, char *jour, Vol r[]);

// dates et heures
int jour_vers_iso(char *jour, char *iso);                            // "03/11/2026" -> "2026-11-03", 0 si date fausse
void iso_vers_jour(char *iso, char *jour);                           // l'inverse
int heure_vol_valide(char *heure);                                   // "08:15"
int duree_vol(Vol v);                                                // en minutes

// aeroports (option 1 : controles de coherence)
int charger_aeroports_vol(char *filename, AeroportVol t[], int max);
int ville_ouverte(char *fic_aeroports, char *ville);                 // 1 ouverte, 0 fermee, -1 inconnue
int ville_complete(char *fic_vols, char *fic_aeroports, char *ville, char *jour, int id_ignore);

// fonction specifique : affecter un avion
int charger_avions_vol(char *filename, AvionVol t[], int max);
AvionVol chercher_avion_vol(char *filename, char *immat);            // immat "-1" si introuvable
int avion_occupe(char *fic_vols, char *immat, Vol v, char *numero);  // 1 = deja sur un autre vol au meme moment
int affecter_avion(char *fic_vols, char *fic_avions, char *fic_resa, int id, char *immat, int passagers);
char *message_avion(int code);

// option 2 : annulation en cascade
int compter_reservations_vol(char *fic_resa, int id);
int annuler_reservations_vol(char *fic_resa, int id);                // retourne le nombre de reservations annulees
int compter_equipage_vol(char *fic_affect, int id);
int liberer_equipage_vol(char *fic_affect, int id);                  // retourne le nombre de membres liberes
int annuler_vol_cascade(char *fic_vols, char *fic_resa, char *fic_affect, int id);

/* ===================== 2. espace administrateur ===================== */

void vol_admin_ouvrir(GtkWidget *fenetre);          /* apres ui_habiller() et shell_attacher() */
void vol_filtrer(void);
void vol_nouveau(void);
void vol_modifier(void);
void vol_enregistrer(void);
void vol_controler(void);
void vol_retour(void);
void vol_ouvrir_affectation(void);
void vol_passagers(void);
void vol_avion_choisi(void);
void vol_affecter(void);
void vol_demander_annulation(void);
void vol_confirmer_annulation(void);

/* ===================== 3. espace passager ===================== */

void vol_espace_ouvrir(GtkWidget *fenetre);
void vol_chercher(void);
void vol_details(void);
void vol_reserver(void);
void vol_brancher_reservation(void (*ouvrir)(int id_vol));   /* a la fusion : ouvre le module 3 */

#endif // VOL_H_INCLUDED

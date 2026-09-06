/* Gemeinsamer Unterbau der Apps: Daten als schlichte Textdateien.
 *
 * Alles wird zeilenweise in UTF-8 unter /mnt/ext1/Daten abgelegt, mit
 * Tabulator als Trennzeichen. Damit bleiben die Dateien am Rechner lesbar
 * und lassen sich mit jedem Editor oder einer Tabelle bearbeiten - das ist
 * wichtiger als ein sparsames Format, denn ein Lesegeraet ist kein Ort, an
 * dem man Daten einschliessen will.
 */
#ifndef DATEN_H
#define DATEN_H

#ifndef DATEN_ORDNER              /* der Nachbau am PC setzt einen anderen Ordner */
#define DATEN_ORDNER "/mnt/ext1/Daten"
#endif
#define MAX_ZEILEN 8000     /* der Buchindex ist die groesste Liste */
#define MAX_LAENGE 512

typedef struct {
    char **zeile;      /* zeile[i] ist eine vollstaendige Zeile ohne Zeilenende */
    int anzahl;
    int platz;
} Liste;

/* Anlegen und Freigeben */
Liste *liste_neu(void);
void   liste_frei(Liste *l);

/* Zeilen */
void liste_anhaengen(Liste *l, const char *text);
void liste_setzen(Liste *l, int i, const char *text);
void liste_loeschen(Liste *l, int i);
void liste_tauschen(Liste *l, int a, int b);
void liste_sortieren(Liste *l);

/* Datei: der Name ist ohne Pfad, etwa "kontakte.txt" */
int liste_laden(Liste *l, const char *datei);
int liste_speichern(Liste *l, const char *datei);

/* Felder innerhalb einer Zeile, getrennt durch Tabulator.
 * feld() schreibt in einen mitgegebenen Puffer und gibt ihn zurueck. */
char *feld(const char *zeile, int nr, char *puffer, int groesse);
void  feld_setzen(char *zeile, int nr, const char *wert, int groesse);
int   feld_anzahl(const char *zeile);

/* Hilfen fuer Text */
void  kuerzen(char *s);                       /* Leerraum am Rand entfernen */
int   enthaelt(const char *heu, const char *nadel);  /* Suche ohne Gross-/Kleinschreibung, mit Umlauten */
void  heute(char *puffer, int groesse);       /* JJJJ-MM-TT */
void  jetzt(char *puffer, int groesse);       /* JJJJ-MM-TT HH:MM */

/* Datumsrechnung mit Tagen der Form JJJJ-MM-TT */
int   tage_bis(const char *datum);            /* von heute aus; 99999 ohne Datum */
void  datum_plus(const char *datum, int tage, char *puffer, int groesse);
int   wochentag(const char *datum);           /* 0 Montag ... 6 Sonntag, -1 Fehler */
int   datum_gueltig(const char *datum);

/* Eine Zeile mit Zeitstempel an Daten/programm.log anhaengen. Damit laesst
 * sich am Rechner nachlesen, wie weit ein Programm gekommen ist, wenn es
 * am Geraet nicht tut, was es soll. */
void  protokoll(const char *format, ...);

#endif

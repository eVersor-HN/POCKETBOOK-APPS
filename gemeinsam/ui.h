/* Gemeinsame Oberflaeche aller Apps.
 *
 * Absichtlich eine eigene, einfache Liste statt OpenList aus inkview: So
 * sehen alle Apps gleich aus, die Zeilenhoehe passt zum Finger, und das
 * Verhalten ist vorhersagbar. E-Ink mag wenige, grosse Flaechen und keine
 * Animation.
 *
 * Aufbau eines Bildschirms:
 *   Kopfzeile mit Titel und Seitenzahl
 *   Liste mit Eintraegen, ein Fingertipp waehlt
 *   Fusszeile mit bis zu vier Schaltflaechen
 */
#ifndef UI_H
#define UI_H

#define UI_MAX_KNOEPFE 5

/* Regeln fuer die Fusszeile:
 *   Jede Ansicht hat einen Knopf »Zurück«, ganz links: eine Ebene hoeher,
 *   auf der obersten Ebene beendet er das Programm.
 *   Geblaettert wird mit »<« und »>«, ganz rechts; die beiden sind halb so
 *   breit wie die anderen Knoepfe. */

typedef struct {
    const char *beschriftung;
    void (*tun)(void);
} Knopf;

/* Einmalig beim Start aufrufen */
void ui_start(void);

/* Schrift und Masse */
int  ui_breite(void);
int  ui_hoehe(void);
int  ui_zeilenhoehe(void);
int  ui_zeilen_je_seite(void);
int  ui_rand(void);                 /* Abstand zum Bildschirmrand */
int  ui_spalte_rechts(void);        /* Breite der rechten Spalte (Datum, Zahl) */

/* Bildschirm zeichnen: Titel, Eintraege, Fusszeile.
 * zeichne_zeile darf 0 sein, dann wird eintrag[i] schlicht ausgegeben. */
void ui_seite(const char *titel,
              char **eintrag, int anzahl, int erste,
              void (*zeichne_zeile)(int index, int x, int y, int breite, int hoehe),
              Knopf *knopf, int knoepfe);

/* Welche Zeile wurde angetippt? Gibt den Index in der Liste oder -1. */
int ui_zeile_bei(int y, int erste, int anzahl);
/* Welcher Knopf wurde angetippt? Gibt Nummer oder -1. Die Breiten stammen
 * von den zuletzt mit ui_seite gezeichneten Knoepfen; der Parameter knoepfe
 * wird nur gebraucht, wenn noch nichts gezeichnet wurde. */
int ui_knopf_bei(int x, int y, int knoepfe);

/* Bausteine */
void ui_text(int x, int y, int breite, int hoehe, const char *text, int ausrichtung);
void ui_absatz(int x, int y, int breite, int hoehe, const char *text);   /* Fliesstext, oben beginnend */
void ui_klein(int x, int y, int breite, int hoehe, const char *text, int ausrichtung);
void ui_fett(int x, int y, int breite, int hoehe, const char *text, int ausrichtung);
void ui_linie(int y);
int  ui_texthoehe(int breite, const char *text);   /* Hoehe von Fliesstext in der Normalschrift */
void ui_zeigen(void);          /* vollstaendige Auffrischung */
void ui_zeigen_schnell(void);  /* schnelle Teilauffrischung */

/* Meldungen und Fragen */
void ui_hinweis(const char *text);
void ui_frage(const char *text, void (*wenn_ja)(void));
void ui_frage_antwort(int knopf);   /* intern */

/* Texteingabe: ruft danach fertig() mit dem eingegebenen Text auf.
 * Darf auch aus dem Rueckruf einer vorigen Eingabe heraus aufgerufen werden;
 * die naechste Tastatur kommt dann, sobald die alte wirklich zu ist. */
void ui_eingabe(const char *titel, const char *vorgabe, void (*fertig)(char *));
void ui_zahl(const char *titel, const char *vorgabe, void (*fertig)(char *));

/* Formular: fragt die Felder nacheinander ab und schreibt die Antworten
 * tabulatorgetrennt in entwurf (der schon Vorgaben enthalten darf).
 * Ein '#' am Anfang eines Feldnamens kennzeichnet ein Zahlenfeld (der
 * Name erscheint ohne '#'). Neue Eintraege nicht vorbelegen: Der Feldname
 * erscheint nur im leeren Feld als grauer Hinweis; Standardwerte setzt die
 * App, wenn das Feld leer bleibt. Am Ende wird fertig() aufgerufen. */
void ui_formular(const char **feldname, int anzahl, char *entwurf, int groesse,
                 void (*fertig)(void));

/* Auswahlliste als eigener Bildschirm: fertig(index) oder fertig(-1) bei
 * Abbruch. Damit sie Tipper bekommt, ruft jede App am Anfang ihres
 * Ereignis-Handlers ui_modal() auf und hoert auf, wenn es 1 liefert. */
void ui_wahl(const char *titel, const char **eintrag, int anzahl, void (*fertig)(int));
int  ui_modal(int typ, int p1, int p2);

/* Uebersetzung; siehe sprache.h */
#include "sprache.h"

#endif

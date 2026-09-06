/* Kontakte - Adressbuch fuer das PocketBook.
 *
 * Speichert unter /mnt/ext1/Daten/kontakte.txt, eine Zeile je Person, Felder
 * durch Tabulator getrennt: Name, Telefon, E-Mail, Notiz. Die Datei laesst
 * sich am Rechner mit jedem Editor oder einer Tabellenkalkulation oeffnen;
 * wer seine Kontakte lieber dort pflegt, kann das tun.
 *
 * Bedienung: Liste antippen oeffnet den Eintrag, unten Neu, Suchen, Blaettern.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "kontakte.txt"
#define FELDER 4
static const char *FELDNAME[FELDER] = { "Name", "Telefon", "E-Mail", "Notiz" };

static Liste *alle;          /* alle Kontakte */
static Liste *sicht;         /* das, was gerade angezeigt wird */
static int    zeiger[MAX_ZEILEN];   /* sicht[i] gehoert zu alle[zeiger[i]] */
static char   suche[128] = "";
static int    erste = 0;     /* erster sichtbarer Eintrag */
static int    gewaehlt = -1; /* Index in alle */
static int    ansicht = 0;   /* 0 Liste, 1 Einzelansicht */
static int    schritt = -1;  /* welches Feld gerade bearbeitet wird */
static char   entwurf[MAX_LAENGE];  /* Zeile in Arbeit */
static int    neu_angelegt = 0;

static void zeichne(void);

/* ---------- Daten ---------- */

static void sicht_bauen(void)
{
    int i;
    char name[MAX_LAENGE], tel[MAX_LAENGE], zeile[MAX_LAENGE];
    for (i = 0; i < sicht->anzahl; i++) free(sicht->zeile[i]);
    sicht->anzahl = 0;
    for (i = 0; i < alle->anzahl; i++) {
        if (suche[0] && !enthaelt(alle->zeile[i], suche)) continue;
        feld(alle->zeile[i], 0, name, sizeof(name));
        feld(alle->zeile[i], 1, tel, sizeof(tel));
        snprintf(zeile, sizeof(zeile), "%s\t%s", name, tel);
        zeiger[sicht->anzahl] = i;
        liste_anhaengen(sicht, zeile);
    }
    if (erste >= sicht->anzahl) erste = 0;
}

static void laden(void)
{
    liste_laden(alle, DATEI);
    liste_sortieren(alle);
    sicht_bauen();
}

static void speichern(void)
{
    liste_sortieren(alle);
    if (!liste_speichern(alle, DATEI))
        ui_hinweis("Die Datei ließ sich nicht schreiben.");
    sicht_bauen();
}

/* ---------- Bearbeiten ---------- */

static void schritt_weiter(char *text);

static void frage_feld(void)
{
    char titel[64], wert[MAX_LAENGE];
    if (schritt < 0 || schritt >= FELDER) return;
    snprintf(titel, sizeof(titel), T("%s eingeben"), T(FELDNAME[schritt]));
    feld(entwurf, schritt, wert, sizeof(wert));
    ui_eingabe(titel, wert, schritt_weiter);
}

static void schritt_weiter(char *text)
{
    char sauber[MAX_LAENGE];
    snprintf(sauber, sizeof(sauber), "%s", text ? text : "");
    kuerzen(sauber);
    /* Tabulatoren wuerden die Felder zerreissen */
    { char *p; while ((p = strchr(sauber, '\t'))) *p = ' '; }
    feld_setzen(entwurf, schritt, sauber, sizeof(entwurf));
    schritt++;
    if (schritt < FELDER) { frage_feld(); return; }

    /* fertig */
    schritt = -1;
    { char name[MAX_LAENGE]; feld(entwurf, 0, name, sizeof(name));
      if (!name[0]) { ui_hinweis("Ohne Namen wird nichts gespeichert."); zeichne(); return; } }
    if (neu_angelegt) liste_anhaengen(alle, entwurf);
    else if (gewaehlt >= 0) liste_setzen(alle, gewaehlt, entwurf);
    neu_angelegt = 0;
    speichern();
    ansicht = 0;
    gewaehlt = -1;
    zeichne();
}

static void bearbeiten_start(int neu)
{
    neu_angelegt = neu;
    if (neu) snprintf(entwurf, sizeof(entwurf), "\t\t\t");
    else snprintf(entwurf, sizeof(entwurf), "%s", alle->zeile[gewaehlt]);
    schritt = 0;
    frage_feld();
}

static void loeschen_wirklich(void)
{
    if (gewaehlt < 0) return;
    liste_loeschen(alle, gewaehlt);
    speichern();
    gewaehlt = -1;
    ansicht = 0;
    zeichne();
}

/* ---------- Knoepfe ---------- */

static void k_neu(void)     { bearbeiten_start(1); }
static void k_aendern(void) { bearbeiten_start(0); }
static void k_loeschen(void){ ui_frage("Diesen Kontakt löschen?", loeschen_wirklich); }
static void k_liste(void)   { ansicht = 0; gewaehlt = -1; zeichne(); }

static void suche_gesetzt(char *text)
{
    snprintf(suche, sizeof(suche), "%s", text ? text : "");
    kuerzen(suche);
    erste = 0;
    sicht_bauen();
    zeichne();
}

static void k_suchen(void)
{
    if (suche[0]) { suche[0] = 0; erste = 0; sicht_bauen(); zeichne(); }
    else ui_eingabe("Suchen nach", "", suche_gesetzt);
}

static void k_zurueck(void)
{
    int p = ui_zeilen_je_seite();
    erste -= p; if (erste < 0) erste = 0;
    zeichne();
}

static void k_weiter(void)
{
    int p = ui_zeilen_je_seite();
    if (erste + p < sicht->anzahl) erste += p;
    zeichne();
}

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_liste[5] = {
    { "Zurück", k_ende }, { "Neu", k_neu }, { "Suchen", k_suchen }, { "<", k_zurueck }, { ">", k_weiter }
};
static Knopf knoepfe_einzeln[3] = {
    { "Zurück", k_liste }, { "Ändern", k_aendern }, { "Löschen", k_loeschen }
};

/* ---------- Zeichnen ---------- */

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    char name[MAX_LAENGE], tel[MAX_LAENGE];
    feld(sicht->zeile[i], 0, name, sizeof(name));
    feld(sicht->zeile[i], 1, tel, sizeof(tel));
    ui_text(x, y, b * 3 / 5, h, name, ALIGN_LEFT);
    ui_klein(x + b * 3 / 5, y, b * 2 / 5, h, tel, ALIGN_RIGHT);
}

static void einzelansicht(void)
{
    int b = ui_breite(), z = ui_zeilenhoehe(), y, i;
    char wert[MAX_LAENGE], name[MAX_LAENGE];
    ClearScreen();
    feld(alle->zeile[gewaehlt], 0, name, sizeof(name));
    ui_seite(name, NULL, 0, 0, NULL, knoepfe_einzeln, 3);
    y = z + z / 2;
    for (i = 0; i < FELDER; i++) {
        feld(alle->zeile[gewaehlt], i, wert, sizeof(wert));
        ui_klein(ui_rand(), y, b - 2 * ui_rand(), z * 2 / 3, T(FELDNAME[i]), ALIGN_LEFT);
        ui_text(ui_rand(), y + z * 2 / 3, b - 2 * ui_rand(), z, wert[0] ? wert : "-", ALIGN_LEFT);
        y += z * 2;
    }
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[128];
    if (ansicht == 1 && gewaehlt >= 0) { einzelansicht(); return; }
    if (suche[0]) snprintf(titel, sizeof(titel), T("Kontakte: %s"), suche);
    else snprintf(titel, sizeof(titel), "%s", T("Kontakte"));
    knoepfe_liste[2].beschriftung = suche[0] ? "Alle" : "Suchen";
    ui_seite(titel, sicht->zeile, sicht->anzahl, erste, zeile_zeichnen, knoepfe_liste, 5);
    ui_zeigen();
}

/* ---------- Ereignisse ---------- */

static int tippen(int x, int y)
{
    int k, i;
    int anzahl_knoepfe = (ansicht == 1) ? 3 : 5;
    Knopf *satz = (ansicht == 1) ? knoepfe_einzeln : knoepfe_liste;
    k = ui_knopf_bei(x, y, anzahl_knoepfe);
    if (k >= 0 && k < anzahl_knoepfe) { satz[k].tun(); return 1; }
    if (ansicht == 0) {
        i = ui_zeile_bei(y, erste, sicht->anzahl);
        if (i >= 0) { gewaehlt = zeiger[i]; ansicht = 1; zeichne(); return 1; }
    }
    return 0;
}


/* Englische Fassung der Beschriftungen; siehe sprache.h */
static const char *SPRACHE[][2] = {
    {"Telefon", "Phone"},
    {"E-Mail", "E-mail"},
    {"%s eingeben", "Enter %s"},
    {"Diesen Kontakt löschen?", "Delete this contact?"},
    {"Suchen nach", "Search for"},
    {"Kontakte: %s", "Contacts: %s"},
    {"Kontakte", "Contacts"},
    {"Alle", "All"},
};

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        alle = liste_neu();
        sicht = liste_neu();
        laden();
        zeichne();
        return 1;
    case EVT_SHOW:
        zeichne();
        return 1;
    case EVT_POINTERUP:
        return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (p1 == IV_KEY_PREV) { k_zurueck(); return 1; }
        if (p1 == IV_KEY_NEXT) { k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) {
            if (ansicht == 1) { k_liste(); return 1; }
            CloseApp();
        }
        return 0;
    case EVT_EXIT:
        liste_frei(alle);
        liste_frei(sicht);
        return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

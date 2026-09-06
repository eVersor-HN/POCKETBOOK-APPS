/* Logbuch - Tagebuch mit festen Feldern: Wetter, Temperatur, Vorkommnisse.
 *
 * Datei /mnt/ext1/Daten/logbuch.txt:  Zeitpunkt  Wetter  Temperatur  Text
 *
 * Neueste Einträge oben. Gedacht als Tagesprotokoll, das in einer Lage
 * ohne Strom und Netz den Überblick hält: Was war, wann, bei welchem
 * Wetter. Der Text ist frei; die Wetterangabe kommt aus einer festen
 * Auswahl, damit sich die Einträge später vergleichen lassen.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "logbuch.txt"
enum { F_ZEIT, F_WETTER, F_TEMP, F_TEXT };

static const char *WETTER[] = {
    "Sonnig", "Heiter", "Bewölkt", "Bedeckt", "Regen", "Schauer", "Gewitter",
    "Schnee", "Nebel", "Sturm", "Frost"
};
#define N_WETTER (int)(sizeof WETTER / sizeof WETTER[0])

static const char *SPRACHE[][2] = {
    {"Logbuch", "Logbook"}, {"Logbuch: %d Einträge", "Logbook: %d entries"},
    {"Sonnig", "Sunny"}, {"Heiter", "Fair"}, {"Bewölkt", "Cloudy"}, {"Bedeckt", "Overcast"},
    {"Regen", "Rain"}, {"Schauer", "Showers"}, {"Gewitter", "Thunderstorm"}, {"Schnee", "Snow"},
    {"Nebel", "Fog"}, {"Sturm", "Storm"}, {"Frost", "Frost"},
    {"Wetter", "Weather"}, {"Temperatur in Grad", "Temperature in degrees"},
    {"Was war heute? Vorkommnisse, Vorräte, Beobachtungen", "What happened today? Events, supplies, observations"},
    {"Eintrag ändern", "Edit entry"}, {"Diesen Eintrag löschen?", "Delete this entry?"},
    {"Eintrag", "Entry"}, {"%s, %s°", "%s, %s°"},
};

static Liste *alle;
static int erste = 0, gewaehlt = -1, ansicht = 0;
static char neu_wetter[32], neu_temp[16];

static void zeichne(void);

static const char *zeile_nr(int i) { return alle->zeile[alle->anzahl - 1 - i]; }
static int index_nr(int i)         { return alle->anzahl - 1 - i; }

static void speichern(void)
{
    if (!liste_speichern(alle, DATEI)) ui_hinweis("Die Datei ließ sich nicht schreiben.");
}

static void text_fertig(char *text)
{
    char z[32], zeile[MAX_LAENGE], sauber[MAX_LAENGE];
    char *p;
    snprintf(sauber, sizeof sauber, "%s", text ? text : "");
    kuerzen(sauber);
    while ((p = strchr(sauber, '\t'))) *p = ' ';
    if (gewaehlt >= 0 && ansicht == 1) {
        snprintf(zeile, sizeof zeile, "%s", alle->zeile[gewaehlt]);
        feld_setzen(zeile, F_TEXT, sauber, sizeof zeile);
        liste_setzen(alle, gewaehlt, zeile);
    } else {
        jetzt(z, sizeof z);
        snprintf(zeile, sizeof zeile, "%s\t%s\t%s\t%s", z, neu_wetter, neu_temp, sauber);
        liste_anhaengen(alle, zeile);
        erste = 0;
    }
    speichern();
    ansicht = 0; gewaehlt = -1;
    zeichne();
}

static void temp_fertig(char *text)
{
    snprintf(neu_temp, sizeof neu_temp, "%s", text ? text : "");
    kuerzen(neu_temp);
    ui_eingabe("Was war heute? Vorkommnisse, Vorräte, Beobachtungen", "", text_fertig);
}

static void wetter_gewaehlt(int i)
{
    if (i < 0) { zeichne(); return; }
    snprintf(neu_wetter, sizeof neu_wetter, "%s", WETTER[i]);
    ui_zahl("Temperatur in Grad", "", temp_fertig);
}

static void k_neu(void)     { gewaehlt = -1; ansicht = 0; ui_wahl("Wetter", WETTER, N_WETTER, wetter_gewaehlt); }
static void k_aendern(void)
{
    char t[MAX_LAENGE];
    if (gewaehlt < 0) return;
    feld(alle->zeile[gewaehlt], F_TEXT, t, sizeof t);
    ui_eingabe("Eintrag ändern", t, text_fertig);
}

static void loeschen_wirklich(void)
{
    if (gewaehlt < 0) return;
    liste_loeschen(alle, gewaehlt);
    speichern();
    ansicht = 0; gewaehlt = -1;
    zeichne();
}

static void k_loeschen(void) { ui_frage("Diesen Eintrag löschen?", loeschen_wirklich); }
static void k_liste(void)    { ansicht = 0; gewaehlt = -1; zeichne(); }
static void k_zurueck(void)  { int p = ui_zeilen_je_seite(); erste -= p; if (erste < 0) erste = 0; zeichne(); }
static void k_weiter(void)   { int p = ui_zeilen_je_seite(); if (erste + p < alle->anzahl) erste += p; zeichne(); }

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_liste[4] = { { "Zurück", k_ende }, { "Neu", k_neu }, { "<", k_zurueck }, { ">", k_weiter } };
static Knopf knoepfe_einzeln[3] = { { "Zurück", k_liste }, { "Ändern", k_aendern }, { "Löschen", k_loeschen } };

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    const char *z = zeile_nr(i);
    char zeit[32], w[32], t[16], text[MAX_LAENGE], links[MAX_LAENGE + 64], rechts[64];
    int sp = ui_spalte_rechts();
    feld(z, F_ZEIT, zeit, sizeof zeit); feld(z, F_WETTER, w, sizeof w);
    feld(z, F_TEMP, t, sizeof t); feld(z, F_TEXT, text, sizeof text);
    snprintf(links, sizeof links, "%.5s %.5s  %s", zeit + 5, zeit + 11, text);
    if (t[0]) snprintf(rechts, sizeof rechts, T("%s, %s°"), T(w), t);
    else snprintf(rechts, sizeof rechts, "%s", T(w));
    ui_text(x, y, b - sp - ui_rand(), h, links, ALIGN_LEFT);
    ui_klein(x + b - sp, y, sp, h, rechts, ALIGN_RIGHT);
}

static void einzelansicht(void)
{
    const char *z = alle->zeile[gewaehlt];
    char zeit[32], w[32], t[16], text[MAX_LAENGE], p[96];
    int b = ui_breite(), zh = ui_zeilenhoehe(), y = zh + zh / 3, rand = ui_rand();
    feld(z, F_ZEIT, zeit, sizeof zeit); feld(z, F_WETTER, w, sizeof w);
    feld(z, F_TEMP, t, sizeof t); feld(z, F_TEXT, text, sizeof text);
    ui_seite(zeit, NULL, 0, 0, NULL, knoepfe_einzeln, 3);
    if (t[0]) snprintf(p, sizeof p, T("%s, %s°"), T(w), t); else snprintf(p, sizeof p, "%s", T(w));
    ui_fett(rand, y, b - 2 * rand, zh, p, ALIGN_LEFT); y += zh + zh / 3;
    ui_text(rand, y, b - 2 * rand, ui_hoehe() - y - zh * 2, text, ALIGN_LEFT);
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[96];
    if (ansicht == 1 && gewaehlt >= 0) { einzelansicht(); return; }
    ansicht = 0;
    snprintf(titel, sizeof titel, T("Logbuch: %d Einträge"), alle->anzahl);
    ui_seite(titel, NULL, alle->anzahl, erste, zeile_zeichnen, knoepfe_liste, 4);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k, i;
    k = ui_knopf_bei(x, y, ansicht == 1 ? 3 : 4);
    if (k >= 0) { (ansicht == 1 ? knoepfe_einzeln : knoepfe_liste)[k].tun(); return 1; }
    if (ansicht == 0) {
        i = ui_zeile_bei(y, erste, alle->anzahl);
        if (i >= 0) { gewaehlt = index_nr(i); ansicht = 1; zeichne(); return 1; }
    }
    return 0;
}

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        alle = liste_neu();
        liste_laden(alle, DATEI);
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (ansicht == 0 && p1 == IV_KEY_PREV) { k_zurueck(); return 1; }
        if (ansicht == 0 && p1 == IV_KEY_NEXT) { k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) { if (ansicht) { k_liste(); return 1; } CloseApp(); }
        return 0;
    case EVT_EXIT: liste_frei(alle); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

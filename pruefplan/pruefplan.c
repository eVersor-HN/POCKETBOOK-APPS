/* Prüfplan - Ausrüstung mit Prüfintervall.
 *
 * Batterien, Wasservorrat, Feuerlöscher, Verbandkasten: Alles, was in
 * Abständen nachgesehen werden muss. Je Posten ein Intervall in Tagen und
 * das Datum der letzten Prüfung; die Liste steht nach Fälligkeit sortiert,
 * Überfälliges fett und oben.
 *
 * Datei /mnt/ext1/Daten/pruefplan.txt:  Name  Intervall  Zuletzt  Notiz
 *
 * Beim ersten Start wird ein Grundstock angelegt, der sich beliebig ändern
 * lässt. Ein Posten ohne Datum gilt als sofort fällig.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "pruefplan.txt"
enum { F_NAME, F_INTERVALL, F_ZULETZT, F_NOTIZ };

static const char *SPRACHE[][2] = {
    {"Prüfplan", "Inspection plan"}, {"Prüfplan: %d fällig", "Inspection plan: %d due"},
    {"Geprüft", "Checked"}, {"Was wird geprüft?", "What is inspected?"},
    {"Alle wie viele Tage? (leer = 90)", "Every how many days? (empty = 90)"}, {"Zuletzt geprüft (JJJJ-MM-TT)", "Last checked (YYYY-MM-DD)"},
    {"Notiz (was genau tun)", "Note (what exactly to do)"},
    {"Diesen Posten löschen?", "Delete this item?"}, {"noch nie", "never"},
    {"fällig seit %d Tagen", "due for %d days"}, {"in %d Tagen", "in %d days"},
    {"Alle %d Tage", "Every %d days"}, {"Zuletzt: %s", "Last: %s"},
    {"Heute als geprüft eintragen?", "Mark as checked today?"},
    /* Grundstock */
    {"Batterien und Akkus", "Batteries and rechargeables"},
    {"Ladestand prüfen, Akkus nachladen, Vorrat zählen", "Check charge, recharge, count spares"},
    {"Wasservorrat", "Water supply"},
    {"Flaschen tauschen, Kanister spülen, Menge je Person prüfen", "Rotate bottles, rinse canisters, check amount per person"},
    {"Feuerlöscher", "Fire extinguisher"},
    {"Prüfplakette, Druckanzeige, Zugänglichkeit", "Inspection tag, pressure gauge, accessibility"},
    {"Rauchmelder", "Smoke detectors"}, {"Prüftaste drücken", "Press test button"},
    {"Verbandkasten", "First-aid kit"},
    {"Ablaufdaten, Vollständigkeit, sterile Verpackungen", "Expiry dates, completeness, sterile packaging"},
    {"Taschenlampen", "Flashlights"}, {"Einschalten, Batterien, Ersatzlampe", "Switch on, batteries, spare bulb"},
    {"Notgepäck", "Go bag"}, {"Inhalt durchgehen, Kleidung nach Jahreszeit, Dokumentenkopien", "Go through contents, clothes for the season, document copies"},
    {"Dokumente", "Documents"}, {"Kopien aktuell? Ausweise gültig?", "Copies current? IDs valid?"},
    {"Hausapotheke", "Medicine cabinet"}, {"Ablaufdaten, Bestand der Dauermedikamente", "Expiry dates, stock of regular medicines"},
    {"Fahrzeug", "Vehicle"}, {"Tank, Reifendruck, Warndreieck, Verbandkasten, Decke", "Fuel, tyre pressure, warning triangle, first-aid kit, blanket"},
    {"Gaskocher und Kartuschen", "Camping stove and cartridges"}, {"Zündung testen, Kartuschen zählen", "Test ignition, count cartridges"},
    {"Lebensmittelvorrat", "Food supply"}, {"Ablaufdaten in der Vorrat-App durchsehen", "Review expiry dates in the Stock app"},
};

static Liste *alle;
static int sicht[MAX_ZEILEN], sicht_n = 0;
static int erste = 0, gewaehlt = -1, ansicht = 0;
static char entwurf[MAX_LAENGE];
static int neu_angelegt = 0;

static const char *FELDER[] = {
    "Was wird geprüft?", "#Alle wie viele Tage? (leer = 90)", "Zuletzt geprüft (JJJJ-MM-TT)", "Notiz (was genau tun)"
};

static void zeichne(void);

/* Tage bis zur nächsten Prüfung; negativ = überfällig */
static int rest(const char *z)
{
    char iv[16], zu[32], naechste[32];
    feld(z, F_INTERVALL, iv, sizeof iv);
    feld(z, F_ZULETZT, zu, sizeof zu);
    if (!zu[0] || !datum_gueltig(zu)) return -99999;
    datum_plus(zu, atoi(iv), naechste, sizeof naechste);
    return tage_bis(naechste);
}

static int vergleich(const void *a, const void *b)
{
    return rest(alle->zeile[*(const int *)a]) - rest(alle->zeile[*(const int *)b]);
}

static void sicht_bauen(void)
{
    int i;
    sicht_n = 0;
    for (i = 0; i < alle->anzahl; i++) sicht[sicht_n++] = i;
    if (sicht_n > 1) qsort(sicht, sicht_n, sizeof(int), vergleich);
    if (erste >= sicht_n) erste = 0;
}

static void speichern(void)
{
    if (!liste_speichern(alle, DATEI)) ui_hinweis("Die Datei ließ sich nicht schreiben.");
    sicht_bauen();
}

static void grundstock(void)
{
    static const char *G[][3] = {
        {"Batterien und Akkus", "180", "Ladestand prüfen, Akkus nachladen, Vorrat zählen"},
        {"Wasservorrat", "180", "Flaschen tauschen, Kanister spülen, Menge je Person prüfen"},
        {"Feuerlöscher", "365", "Prüfplakette, Druckanzeige, Zugänglichkeit"},
        {"Rauchmelder", "30", "Prüftaste drücken"},
        {"Verbandkasten", "365", "Ablaufdaten, Vollständigkeit, sterile Verpackungen"},
        {"Taschenlampen", "90", "Einschalten, Batterien, Ersatzlampe"},
        {"Notgepäck", "180", "Inhalt durchgehen, Kleidung nach Jahreszeit, Dokumentenkopien"},
        {"Dokumente", "365", "Kopien aktuell? Ausweise gültig?"},
        {"Hausapotheke", "90", "Ablaufdaten, Bestand der Dauermedikamente"},
        {"Fahrzeug", "30", "Tank, Reifendruck, Warndreieck, Verbandkasten, Decke"},
        {"Gaskocher und Kartuschen", "365", "Zündung testen, Kartuschen zählen"},
        {"Lebensmittelvorrat", "90", "Ablaufdaten in der Vorrat-App durchsehen"},
    };
    char zeile[MAX_LAENGE];
    int i;
    for (i = 0; i < (int)(sizeof G / sizeof G[0]); i++) {
        snprintf(zeile, sizeof zeile, "%s\t%s\t\t%s", T(G[i][0]), G[i][1], T(G[i][2]));
        liste_anhaengen(alle, zeile);
    }
    liste_speichern(alle, DATEI);
}

/* ---------- Eingabe ---------- */

static void formular_fertig(void)
{
    char name[MAX_LAENGE], iv[16], zu[32];
    feld(entwurf, F_NAME, name, sizeof name);
    if (!name[0]) { ui_hinweis("Ohne Namen wird nichts gespeichert."); zeichne(); return; }
    feld(entwurf, F_INTERVALL, iv, sizeof iv);
    if (atoi(iv) < 1) feld_setzen(entwurf, F_INTERVALL, "90", sizeof entwurf);
    feld(entwurf, F_ZULETZT, zu, sizeof zu);
    if (zu[0] && !datum_gueltig(zu)) feld_setzen(entwurf, F_ZULETZT, "", sizeof entwurf);
    if (neu_angelegt) liste_anhaengen(alle, entwurf);
    else if (gewaehlt >= 0) liste_setzen(alle, gewaehlt, entwurf);
    neu_angelegt = 0;
    speichern();
    ansicht = 0; gewaehlt = -1;
    zeichne();
}

static void k_neu(void)
{
    neu_angelegt = 1;
    entwurf[0] = 0;
    ui_formular(FELDER, 4, entwurf, sizeof entwurf, formular_fertig);
}

static void k_aendern(void)
{
    if (gewaehlt < 0) return;
    neu_angelegt = 0;
    snprintf(entwurf, sizeof entwurf, "%s", alle->zeile[gewaehlt]);
    ui_formular(FELDER, 4, entwurf, sizeof entwurf, formular_fertig);
}

static void geprueft_wirklich(void)
{
    char zeile[MAX_LAENGE], h[32];
    if (gewaehlt < 0) return;
    heute(h, sizeof h);
    snprintf(zeile, sizeof zeile, "%s", alle->zeile[gewaehlt]);
    feld_setzen(zeile, F_ZULETZT, h, sizeof zeile);
    liste_setzen(alle, gewaehlt, zeile);
    speichern();
    ansicht = 0; gewaehlt = -1;
    zeichne();
}

static void k_geprueft(void) { ui_frage("Heute als geprüft eintragen?", geprueft_wirklich); }

static void loeschen_wirklich(void)
{
    if (gewaehlt < 0) return;
    liste_loeschen(alle, gewaehlt);
    speichern();
    ansicht = 0; gewaehlt = -1;
    zeichne();
}

static void k_loeschen(void) { ui_frage("Diesen Posten löschen?", loeschen_wirklich); }
static void k_liste(void)    { ansicht = 0; gewaehlt = -1; zeichne(); }
static void k_zurueck(void)  { int p = ui_zeilen_je_seite(); erste -= p; if (erste < 0) erste = 0; zeichne(); }
static void k_weiter(void)   { int p = ui_zeilen_je_seite(); if (erste + p < sicht_n) erste += p; zeichne(); }

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_liste[4] = { { "Zurück", k_ende }, { "Neu", k_neu }, { "<", k_zurueck }, { ">", k_weiter } };
static Knopf knoepfe_einzeln[4] = {
    { "Zurück", k_liste }, { "Geprüft", k_geprueft }, { "Ändern", k_aendern }, { "Löschen", k_loeschen }
};

/* ---------- Zeichnen ---------- */

static void rest_text(int r, char *aus, int n)
{
    if (r == -99999) snprintf(aus, n, "%s", T("noch nie"));
    else if (r < 0) snprintf(aus, n, T("fällig seit %d Tagen"), -r);
    else if (r == 0) snprintf(aus, n, "%s", T("heute"));
    else snprintf(aus, n, T("in %d Tagen"), r);
}

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    const char *z = alle->zeile[sicht[i]];
    char name[MAX_LAENGE], rechts[64];
    int r = rest(z), sp = ui_spalte_rechts();
    feld(z, F_NAME, name, sizeof name);
    rest_text(r, rechts, sizeof rechts);
    if (r <= 0) { ui_fett(x, y, b - sp - ui_rand(), h, name, ALIGN_LEFT); ui_fett(x + b - sp, y, sp, h, rechts, ALIGN_RIGHT); }
    else { ui_text(x, y, b - sp - ui_rand(), h, name, ALIGN_LEFT); ui_klein(x + b - sp, y, sp, h, rechts, ALIGN_RIGHT); }
}

static void einzelansicht(void)
{
    const char *z = alle->zeile[gewaehlt];
    char name[MAX_LAENGE], iv[16], zu[32], notiz[MAX_LAENGE], p[128];
    int b = ui_breite(), zh = ui_zeilenhoehe(), y = zh + zh / 3, rand = ui_rand();
    feld(z, F_NAME, name, sizeof name); feld(z, F_INTERVALL, iv, sizeof iv);
    feld(z, F_ZULETZT, zu, sizeof zu); feld(z, F_NOTIZ, notiz, sizeof notiz);
    ui_seite(name, NULL, 0, 0, NULL, knoepfe_einzeln, 4);
    rest_text(rest(z), p, sizeof p);
    ui_fett(rand, y, b - 2 * rand, zh, p, ALIGN_LEFT); y += zh;
    snprintf(p, sizeof p, T("Alle %d Tage"), atoi(iv));
    ui_klein(rand, y, b - 2 * rand, zh, p, ALIGN_LEFT); y += zh;
    snprintf(p, sizeof p, T("Zuletzt: %s"), zu[0] ? zu : T("noch nie"));
    ui_klein(rand, y, b - 2 * rand, zh, p, ALIGN_LEFT); y += zh + zh / 2;
    ui_text(rand, y, b - 2 * rand, zh * 4, notiz, ALIGN_LEFT);
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[96];
    int i, n = 0;
    if (ansicht == 1 && gewaehlt >= 0) { einzelansicht(); return; }
    ansicht = 0;
    for (i = 0; i < alle->anzahl; i++) if (rest(alle->zeile[i]) <= 0) n++;
    snprintf(titel, sizeof titel, T("Prüfplan: %d fällig"), n);
    ui_seite(titel, NULL, sicht_n, erste, zeile_zeichnen, knoepfe_liste, 4);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k, i;
    if (ansicht == 1) { k = ui_knopf_bei(x, y, 4); if (k >= 0) { knoepfe_einzeln[k].tun(); return 1; } return 0; }
    k = ui_knopf_bei(x, y, 4);
    if (k >= 0) { knoepfe_liste[k].tun(); return 1; }
    i = ui_zeile_bei(y, erste, sicht_n);
    if (i >= 0) { gewaehlt = sicht[i]; ansicht = 1; zeichne(); return 1; }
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
        if (liste_laden(alle, DATEI) == 0) grundstock();
        sicht_bauen();
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (ansicht == 0 && p1 == IV_KEY_PREV) { k_zurueck(); return 1; }
        if (ansicht == 0 && p1 == IV_KEY_NEXT) { k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) { if (ansicht == 1) { k_liste(); return 1; } CloseApp(); }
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

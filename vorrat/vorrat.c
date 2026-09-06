/* Vorrat - Vorratsverwaltung fuer das PocketBook.
 *
 * Speichert unter /mnt/ext1/Daten/vorrat.txt: je Zeile ein Posten, Felder
 * durch Tabulator getrennt: Ware, Menge, Einheit, Haltbar bis, Ort.
 * Das Datum steht als JJJJ-MM-TT, damit es sich sortieren laesst.
 *
 * Die Liste ist nach Ablaufdatum sortiert: Was zuerst weg muss, steht oben.
 * Abgelaufenes wird mit einem Ausrufezeichen und fett angezeigt, bald
 * Ablaufendes mit der Zahl der verbleibenden Tage.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "vorrat.txt"
#define FELDER 5
static const char *FELDNAME[FELDER] = { "Ware", "Menge", "Einheit", "Haltbar bis (JJJJ-MM-TT)", "Ort" };

static Liste *alle;
static Liste *sicht;
static int    zeiger[MAX_ZEILEN];
static char   suche[128] = "";
static int    erste = 0;
static int    gewaehlt = -1;
static int    ansicht = 0;      /* 0 Liste, 1 Einzelansicht */
static int    schritt = -1;
static char   entwurf[MAX_LAENGE];
static int    neu_angelegt = 0;
static int    nur_bald = 0;     /* nur zeigen, was bald ablaeuft */

static void zeichne(void);

/* ---------- Datum ---------- */

static int vergleich_datum(const void *a, const void *b)
{
    char da[32], db[32];
    const char *za = *(const char **)a, *zb = *(const char **)b;
    feld(za, 3, da, sizeof(da));
    feld(zb, 3, db, sizeof(db));
    return tage_bis(da) - tage_bis(db);
}

static void sortieren(void)
{
    if (alle->anzahl > 1)
        qsort(alle->zeile, alle->anzahl, sizeof(char *), vergleich_datum);
}

/* ---------- Daten ---------- */

static void sicht_bauen(void)
{
    int i;
    char datum[32];
    for (i = 0; i < sicht->anzahl; i++) free(sicht->zeile[i]);
    sicht->anzahl = 0;
    for (i = 0; i < alle->anzahl; i++) {
        if (suche[0] && !enthaelt(alle->zeile[i], suche)) continue;
        if (nur_bald) {
            feld(alle->zeile[i], 3, datum, sizeof(datum));
            if (tage_bis(datum) > 30) continue;
        }
        zeiger[sicht->anzahl] = i;
        liste_anhaengen(sicht, alle->zeile[i]);
    }
    if (erste >= sicht->anzahl) erste = 0;
}

static void speichern(void)
{
    sortieren();
    if (!liste_speichern(alle, DATEI))
        ui_hinweis("Der Vorrat ließ sich nicht schreiben.");
    sicht_bauen();
}

/* ---------- Bearbeiten ---------- */

static void schritt_weiter(char *text);

static void frage_feld(void)
{
    char titel[80], wert[MAX_LAENGE];
    if (schritt < 0 || schritt >= FELDER) return;
    snprintf(titel, sizeof(titel), "%s", T(FELDNAME[schritt]));
    feld(entwurf, schritt, wert, sizeof(wert));
    /* Beim Datum das heutige Jahr vorschlagen, das spart Tippen */
    if (schritt == 3 && !wert[0]) {
        char heute_s[32];
        heute(heute_s, sizeof(heute_s));
        snprintf(wert, sizeof(wert), "%.4s-", heute_s);
    }
    ui_eingabe(titel, wert, schritt_weiter);
}

static void schritt_weiter(char *text)
{
    char sauber[MAX_LAENGE];
    char *p;
    snprintf(sauber, sizeof(sauber), "%s", text ? text : "");
    kuerzen(sauber);
    while ((p = strchr(sauber, '\t'))) *p = ' ';
    feld_setzen(entwurf, schritt, sauber, sizeof(entwurf));
    schritt++;
    if (schritt < FELDER) { frage_feld(); return; }

    schritt = -1;
    { char ware[MAX_LAENGE]; feld(entwurf, 0, ware, sizeof(ware));
      if (!ware[0]) { ui_hinweis("Ohne Ware wird nichts gespeichert."); zeichne(); return; } }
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
    if (neu) snprintf(entwurf, sizeof(entwurf), "\t\t\t\t");
    else snprintf(entwurf, sizeof(entwurf), "%s", alle->zeile[gewaehlt]);
    schritt = 0;
    frage_feld();
}

static void verbraucht_wirklich(void)
{
    Liste *e;
    char ware[MAX_LAENGE], z[MAX_LAENGE];
    if (gewaehlt < 0) return;
    feld(alle->zeile[gewaehlt], 0, ware, sizeof ware);
    liste_loeschen(alle, gewaehlt);
    speichern();
    /* Was aufgebraucht ist, fehlt beim naechsten Einkauf */
    e = liste_neu();
    liste_laden(e, "einkauf.txt");
    snprintf(z, sizeof z, "-\t\t%s", ware);
    liste_anhaengen(e, z);
    liste_speichern(e, "einkauf.txt");
    liste_frei(e);
    ui_hinweis("Auf die Einkaufsliste gesetzt.");
    gewaehlt = -1;
    ansicht = 0;
    zeichne();
}

/* ---------- Knoepfe ---------- */

static void k_neu(void)        { bearbeiten_start(1); }
static void k_aendern(void)    { bearbeiten_start(0); }
static void k_verbraucht(void) { ui_frage("Diesen Posten aus dem Vorrat nehmen?", verbraucht_wirklich); }
static void k_liste(void)      { ansicht = 0; gewaehlt = -1; zeichne(); }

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

static void k_bald(void)
{
    nur_bald = !nur_bald;
    erste = 0;
    sicht_bauen();
    zeichne();
}

static void k_weiter(void)
{
    int p = ui_zeilen_je_seite();
    if (erste + p < sicht->anzahl) erste += p;
    else erste = 0;                 /* am Ende wieder von vorn */
    zeichne();
}

static void k_zurueck(void)
{
    int p = ui_zeilen_je_seite();
    erste -= p; if (erste < 0) erste = 0;
    zeichne();
}

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_liste[5] = {
    { "Zurück", k_ende }, { "Neu", k_neu }, { "Suchen", k_suchen }, { "Bald", k_bald }, { ">", k_weiter }
};
static Knopf knoepfe_einzeln[3] = {
    { "Zurück", k_liste }, { "Ändern", k_aendern }, { "Verbraucht", k_verbraucht }
};

/* ---------- Zeichnen ---------- */

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    char ware[MAX_LAENGE], menge[64], einheit[64], datum[32], rechts[128];
    int tage;
    feld(sicht->zeile[i], 0, ware, sizeof(ware));
    feld(sicht->zeile[i], 1, menge, sizeof(menge));
    feld(sicht->zeile[i], 2, einheit, sizeof(einheit));
    feld(sicht->zeile[i], 3, datum, sizeof(datum));
    tage = tage_bis(datum);

    if (tage < 0)            snprintf(rechts, sizeof(rechts), "%s", T("! abgelaufen"));
    else if (tage <= 30)     snprintf(rechts, sizeof(rechts), T("noch %d Tage"), tage);
    else if (tage < 99999)   snprintf(rechts, sizeof(rechts), "%s", datum);
    else                     rechts[0] = 0;

    {
        char links[MAX_LAENGE];
        if (menge[0]) snprintf(links, sizeof(links), "%s %s  %s", menge, einheit, ware);
        else snprintf(links, sizeof(links), "%s", ware);
        if (tage < 0) ui_fett(x, y, b - ui_spalte_rechts() - ui_rand(), h, links, ALIGN_LEFT);
        else ui_text(x, y, b - ui_spalte_rechts() - ui_rand(), h, links, ALIGN_LEFT);
    }
    if (tage <= 30) ui_fett(x + b - ui_spalte_rechts(), y, ui_spalte_rechts(), h, rechts, ALIGN_RIGHT);
    else ui_klein(x + b - ui_spalte_rechts(), y, ui_spalte_rechts(), h, rechts, ALIGN_RIGHT);
}

static void einzelansicht(void)
{
    int b = ui_breite(), z = ui_zeilenhoehe(), y, i;
    char wert[MAX_LAENGE], ware[MAX_LAENGE], datum[32];
    feld(alle->zeile[gewaehlt], 0, ware, sizeof(ware));
    ui_seite(ware, NULL, 0, 0, NULL, knoepfe_einzeln, 3);
    y = z + z / 2;
    for (i = 0; i < FELDER; i++) {
        feld(alle->zeile[gewaehlt], i, wert, sizeof(wert));
        ui_klein(ui_rand(), y, b - 2 * ui_rand(), z * 2 / 3, T(FELDNAME[i]), ALIGN_LEFT);
        ui_text(ui_rand(), y + z * 2 / 3, b - 2 * ui_rand(), z, wert[0] ? wert : "-", ALIGN_LEFT);
        y += z * 3 / 2;
    }
    feld(alle->zeile[gewaehlt], 3, datum, sizeof(datum));
    {
        int tage = tage_bis(datum);
        char hinweis[128];
        if (tage < 0) snprintf(hinweis, sizeof(hinweis), T("Seit %d Tagen abgelaufen. Prüfen: Aussehen, Geruch, Deckel."), -tage);
        else if (tage < 99999) snprintf(hinweis, sizeof(hinweis), T("Noch %d Tage haltbar."), tage);
        else snprintf(hinweis, sizeof(hinweis), "%s", T("Kein Ablaufdatum eingetragen."));
        ui_klein(ui_rand(), y + 10, b - 2 * ui_rand(), z, hinweis, ALIGN_LEFT);
    }
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[160];
    int abgelaufen = 0, bald = 0, i;
    char datum[32];
    if (ansicht == 1 && gewaehlt >= 0) { einzelansicht(); return; }
    for (i = 0; i < alle->anzahl; i++) {
        feld(alle->zeile[i], 3, datum, sizeof(datum));
        int t = tage_bis(datum);
        if (t < 0) abgelaufen++;
        else if (t <= 30) bald++;
    }
    if (suche[0])
        snprintf(titel, sizeof(titel), T("Vorrat: %s"), suche);
    else if (nur_bald)
        snprintf(titel, sizeof(titel), T("Bald fällig: %d"), sicht->anzahl);
    else
        snprintf(titel, sizeof(titel), T("Vorrat: %d, fällig %d, abgelaufen %d"),
                 alle->anzahl, bald, abgelaufen);
    knoepfe_liste[2].beschriftung = suche[0] ? "Alle" : "Suchen";
    knoepfe_liste[3].beschriftung = "Bald";
    ui_seite(titel, sicht->zeile, sicht->anzahl, erste, zeile_zeichnen, knoepfe_liste, 5);
    ui_zeigen();
}

/* ---------- Ereignisse ---------- */

static int tippen(int x, int y)
{
    int k, i;
    int n = (ansicht == 1) ? 3 : 5;
    Knopf *satz = (ansicht == 1) ? knoepfe_einzeln : knoepfe_liste;
    k = ui_knopf_bei(x, y, n);
    if (k >= 0 && k < n) { satz[k].tun(); return 1; }
    if (ansicht == 0) {
        i = ui_zeile_bei(y, erste, sicht->anzahl);
        if (i >= 0) { gewaehlt = zeiger[i]; ansicht = 1; zeichne(); return 1; }
    }
    return 0;
}


/* Englische Fassung der Beschriftungen; siehe sprache.h */
static const char *SPRACHE[][2] = {
    {"Ware", "Item"},
    {"Menge", "Amount"},
    {"Einheit", "Unit"},
    {"Haltbar bis (JJJJ-MM-TT)", "Best before (YYYY-MM-DD)"},
    {"Ort", "Place"},
    {"Der Vorrat ließ sich nicht schreiben.", "The stock could not be written."},
    {"Ohne Ware wird nichts gespeichert.", "Nothing is saved without an item."},
    {"Diesen Posten aus dem Vorrat nehmen?", "Remove this item from stock?"},
    {"Suchen nach", "Search for"},
    {"Bald fällig", "Due soon"},
    {"Verbraucht", "Used up"},
    {"! abgelaufen", "! expired"},
    {"Seit %d Tagen abgelaufen. Prüfen: Aussehen, Geruch, Deckel.", "Expired %d days ago. Check: look, smell, lid."},
    {"Noch %d Tage haltbar.", "%d days left."},
    {"Kein Ablaufdatum eingetragen.", "No expiry date entered."},
    {"Vorrat: %s", "Stock: %s"},
    {"Bald fällig: %d", "Due soon: %d"},
    {"Vorrat: %d, fällig %d, abgelaufen %d", "Stock: %d, due %d, expired %d"},
    {"Alle", "All"}, {"Bald", "Soon"}, {"Auf die Einkaufsliste gesetzt.", "Added to the shopping list."},
    {"Alle zeigen", "Show all"} /* nicht mehr als Knopf */,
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
        liste_laden(alle, DATEI);
        sortieren();
        sicht_bauen();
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

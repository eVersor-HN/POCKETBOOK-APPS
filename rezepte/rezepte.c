/* Rezepte - Rezeptkasten mit der Frage »Was kann ich mit dem Vorrat kochen?«
 *
 * Datei /mnt/ext1/Daten/rezepte.txt:  Name  Zutaten  Zubereitung  Personen
 * Zutaten sind durch Komma getrennt, jede mit Menge davor, etwa
 * »250 g Linsen, 1 Zwiebel, 2 Karotten«. Zum Vergleich mit dem Vorrat
 * zählt nur das Wort, nicht die Menge: Ein Rezept gilt als kochbar, wenn zu
 * jeder Zutat eine Ware im Vorrat (vorrat.txt) passt, deren Name im
 * Zutatentext vorkommt oder umgekehrt.
 *
 * Fehlende Zutaten lassen sich mit einem Tipp auf die Einkaufsliste
 * (einkauf.txt) setzen. Eine Startsammlung von Vorratsrezepten liegt bei.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI   "rezepte.txt"
#define VORRAT  "vorrat.txt"
#define EINKAUF "einkauf.txt"
enum { F_NAME, F_ZUTATEN, F_ZUBEREITUNG, F_PERSONEN };

static const char *SPRACHE[][2] = {
    {"Rezepte", "Recipes"}, {"Rezepte: %d", "Recipes: %d"}, {"Kochbar", "Cookable"}, {"Alle", "All"},
    {"Kochbar mit dem Vorrat: %d von %d", "Cookable from stock: %d of %d"},
    {"fehlt: %d", "missing: %d"}, {"alles da", "all in stock"},
    {"Name des Gerichts", "Name of the dish"},
    {"Zutaten, mit Komma getrennt (250 g Linsen, 1 Zwiebel)", "Ingredients, comma-separated (250 g lentils, 1 onion)"},
    {"Zubereitung", "Preparation"}, {"Für wie viele Personen? (leer = 4)", "For how many people? (empty = 4)"},
    {"Einkaufen", "Shop"}, {"Dieses Rezept löschen?", "Delete this recipe?"},
    {"%d fehlende Zutaten auf die Einkaufsliste gesetzt.", "%d missing ingredients added to the shopping list."},
    {"Nichts fehlt.", "Nothing is missing."}, {"Für %s Personen", "Serves %s"},
    {"Zutaten", "Ingredients"}, {"Kein Vorrat eingetragen; alles gilt als fehlend.", "No stock entered; everything counts as missing."},
};

static Liste *rezepte, *vorrat;
static int sicht[MAX_ZEILEN], sicht_n = 0, fehlt_n[MAX_ZEILEN];
static int nur_kochbar = 0;
static int erste = 0, gewaehlt = -1, ansicht = 0;
static char entwurf[MAX_LAENGE * 2];
static int neu_angelegt = 0;

static const char *FELDER[] = {
    "Name des Gerichts", "Zutaten, mit Komma getrennt (250 g Linsen, 1 Zwiebel)", "Zubereitung", "#Für wie viele Personen? (leer = 4)"
};

static void zeichne(void);

/* Das Wort einer Zutat ohne Menge: alles nach der letzten Zahl und Einheit.
 * »250 g Linsen« -> »Linsen«, »1 große Zwiebel« -> »große Zwiebel«. */
static void zutat_wort(const char *z, char *aus, int n)
{
    const char *p = z;
    while (*p == ' ') p++;
    while (*p && ((*p >= '0' && *p <= '9') || *p == ',' || *p == '.' || *p == '/' || *p == ' ')) p++;
    /* gängige Einheiten überspringen */
    {
        static const char *E[] = {"kg ", "g ", "ml ", "l ", "EL ", "TL ", "Stück ", "Dose ", "Dosen ", "Bund ", "Prise ", "Becher ", "Päckchen ", "Scheiben ", "Zehen ", "Zehe ",
                                  "cup ", "cups ", "tbsp ", "tsp ", "oz ", "lb ", "can ", "cans ", "pinch ", "cloves ", "clove ", "slices "};
        int i;
        for (i = 0; i < (int)(sizeof E / sizeof E[0]); i++) {
            int l = strlen(E[i]);
            if (strncmp(p, E[i], l) == 0) { p += l; break; }
        }
    }
    snprintf(aus, n, "%s", p);
    kuerzen(aus);
}

static int im_vorrat(const char *wort)
{
    int i;
    char ware[MAX_LAENGE];
    if (!wort[0]) return 1;
    for (i = 0; i < vorrat->anzahl; i++) {
        feld(vorrat->zeile[i], 0, ware, sizeof ware);
        if (ware[0] && (enthaelt(wort, ware) || enthaelt(ware, wort))) return 1;
    }
    return 0;
}

/* Zählt fehlende Zutaten; schreibt sie auf Wunsch in eine Liste */
static int fehlende(int r, Liste *ziel)
{
    char zutaten[MAX_LAENGE], wort[MAX_LAENGE];
    char *p, *rest;
    int n = 0;
    feld(rezepte->zeile[r], F_ZUTATEN, zutaten, sizeof zutaten);
    for (p = strtok_r(zutaten, ",", &rest); p; p = strtok_r(NULL, ",", &rest)) {
        zutat_wort(p, wort, sizeof wort);
        if (!im_vorrat(wort)) {
            n++;
            if (ziel) { char z[MAX_LAENGE]; kuerzen(p); snprintf(z, sizeof z, "-\t\t%s", p); liste_anhaengen(ziel, z); }
        }
    }
    return n;
}

static int vergleich(const void *a, const void *b)
{
    int ia = *(const int *)a, ib = *(const int *)b;
    if (fehlt_n[ia] != fehlt_n[ib]) return fehlt_n[ia] - fehlt_n[ib];
    return strcmp(rezepte->zeile[ia], rezepte->zeile[ib]);
}

static void sicht_bauen(void)
{
    int i;
    sicht_n = 0;
    for (i = 0; i < rezepte->anzahl; i++) {
        fehlt_n[i] = fehlende(i, NULL);
        if (nur_kochbar && fehlt_n[i] > 0) continue;
        sicht[sicht_n++] = i;
    }
    if (sicht_n > 1) qsort(sicht, sicht_n, sizeof(int), vergleich);
    if (erste >= sicht_n) erste = 0;
}

static void speichern(void)
{
    if (!liste_speichern(rezepte, DATEI)) ui_hinweis("Die Datei ließ sich nicht schreiben.");
    sicht_bauen();
}

/* ---------- Eingabe ---------- */

static void formular_fertig(void)
{
    char name[MAX_LAENGE];
    feld(entwurf, F_NAME, name, sizeof name);
    if (!name[0]) { ui_hinweis("Ohne Namen wird nichts gespeichert."); zeichne(); return; }
    { char p[16]; feld(entwurf, F_PERSONEN, p, sizeof p); if (atoi(p) < 1) feld_setzen(entwurf, F_PERSONEN, "4", sizeof entwurf); }
    if (neu_angelegt) liste_anhaengen(rezepte, entwurf); else if (gewaehlt >= 0) liste_setzen(rezepte, gewaehlt, entwurf);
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
    snprintf(entwurf, sizeof entwurf, "%s", rezepte->zeile[gewaehlt]);
    ui_formular(FELDER, 4, entwurf, sizeof entwurf, formular_fertig);
}

static void k_einkaufen(void)
{
    Liste *e;
    int n;
    char t[128];
    if (gewaehlt < 0) return;
    e = liste_neu();
    liste_laden(e, EINKAUF);
    n = fehlende(gewaehlt, e);
    if (n) { liste_speichern(e, EINKAUF); snprintf(t, sizeof t, T("%d fehlende Zutaten auf die Einkaufsliste gesetzt."), n); ui_hinweis(t); }
    else ui_hinweis("Nichts fehlt.");
    liste_frei(e);
}

static void loeschen_wirklich(void)
{
    if (gewaehlt < 0) return;
    liste_loeschen(rezepte, gewaehlt);
    speichern();
    ansicht = 0; gewaehlt = -1;
    zeichne();
}

static void k_loeschen(void) { ui_frage("Dieses Rezept löschen?", loeschen_wirklich); }
static void k_liste(void)    { ansicht = 0; gewaehlt = -1; zeichne(); }
static void k_filter(void)   { nur_kochbar = !nur_kochbar; erste = 0; sicht_bauen(); zeichne(); }
static void k_zurueck(void)  { int p = ui_zeilen_je_seite(); erste -= p; if (erste < 0) erste = 0; zeichne(); }
static void k_weiter(void)   { int p = ui_zeilen_je_seite(); if (erste + p < sicht_n) erste += p; zeichne(); }

static void k_ende(void) { CloseApp(); }
static Knopf kn_liste[5] = { { "Zurück", k_ende }, { "Neu", k_neu }, { "Kochbar", k_filter }, { "<", k_zurueck }, { ">", k_weiter } };
static Knopf kn_einzeln[4] = { { "Zurück", k_liste }, { "Einkaufen", k_einkaufen }, { "Ändern", k_aendern }, { "Löschen", k_loeschen } };

/* ---------- Zeichnen ---------- */

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    int r = sicht[i], sp = ui_spalte_rechts();
    char name[MAX_LAENGE], rechts[48];
    feld(rezepte->zeile[r], F_NAME, name, sizeof name);
    if (fehlt_n[r] == 0) snprintf(rechts, sizeof rechts, "%s", T("alles da"));
    else snprintf(rechts, sizeof rechts, T("fehlt: %d"), fehlt_n[r]);
    if (fehlt_n[r] == 0) ui_fett(x, y, b - sp, h, name, ALIGN_LEFT); else ui_text(x, y, b - sp, h, name, ALIGN_LEFT);
    ui_klein(x + b - sp, y, sp, h, rechts, ALIGN_RIGHT);
}

static void einzelansicht(void)
{
    const char *z = rezepte->zeile[gewaehlt];
    char name[MAX_LAENGE], zutaten[MAX_LAENGE], zub[MAX_LAENGE], pers[16], t[MAX_LAENGE + 64], wort[MAX_LAENGE];
    char *p, *rest;
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), rand = ui_rand(), y = zh + zh / 4, k = 0;
    feld(z, F_NAME, name, sizeof name); feld(z, F_ZUTATEN, zutaten, sizeof zutaten);
    feld(z, F_ZUBEREITUNG, zub, sizeof zub); feld(z, F_PERSONEN, pers, sizeof pers);
    ui_seite(name, NULL, 0, 0, NULL, kn_einzeln, 4);
    if (pers[0]) { snprintf(t, sizeof t, T("Für %s Personen"), pers); ui_klein(rand, y, b - 2 * rand, zh * 2 / 3, t, ALIGN_LEFT); y += zh * 2 / 3; }
    ui_fett(rand, y, b - 2 * rand, zh * 3 / 4, T("Zutaten"), ALIGN_LEFT); y += zh * 3 / 4;
    /* Fehlende Zutaten mit Stern */
    t[0] = 0;
    for (p = strtok_r(zutaten, ",", &rest); p; p = strtok_r(NULL, ",", &rest)) {
        kuerzen(p);
        zutat_wort(p, wort, sizeof wort);
        k += snprintf(t + k, sizeof t - k, "%s%s%s", k ? ", " : "", im_vorrat(wort) ? "" : "* ", p);
        if (k >= (int)sizeof t - 4) break;
    }
    ui_text(rand, y, b - 2 * rand, zh * 3, t, ALIGN_LEFT); y += zh * 3 + zh / 4;
    ui_fett(rand, y, b - 2 * rand, zh * 3 / 4, T("Zubereitung"), ALIGN_LEFT); y += zh * 3 / 4;
    ui_text(rand, y, b - 2 * rand, h - y - zh * 5 / 4 - zh / 4, zub, ALIGN_LEFT);
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[128];
    int i, kochbar = 0;
    if (ansicht == 1 && gewaehlt >= 0) { einzelansicht(); return; }
    ansicht = 0;
    for (i = 0; i < rezepte->anzahl; i++) if (fehlt_n[i] == 0) kochbar++;
    kn_liste[2].beschriftung = nur_kochbar ? "Alle" : "Kochbar";
    if (nur_kochbar) snprintf(titel, sizeof titel, T("Kochbar mit dem Vorrat: %d von %d"), kochbar, rezepte->anzahl);
    else snprintf(titel, sizeof titel, T("Rezepte: %d"), rezepte->anzahl);
    ui_seite(titel, NULL, sicht_n, erste, zeile_zeichnen, kn_liste, 5);
    if (vorrat->anzahl == 0)
        ui_klein(ui_rand(), ui_hoehe() - ui_zeilenhoehe() * 5 / 4 - ui_zeilenhoehe(), ui_breite() - 2 * ui_rand(), ui_zeilenhoehe(),
                 T("Kein Vorrat eingetragen; alles gilt als fehlend."), ALIGN_LEFT);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k, i;
    if (ansicht == 1) { k = ui_knopf_bei(x, y, 4); if (k >= 0) kn_einzeln[k].tun(); return 1; }
    k = ui_knopf_bei(x, y, 5);
    if (k >= 0) { kn_liste[k].tun(); return 1; }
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
        rezepte = liste_neu(); vorrat = liste_neu();
        liste_laden(rezepte, DATEI);
        liste_laden(vorrat, VORRAT);
        sicht_bauen();
        zeichne();
        return 1;
    case EVT_SHOW: liste_laden(vorrat, VORRAT); sicht_bauen(); zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (ansicht == 0 && p1 == IV_KEY_PREV) { k_zurueck(); return 1; }
        if (ansicht == 0 && p1 == IV_KEY_NEXT) { k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) { if (ansicht) { k_liste(); return 1; } CloseApp(); }
        return 0;
    case EVT_EXIT: liste_frei(rezepte); liste_frei(vorrat); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

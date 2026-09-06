/* Aufgaben - Erledigungsliste mit Fälligkeit, Wichtigkeit und Wiederholung.
 *
 * Speichert unter /mnt/ext1/Daten/aufgaben.txt, je Zeile eine Aufgabe:
 *
 *     Text  Fällig  Wichtig  Wiederholung  Erledigt
 *
 * Fällig ist ein Datum JJJJ-MM-TT oder leer. Wichtig ist 1 bis 3.
 * Wiederholung ist eine Zahl von Tagen; eine erledigte Aufgabe mit
 * Wiederholung bleibt offen und rückt um so viele Tage vor. Erledigt ist
 * das Datum, an dem die Aufgabe abgehakt wurde, oder leer.
 *
 * Die offene Liste ist nach Dringlichkeit sortiert: Überfälliges zuerst,
 * dann nach Datum, Aufgaben ohne Datum zuletzt, bei Gleichstand nach
 * Wichtigkeit.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "aufgaben.txt"
enum { F_TEXT, F_FAELLIG, F_WICHTIG, F_WDH, F_ERLEDIGT };

static const char *SPRACHE[][2] = {
    {"Aufgaben", "Tasks"}, {"Offene Aufgaben: %d", "Open tasks: %d"},
    {"Erledigt: %d", "Done: %d"}, {"Erledigte", "Done"}, {"Offene", "Open"},
    {"Erledigt", "Done"}, {"Aufgabe", "Task"},
    {"Fällig am (JJJJ-MM-TT, leer = ohne)", "Due on (YYYY-MM-DD, empty = none)"},
    {"Wichtig 1 bis 3 (leer = 2)", "Importance 1 to 3 (empty = 2)"},
    {"Wiederholen alle ... Tage (leer = nein)", "Repeat every ... days (empty = no)"},
    {"Das Datum war nicht lesbar und wurde weggelassen.", "The date was unreadable and has been dropped."},
    {"Ohne Text wird nichts gespeichert.", "Nothing is saved without a text."},
    {"Diese Aufgabe löschen?", "Delete this task?"},
    {"Fällig: %s", "Due: %s"}, {"Ohne Datum", "No date"}, {"Wichtigkeit: %d", "Importance: %d"},
    {"Wiederholung: alle %d Tage", "Repeat: every %d days"}, {"Keine Wiederholung", "No repeat"},
    {"Erledigt am %s", "Done on %s"}, {"in %d Tagen", "in %d days"},
    {"Offen", "Reopen"},
};

static Liste *alle;
static int sicht[MAX_ZEILEN], sicht_n = 0;
static int zeige_erledigte = 0;
static int erste = 0, gewaehlt = -1, ansicht = 0;   /* 0 Liste, 1 Einzeln */
static char entwurf[MAX_LAENGE];
static int neu_angelegt = 0;

static const char *FELDER[] = {
    "Aufgabe", "Fällig am (JJJJ-MM-TT, leer = ohne)", "#Wichtig 1 bis 3 (leer = 2)",
    "#Wiederholen alle ... Tage (leer = nein)"
};

static void zeichne(void);

/* ---------- Daten ---------- */

static int dringlichkeit(const char *z)
{
    char f[32];
    int t;
    feld(z, F_FAELLIG, f, sizeof f);
    t = tage_bis(f);
    return t;                       /* 99999 ohne Datum, also ganz hinten */
}

static int wichtig(const char *z)
{
    char w[8];
    int n;
    feld(z, F_WICHTIG, w, sizeof w);
    n = atoi(w);
    return n < 1 ? 1 : (n > 3 ? 3 : n);
}

static int vergleich(const void *a, const void *b)
{
    const char *za = alle->zeile[*(const int *)a], *zb = alle->zeile[*(const int *)b];
    int d = dringlichkeit(za) - dringlichkeit(zb);
    if (d) return d;
    return wichtig(zb) - wichtig(za);
}

static void sicht_bauen(void)
{
    int i;
    char e[32];
    sicht_n = 0;
    for (i = 0; i < alle->anzahl; i++) {
        feld(alle->zeile[i], F_ERLEDIGT, e, sizeof e);
        if ((e[0] != 0) == zeige_erledigte) sicht[sicht_n++] = i;
    }
    if (!zeige_erledigte && sicht_n > 1)
        qsort(sicht, sicht_n, sizeof(int), vergleich);
    if (erste >= sicht_n) erste = 0;
}

static void speichern(void)
{
    if (!liste_speichern(alle, DATEI))
        ui_hinweis("Die Datei ließ sich nicht schreiben.");
    sicht_bauen();
}

/* ---------- Eingabe ---------- */

static void formular_fertig(void)
{
    char text[MAX_LAENGE], f[32], w[8], n[8], zeile[MAX_LAENGE];
    feld(entwurf, F_TEXT, text, sizeof text);
    if (!text[0]) { ui_hinweis("Ohne Text wird nichts gespeichert."); zeichne(); return; }
    feld(entwurf, F_FAELLIG, f, sizeof f);
    if (f[0] && !datum_gueltig(f)) {
        ui_hinweis("Das Datum war nicht lesbar und wurde weggelassen.");
        f[0] = 0;
    }
    feld(entwurf, F_WICHTIG, w, sizeof w);
    feld(entwurf, F_WDH, n, sizeof n);
    snprintf(zeile, sizeof zeile, "%s\t%s\t%d\t%d\t", text, f,
             !w[0] ? 2 : (atoi(w) < 1 ? 1 : (atoi(w) > 3 ? 3 : atoi(w))), atoi(n) < 0 ? 0 : atoi(n));
    if (neu_angelegt) liste_anhaengen(alle, zeile);
    else if (gewaehlt >= 0) {
        char e[32];
        feld(alle->zeile[gewaehlt], F_ERLEDIGT, e, sizeof e);
        feld_setzen(zeile, F_ERLEDIGT, e, sizeof zeile);
        liste_setzen(alle, gewaehlt, zeile);
    }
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

static void k_erledigt(void)
{
    char zeile[MAX_LAENGE], f[32], n[8], e[32], h[32];
    if (gewaehlt < 0) return;
    snprintf(zeile, sizeof zeile, "%s", alle->zeile[gewaehlt]);
    feld(zeile, F_ERLEDIGT, e, sizeof e);
    heute(h, sizeof h);
    if (e[0]) {
        /* wieder öffnen */
        feld_setzen(zeile, F_ERLEDIGT, "", sizeof zeile);
    } else {
        feld(zeile, F_WDH, n, sizeof n);
        feld(zeile, F_FAELLIG, f, sizeof f);
        if (atoi(n) > 0) {
            char neu[32];
            datum_plus(f[0] ? f : h, atoi(n), neu, sizeof neu);
            /* Liegt das neue Datum noch in der Vergangenheit, von heute aus rechnen */
            if (tage_bis(neu) < 0) datum_plus(h, atoi(n), neu, sizeof neu);
            feld_setzen(zeile, F_FAELLIG, neu, sizeof zeile);
        } else {
            feld_setzen(zeile, F_ERLEDIGT, h, sizeof zeile);
        }
    }
    liste_setzen(alle, gewaehlt, zeile);
    speichern();
    ansicht = 0; gewaehlt = -1;
    zeichne();
}

static void loeschen_wirklich(void)
{
    if (gewaehlt < 0) return;
    liste_loeschen(alle, gewaehlt);
    speichern();
    ansicht = 0; gewaehlt = -1;
    zeichne();
}

static void k_loeschen(void) { ui_frage("Diese Aufgabe löschen?", loeschen_wirklich); }
static void k_liste(void)    { ansicht = 0; gewaehlt = -1; zeichne(); }
static void k_wechsel(void)  { zeige_erledigte = !zeige_erledigte; erste = 0; sicht_bauen(); zeichne(); }

static void k_zurueck(void)
{
    int p = ui_zeilen_je_seite();
    erste -= p; if (erste < 0) erste = 0;
    zeichne();
}

static void k_weiter(void)
{
    int p = ui_zeilen_je_seite();
    if (erste + p < sicht_n) erste += p;
    zeichne();
}

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_liste[5] = {
    { "Zurück", k_ende }, { "Neu", k_neu }, { "Erledigte", k_wechsel }, { "<", k_zurueck }, { ">", k_weiter }
};
static Knopf knoepfe_einzeln[4] = {
    { "Zurück", k_liste }, { "Erledigt", k_erledigt }, { "Ändern", k_aendern }, { "Löschen", k_loeschen }
};

/* ---------- Zeichnen ---------- */

static void faellig_text(const char *f, char *aus, int n)
{
    int t;
    if (!f[0]) { aus[0] = 0; return; }
    t = tage_bis(f);
    if (t == 0) snprintf(aus, n, "%s", T("heute"));
    else if (t == 1) snprintf(aus, n, "%s", T("morgen"));
    else if (t < 0) snprintf(aus, n, T("seit %d Tagen"), -t);
    else if (t <= 14) snprintf(aus, n, T("in %d Tagen"), t);
    else snprintf(aus, n, "%s", f);
}

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    const char *z = alle->zeile[sicht[i]];
    char text[MAX_LAENGE], f[32], rechts[64], links[MAX_LAENGE + 8];
    int r = ui_spalte_rechts(), w = wichtig(z);
    feld(z, F_TEXT, text, sizeof text);
    feld(z, F_FAELLIG, f, sizeof f);
    snprintf(links, sizeof links, "%s%s", w == 3 ? "!! " : (w == 2 ? "! " : ""), text);
    if (zeige_erledigte) feld(z, F_ERLEDIGT, rechts, sizeof rechts);
    else faellig_text(f, rechts, sizeof rechts);
    if (!zeige_erledigte && f[0] && tage_bis(f) < 0) {
        ui_fett(x, y, b - r - ui_rand(), h, links, ALIGN_LEFT);
        ui_fett(x + b - r, y, r, h, rechts, ALIGN_RIGHT);
    } else {
        ui_text(x, y, b - r - ui_rand(), h, links, ALIGN_LEFT);
        ui_klein(x + b - r, y, r, h, rechts, ALIGN_RIGHT);
    }
}

static void einzelansicht(void)
{
    const char *z = alle->zeile[gewaehlt];
    char text[MAX_LAENGE], f[32], n[8], e[32], puffer[128], rel[64];
    int b = ui_breite(), zh = ui_zeilenhoehe(), y = zh + zh / 3, rand = ui_rand();
    feld(z, F_TEXT, text, sizeof text);
    feld(z, F_FAELLIG, f, sizeof f);
    feld(z, F_WDH, n, sizeof n);
    feld(z, F_ERLEDIGT, e, sizeof e);
    knoepfe_einzeln[0].beschriftung = e[0] ? "Offen" : "Erledigt";
    ui_seite("Aufgabe", NULL, 0, 0, NULL, knoepfe_einzeln, 4);
    ui_text(rand, y, b - 2 * rand, zh * 2, text, ALIGN_LEFT); y += zh * 2 + zh / 2;
    if (f[0]) { faellig_text(f, rel, sizeof rel); snprintf(puffer, sizeof puffer, T("Fällig: %s"), f);
                ui_fett(rand, y, b - 2 * rand, zh, puffer, ALIGN_LEFT); y += zh;
                ui_klein(rand, y, b - 2 * rand, zh, rel, ALIGN_LEFT); y += zh; }
    else { ui_klein(rand, y, b - 2 * rand, zh, T("Ohne Datum"), ALIGN_LEFT); y += zh; }
    snprintf(puffer, sizeof puffer, T("Wichtigkeit: %d"), wichtig(z));
    ui_klein(rand, y, b - 2 * rand, zh, puffer, ALIGN_LEFT); y += zh;
    if (atoi(n) > 0) snprintf(puffer, sizeof puffer, T("Wiederholung: alle %d Tage"), atoi(n));
    else snprintf(puffer, sizeof puffer, "%s", T("Keine Wiederholung"));
    ui_klein(rand, y, b - 2 * rand, zh, puffer, ALIGN_LEFT); y += zh;
    if (e[0]) { snprintf(puffer, sizeof puffer, T("Erledigt am %s"), e);
                ui_klein(rand, y, b - 2 * rand, zh, puffer, ALIGN_LEFT); }
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[96];
    if (ansicht == 1 && gewaehlt >= 0) { einzelansicht(); return; }
    ansicht = 0;
    knoepfe_liste[2].beschriftung = zeige_erledigte ? "Offene" : "Erledigte";
    snprintf(titel, sizeof titel, T(zeige_erledigte ? "Erledigt: %d" : "Offene Aufgaben: %d"), sicht_n);
    ui_seite(titel, NULL, sicht_n, erste, zeile_zeichnen, knoepfe_liste, 5);
    ui_zeigen();
}

/* ---------- Ereignisse ---------- */

static int tippen(int x, int y)
{
    int k, i;
    Knopf *satz = ansicht == 1 ? knoepfe_einzeln : knoepfe_liste;
    k = ui_knopf_bei(x, y, 4);
    if (k >= 0) { satz[k].tun(); return 1; }
    if (ansicht == 0) {
        i = ui_zeile_bei(y, erste, sicht_n);
        if (i >= 0) { gewaehlt = sicht[i]; ansicht = 1; zeichne(); return 1; }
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

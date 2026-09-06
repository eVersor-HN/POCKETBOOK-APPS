/* Medikamente - Einnahmeplan und Bestand.
 *
 * Datei /mnt/ext1/Daten/medikamente.txt:
 *     Name  Dosis  Zeiten  Bestand  Verbrauch je Tag
 * Zeiten sind Uhrzeiten als ganze Stunden, durch Leerzeichen getrennt,
 * etwa »8 13 20«. Bestand zählt Einzeldosen; Verbrauch je Tag ist die
 * Zahl der Dosen, aus beidem folgt die Reichweite in Tagen.
 *
 * Datei /mnt/ext1/Daten/medikamente_genommen.txt:
 *     Datum  Name  Stunde
 * Eine Zeile je abgehakter Einnahme. Beim Abhaken sinkt der Bestand um
 * eins, beim Rückgängigmachen steigt er wieder. Älteres als 90 Tage wird
 * beim Start abgeschnitten.
 *
 * Der Tagesplan zeigt alle Einnahmen von heute nach Uhrzeit mit Kästchen.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI     "medikamente.txt"
#define GENOMMEN  "medikamente_genommen.txt"
enum { F_NAME, F_DOSIS, F_ZEITEN, F_BESTAND, F_VERBRAUCH };

static const char *SPRACHE[][2] = {
    {"Medikamente", "Medicines"}, {"Tagesplan %s", "Daily plan %s"}, {"Tagesplan", "Daily plan"},
    {"Name des Medikaments", "Name of the medicine"}, {"Dosis (z. B. 1 Tablette)", "Dose (e.g. 1 tablet)"},
    {"Uhrzeiten als Stunden (z. B. 8 13 20)", "Times as hours (e.g. 8 13 20)"},
    {"Bestand in Einzeldosen (leer = 0)", "Stock in single doses (empty = 0)"}, {"Dosen je Tag (leer = 1)", "Doses per day (empty = 1)"},
    {"Dieses Medikament löschen?", "Delete this medicine?"},
    {"Bestand: %s", "Stock: %s"}, {"reicht noch etwa %d Tage", "lasts about %d more days"},
    {"Bestand aufgebraucht!", "Stock used up!"}, {"Heute noch %d Einnahmen offen", "%d doses still open today"},
    {"Alles genommen.", "All taken."},
    {"Bestand +10", "Stock +10"}, {"Liste", "List"},
};

static Liste *meds, *genommen;
static int erste = 0, gewaehlt = -1, ansicht = 0;   /* 0 Tagesplan, 1 Liste, 2 Einzeln */
static char entwurf[MAX_LAENGE];
static int neu_angelegt = 0;
static char heute_s[32];

/* Tagesplan: je Einnahme ein Eintrag */
typedef struct { int med; int stunde; } Einnahme;
static Einnahme plan[400];
static int plan_n = 0;

static const char *FELDER[] = {
    "Name des Medikaments", "Dosis (z. B. 1 Tablette)", "Uhrzeiten als Stunden (z. B. 8 13 20)",
    "#Bestand in Einzeldosen (leer = 0)", "#Dosen je Tag (leer = 1)"
};

static void zeichne(void);

static void speichern(void)
{
    if (!liste_speichern(meds, DATEI)) ui_hinweis("Die Datei ließ sich nicht schreiben.");
    liste_speichern(genommen, GENOMMEN);
}

static int vergleich_plan(const void *a, const void *b)
{
    const Einnahme *x = a, *y = b;
    if (x->stunde != y->stunde) return x->stunde - y->stunde;
    return x->med - y->med;
}

static void plan_bauen(void)
{
    int i;
    char zeiten[MAX_LAENGE];
    plan_n = 0;
    for (i = 0; i < meds->anzahl; i++) {
        char *p, *rest;
        feld(meds->zeile[i], F_ZEITEN, zeiten, sizeof zeiten);
        for (p = strtok_r(zeiten, " ,;", &rest); p && plan_n < 400; p = strtok_r(NULL, " ,;", &rest)) {
            plan[plan_n].med = i;
            plan[plan_n].stunde = atoi(p);
            plan_n++;
        }
    }
    if (plan_n > 1) qsort(plan, plan_n, sizeof(Einnahme), vergleich_plan);
}

/* Ist diese Einnahme heute schon abgehakt? Liefert den Index in genommen oder -1. */
static int genommen_index(int med, int stunde)
{
    int i;
    char d[32], n[MAX_LAENGE], s[8], name[MAX_LAENGE];
    feld(meds->zeile[med], F_NAME, name, sizeof name);
    for (i = 0; i < genommen->anzahl; i++) {
        feld(genommen->zeile[i], 0, d, sizeof d);
        if (strcmp(d, heute_s) != 0) continue;
        feld(genommen->zeile[i], 1, n, sizeof n);
        feld(genommen->zeile[i], 2, s, sizeof s);
        if (strcmp(n, name) == 0 && atoi(s) == stunde) return i;
    }
    return -1;
}

static void bestand_aendern(int med, int delta)
{
    char zeile[MAX_LAENGE], b[16], neu[16];
    snprintf(zeile, sizeof zeile, "%s", meds->zeile[med]);
    feld(zeile, F_BESTAND, b, sizeof b);
    snprintf(neu, sizeof neu, "%d", atoi(b) + delta < 0 ? 0 : atoi(b) + delta);
    feld_setzen(zeile, F_BESTAND, neu, sizeof zeile);
    liste_setzen(meds, med, zeile);
}

static void abhaken(int i)
{
    int g = genommen_index(plan[i].med, plan[i].stunde);
    char zeile[MAX_LAENGE], name[MAX_LAENGE];
    if (g >= 0) { liste_loeschen(genommen, g); bestand_aendern(plan[i].med, +1); }
    else {
        feld(meds->zeile[plan[i].med], F_NAME, name, sizeof name);
        snprintf(zeile, sizeof zeile, "%s\t%s\t%d", heute_s, name, plan[i].stunde);
        liste_anhaengen(genommen, zeile);
        bestand_aendern(plan[i].med, -1);
    }
    speichern();
}

static void altes_abschneiden(void)
{
    int i;
    char d[32];
    for (i = genommen->anzahl - 1; i >= 0; i--) {
        feld(genommen->zeile[i], 0, d, sizeof d);
        if (tage_bis(d) < -90) liste_loeschen(genommen, i);
    }
}

/* ---------- Eingabe ---------- */

static void formular_fertig(void)
{
    char name[MAX_LAENGE];
    feld(entwurf, F_NAME, name, sizeof name);
    if (!name[0]) { ui_hinweis("Ohne Namen wird nichts gespeichert."); zeichne(); return; }
    {
        char v[16], z[MAX_LAENGE];
        feld(entwurf, F_VERBRAUCH, v, sizeof v);
        if (atoi(v) < 1) feld_setzen(entwurf, F_VERBRAUCH, "1", sizeof entwurf);
        feld(entwurf, F_ZEITEN, z, sizeof z);
        if (!z[0]) feld_setzen(entwurf, F_ZEITEN, "8", sizeof entwurf);
    }
    if (neu_angelegt) liste_anhaengen(meds, entwurf);
    else if (gewaehlt >= 0) liste_setzen(meds, gewaehlt, entwurf);
    neu_angelegt = 0;
    speichern();
    plan_bauen();
    ansicht = 1; gewaehlt = -1;
    zeichne();
}

static void k_neu(void)
{
    neu_angelegt = 1;
    entwurf[0] = 0;
    ui_formular(FELDER, 5, entwurf, sizeof entwurf, formular_fertig);
}

static void k_aendern(void)
{
    if (gewaehlt < 0) return;
    neu_angelegt = 0;
    snprintf(entwurf, sizeof entwurf, "%s", meds->zeile[gewaehlt]);
    ui_formular(FELDER, 5, entwurf, sizeof entwurf, formular_fertig);
}

static void k_plus10(void)
{
    if (gewaehlt < 0) return;
    bestand_aendern(gewaehlt, 10);
    speichern();
    zeichne();
}

static void loeschen_wirklich(void)
{
    if (gewaehlt < 0) return;
    liste_loeschen(meds, gewaehlt);
    speichern();
    plan_bauen();
    ansicht = 1; gewaehlt = -1;
    zeichne();
}

static void k_loeschen(void) { ui_frage("Dieses Medikament löschen?", loeschen_wirklich); }
static void k_liste(void)    { ansicht = 1; gewaehlt = -1; erste = 0; zeichne(); }
static void k_plan(void)     { ansicht = 0; gewaehlt = -1; erste = 0; zeichne(); }
static void k_zurueck(void)  { int p = ui_zeilen_je_seite(); erste -= p; if (erste < 0) erste = 0; zeichne(); }
static void k_weiter(void)
{
    int p = ui_zeilen_je_seite(), n = ansicht == 0 ? plan_n : meds->anzahl;
    if (erste + p < n) erste += p;
    zeichne();
}

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_plan[5]  = { { "Zurück", k_ende }, { "Neu", k_neu }, { "Liste", k_liste }, { "<", k_zurueck }, { ">", k_weiter } };
static Knopf knoepfe_liste[4] = { { "Zurück", k_plan }, { "Neu", k_neu }, { "<", k_zurueck }, { ">", k_weiter } };
static Knopf knoepfe_einzeln[4] = { { "Zurück", k_liste }, { "+10", k_plus10 }, { "Ändern", k_aendern }, { "Löschen", k_loeschen } };

/* ---------- Zeichnen ---------- */

static void kasten(int x, int y, int h, int voll)
{
    int k = h * 55 / 100, oben = y + (h - k) / 2;
    DrawRect(x, oben, k, k, BLACK);
    DrawRect(x + 1, oben + 1, k - 2, k - 2, BLACK);
    if (voll) {
        DrawLine(x + k / 5, oben + k / 2, x + k * 2 / 5, oben + k * 4 / 5, BLACK);
        DrawLine(x + k / 5 + 1, oben + k / 2, x + k * 2 / 5 + 1, oben + k * 4 / 5, BLACK);
        DrawLine(x + k * 2 / 5, oben + k * 4 / 5, x + k * 4 / 5, oben + k / 5, BLACK);
        DrawLine(x + k * 2 / 5 + 1, oben + k * 4 / 5, x + k * 4 / 5 + 1, oben + k / 5, BLACK);
    }
}

static void plan_zeile(int i, int x, int y, int b, int h)
{
    char name[MAX_LAENGE], dosis[MAX_LAENGE], links[MAX_LAENGE * 2 + 16];
    int k = h * 55 / 100, voll = genommen_index(plan[i].med, plan[i].stunde) >= 0;
    feld(meds->zeile[plan[i].med], F_NAME, name, sizeof name);
    feld(meds->zeile[plan[i].med], F_DOSIS, dosis, sizeof dosis);
    kasten(x, y, h, voll);
    snprintf(links, sizeof links, "%02d:00   %s   %s", plan[i].stunde, name, dosis);
    if (voll) ui_klein(x + k + ui_rand(), y, b - k - ui_rand(), h, links, ALIGN_LEFT);
    else ui_text(x + k + ui_rand(), y, b - k - ui_rand(), h, links, ALIGN_LEFT);
}

static void reichweite(int med, char *aus, int n)
{
    char b[16], v[16];
    feld(meds->zeile[med], F_BESTAND, b, sizeof b);
    feld(meds->zeile[med], F_VERBRAUCH, v, sizeof v);
    if (atoi(b) <= 0) snprintf(aus, n, "%s", T("Bestand aufgebraucht!"));
    else if (atoi(v) > 0) snprintf(aus, n, T("reicht noch etwa %d Tage"), atoi(b) / atoi(v));
    else snprintf(aus, n, T("Bestand: %s"), b);
}

static void liste_zeile(int i, int x, int y, int b, int h)
{
    char name[MAX_LAENGE], r[64], best[16];
    int sp = ui_spalte_rechts();
    feld(meds->zeile[i], F_NAME, name, sizeof name);
    feld(meds->zeile[i], F_BESTAND, best, sizeof best);
    reichweite(i, r, sizeof r);
    if (atoi(best) <= 0) ui_fett(x, y, b - sp, h, name, ALIGN_LEFT);
    else ui_text(x, y, b - sp, h, name, ALIGN_LEFT);
    ui_klein(x + b - sp, y, sp, h, r, ALIGN_RIGHT);
}

static void einzelansicht(void)
{
    const char *z = meds->zeile[gewaehlt];
    char name[MAX_LAENGE], dosis[MAX_LAENGE], zeiten[MAX_LAENGE], best[16], p[128];
    int b = ui_breite(), zh = ui_zeilenhoehe(), y = zh + zh / 3, rand = ui_rand();
    feld(z, F_NAME, name, sizeof name); feld(z, F_DOSIS, dosis, sizeof dosis);
    feld(z, F_ZEITEN, zeiten, sizeof zeiten); feld(z, F_BESTAND, best, sizeof best);
    ui_seite(name, NULL, 0, 0, NULL, knoepfe_einzeln, 4);
    ui_text(rand, y, b - 2 * rand, zh, dosis, ALIGN_LEFT); y += zh;
    snprintf(p, sizeof p, "%s: %s", T("Uhrzeiten als Stunden (z. B. 8 13 20)"), zeiten);
    ui_klein(rand, y, b - 2 * rand, zh, p, ALIGN_LEFT); y += zh;
    snprintf(p, sizeof p, T("Bestand: %s"), best);
    ui_fett(rand, y, b - 2 * rand, zh, p, ALIGN_LEFT); y += zh;
    reichweite(gewaehlt, p, sizeof p);
    ui_klein(rand, y, b - 2 * rand, zh, p, ALIGN_LEFT);
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[96];
    int i, offen = 0;
    if (ansicht == 2 && gewaehlt >= 0) { einzelansicht(); return; }
    if (ansicht == 1) {
        ui_seite("Medikamente", NULL, meds->anzahl, erste, liste_zeile, knoepfe_liste, 4);
        ui_zeigen();
        return;
    }
    ansicht = 0;
    for (i = 0; i < plan_n; i++) if (genommen_index(plan[i].med, plan[i].stunde) < 0) offen++;
    snprintf(titel, sizeof titel, T("Tagesplan %s"), heute_s + 5);
    ui_seite(titel, NULL, plan_n, erste, plan_zeile, knoepfe_plan, 5);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k, i;
    if (ansicht == 2) { k = ui_knopf_bei(x, y, 4); if (k >= 0) knoepfe_einzeln[k].tun(); return 1; }
    k = ui_knopf_bei(x, y, ansicht == 1 ? 4 : 5);
    if (k >= 0) { (ansicht == 1 ? knoepfe_liste : knoepfe_plan)[k].tun(); return 1; }
    if (ansicht == 1) {
        i = ui_zeile_bei(y, erste, meds->anzahl);
        if (i >= 0) { gewaehlt = i; ansicht = 2; zeichne(); return 1; }
    } else {
        i = ui_zeile_bei(y, erste, plan_n);
        if (i >= 0) { abhaken(i); zeichne(); return 1; }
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
        heute(heute_s, sizeof heute_s);
        meds = liste_neu(); genommen = liste_neu();
        liste_laden(meds, DATEI);
        liste_laden(genommen, GENOMMEN);
        altes_abschneiden();
        plan_bauen();
        zeichne();
        return 1;
    case EVT_SHOW: heute(heute_s, sizeof heute_s); zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (ansicht != 2 && p1 == IV_KEY_PREV) { k_zurueck(); return 1; }
        if (ansicht != 2 && p1 == IV_KEY_NEXT) { k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) { if (ansicht == 2) { k_liste(); return 1; } if (ansicht == 1) { k_plan(); return 1; } CloseApp(); }
        return 0;
    case EVT_EXIT: liste_frei(meds); liste_frei(genommen); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

/* Haushaltsbuch - Ausgaben und Einnahmen nach Kategorie.
 *
 * Datei /mnt/ext1/Daten/haushalt.txt:  Datum  Betrag  Kategorie  Text
 *
 * Beträge werden als Text gespeichert, wie eingegeben (12,50 oder 12.50),
 * und beim Rechnen gelesen. Einnahmen stehen in der Kategorie »Einnahme«
 * und zählen positiv, alles andere zählt als Ausgabe.
 *
 * Zwei Ansichten: die Liste (neueste oben) und die Monatsübersicht mit der
 * Summe je Kategorie und dem Saldo.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "haushalt.txt"
enum { F_DATUM, F_BETRAG, F_KAT, F_TEXT };

static const char *KATEGORIEN[] = {
    "Lebensmittel", "Haushalt", "Wohnen", "Energie", "Verkehr", "Gesundheit",
    "Kleidung", "Freizeit", "Vorsorge", "Kinder", "Geschenke", "Sonstiges", "Einnahme"
};
#define N_KAT (int)(sizeof KATEGORIEN / sizeof KATEGORIEN[0])

static const char *SPRACHE[][2] = {
    {"Haushaltsbuch", "Household book"}, {"Lebensmittel", "Groceries"}, {"Haushalt", "Household"},
    {"Wohnen", "Housing"}, {"Energie", "Energy"}, {"Verkehr", "Transport"}, {"Gesundheit", "Health"},
    {"Kleidung", "Clothing"}, {"Freizeit", "Leisure"}, {"Vorsorge", "Preparedness"},
    {"Kinder", "Children"}, {"Geschenke", "Gifts"}, {"Sonstiges", "Other"}, {"Einnahme", "Income"},
    {"Wofür?", "What for?"}, {"Betrag", "Amount"}, {"Wofür genau? (leer erlaubt)", "What exactly? (may be empty)"},
    {"Monat", "Month"}, {"Ausgaben", "Expenses"}, {"Einnahmen", "Income"}, {"Saldo", "Balance"},
    {"Diesen Eintrag löschen?", "Delete this entry?"}, {"Eintrag", "Entry"},
    {"Kein Betrag, nichts gespeichert.", "No amount, nothing saved."},
    {"%s: %d Einträge", "%s: %d entries"},
};

static Liste *alle;
static int erste = 0, gewaehlt = -1, ansicht = 0;   /* 0 Liste, 1 Einzeln, 2 Monat */
static int m_jahr, m_monat;                         /* angezeigter Monat */
static char neu_kat[64];
static char neu_betrag[32];
static char monatszeilen[N_KAT + 4][96];
static int monats_n = 0;

static void zeichne(void);

static double betrag_lesen(const char *s)
{
    char p[32];
    int i, k = 0;
    for (i = 0; s[i] && k < 30; i++) p[k++] = (s[i] == ',') ? '.' : s[i];
    p[k] = 0;
    return atof(p);
}

static void betrag_text(double b, char *aus, int n)
{
    snprintf(aus, n, "%.2f", b);
    if (!sprache_englisch()) { char *p = strchr(aus, '.'); if (p) *p = ','; }
}

static void speichern(void)
{
    if (!liste_speichern(alle, DATEI)) ui_hinweis("Die Datei ließ sich nicht schreiben.");
}

/* Neuester Eintrag oben: Datei ist chronologisch, Anzeige rückwärts */
static const char *zeile_nr(int i) { return alle->zeile[alle->anzahl - 1 - i]; }
static int index_nr(int i)         { return alle->anzahl - 1 - i; }

/* ---------- Eingabe ---------- */

static void text_fertig(char *text)
{
    char h[32], zeile[MAX_LAENGE], sauber[MAX_LAENGE];
    char *p;
    snprintf(sauber, sizeof sauber, "%s", text ? text : "");
    kuerzen(sauber);
    while ((p = strchr(sauber, '\t'))) *p = ' ';
    heute(h, sizeof h);
    snprintf(zeile, sizeof zeile, "%s\t%s\t%s\t%s", h, neu_betrag, neu_kat, sauber);
    liste_anhaengen(alle, zeile);
    speichern();
    erste = 0;
    ansicht = 0;
    zeichne();
}

static void betrag_fertig(char *text)
{
    snprintf(neu_betrag, sizeof neu_betrag, "%s", text ? text : "");
    kuerzen(neu_betrag);
    if (betrag_lesen(neu_betrag) == 0.0) { ui_hinweis("Kein Betrag, nichts gespeichert."); zeichne(); return; }
    ui_eingabe("Wofür genau? (leer erlaubt)", "", text_fertig);
}

static void kategorie_gewaehlt(int i)
{
    if (i < 0) { zeichne(); return; }
    snprintf(neu_kat, sizeof neu_kat, "%s", KATEGORIEN[i]);
    ui_zahl("Betrag", "", betrag_fertig);
}

static void k_neu(void) { ui_wahl("Wofür?", KATEGORIEN, N_KAT, kategorie_gewaehlt); }

static void loeschen_wirklich(void)
{
    if (gewaehlt < 0) return;
    liste_loeschen(alle, gewaehlt);
    speichern();
    gewaehlt = -1; ansicht = 0;
    zeichne();
}

static void k_loeschen(void) { ui_frage("Diesen Eintrag löschen?", loeschen_wirklich); }
static void k_liste(void)    { ansicht = 0; gewaehlt = -1; zeichne(); }
static void k_zurueck(void)  { int p = ui_zeilen_je_seite(); erste -= p; if (erste < 0) erste = 0; zeichne(); }
static void k_weiter(void)   { int p = ui_zeilen_je_seite(); if (erste + p < alle->anzahl) erste += p; zeichne(); }

static void heute_monat(void)
{
    char h[32];
    heute(h, sizeof h);
    sscanf(h, "%d-%d", &m_jahr, &m_monat);
}

static void k_monat(void)   { heute_monat(); ansicht = 2; zeichne(); }
static void k_m_rueck(void) { if (--m_monat < 1) { m_monat = 12; m_jahr--; } zeichne(); }
static void k_m_vor(void)   { if (++m_monat > 12) { m_monat = 1; m_jahr++; } zeichne(); }

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_liste[5] = { { "Zurück", k_ende }, { "Neu", k_neu }, { "Monat", k_monat }, { "<", k_zurueck }, { ">", k_weiter } };
static Knopf knoepfe_einzeln[2] = { { "Zurück", k_liste }, { "Löschen", k_loeschen } };
static Knopf knoepfe_monat[3] = { { "Zurück", k_liste }, { "<", k_m_rueck }, { ">", k_m_vor } };

/* ---------- Zeichnen ---------- */

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    const char *z = zeile_nr(i);
    char d[32], betrag[32], kat[64], text[MAX_LAENGE], links[MAX_LAENGE + 80], rechts[48];
    int sp = ui_spalte_rechts();
    feld(z, F_DATUM, d, sizeof d); feld(z, F_BETRAG, betrag, sizeof betrag);
    feld(z, F_KAT, kat, sizeof kat); feld(z, F_TEXT, text, sizeof text);
    snprintf(links, sizeof links, "%.5s  %s%s%s", d + 5, T(kat), text[0] ? ": " : "", text);
    betrag_text(betrag_lesen(betrag), rechts, sizeof rechts);
    ui_text(x, y, b - sp - ui_rand(), h, links, ALIGN_LEFT);
    if (strcmp(kat, "Einnahme") == 0) ui_fett(x + b - sp, y, sp, h, rechts, ALIGN_RIGHT);
    else ui_text(x + b - sp, y, sp, h, rechts, ALIGN_RIGHT);
}

static void einzelansicht(void)
{
    const char *z = alle->zeile[gewaehlt];
    char d[32], betrag[32], kat[64], text[MAX_LAENGE], p[64];
    int b = ui_breite(), zh = ui_zeilenhoehe(), y = zh + zh / 3, rand = ui_rand();
    feld(z, F_DATUM, d, sizeof d); feld(z, F_BETRAG, betrag, sizeof betrag);
    feld(z, F_KAT, kat, sizeof kat); feld(z, F_TEXT, text, sizeof text);
    ui_seite("Eintrag", NULL, 0, 0, NULL, knoepfe_einzeln, 2);
    betrag_text(betrag_lesen(betrag), p, sizeof p);
    ui_fett(rand, y, b - 2 * rand, zh * 3 / 2, p, ALIGN_LEFT); y += zh * 3 / 2;
    ui_text(rand, y, b - 2 * rand, zh, T(kat), ALIGN_LEFT); y += zh;
    ui_klein(rand, y, b - 2 * rand, zh, d, ALIGN_LEFT); y += zh;
    ui_text(rand, y, b - 2 * rand, zh * 3, text, ALIGN_LEFT);
    ui_zeigen();
}

static void monat_zeile(int i, int x, int y, int b, int h)
{
    char *tab = strchr(monatszeilen[i], '\t');
    int sp = ui_spalte_rechts();
    if (!tab) { ui_fett(x, y, b, h, monatszeilen[i], ALIGN_LEFT); return; }
    *tab = 0;
    if (i >= monats_n - 3) { ui_fett(x, y, b - sp, h, monatszeilen[i], ALIGN_LEFT); ui_fett(x + b - sp, y, sp, h, tab + 1, ALIGN_RIGHT); }
    else { ui_text(x, y, b - sp, h, monatszeilen[i], ALIGN_LEFT); ui_text(x + b - sp, y, sp, h, tab + 1, ALIGN_RIGHT); }
    *tab = '\t';
}

static void monatsansicht(void)
{
    double summe[N_KAT], aus = 0, ein = 0;
    char d[32], betrag[32], kat[64], titel[64], zahl[32];
    int i, k, n = 0;
    static const char *MONATE[] = {"Januar","Februar","März","April","Mai","Juni","Juli","August","September","Oktober","November","Dezember"};
    memset(summe, 0, sizeof summe);
    for (i = 0; i < alle->anzahl; i++) {
        int j, m;
        feld(alle->zeile[i], F_DATUM, d, sizeof d);
        if (sscanf(d, "%d-%d", &j, &m) != 2 || j != m_jahr || m != m_monat) continue;
        feld(alle->zeile[i], F_BETRAG, betrag, sizeof betrag);
        feld(alle->zeile[i], F_KAT, kat, sizeof kat);
        for (k = 0; k < N_KAT; k++) if (strcmp(kat, KATEGORIEN[k]) == 0) break;
        if (k == N_KAT) k = N_KAT - 2;                      /* Sonstiges */
        summe[k] += betrag_lesen(betrag);
        n++;
    }
    monats_n = 0;
    for (k = 0; k < N_KAT; k++) {
        if (summe[k] == 0) continue;
        betrag_text(summe[k], zahl, sizeof zahl);
        snprintf(monatszeilen[monats_n++], 96, "%s\t%s", T(KATEGORIEN[k]), zahl);
        if (strcmp(KATEGORIEN[k], "Einnahme") == 0) ein += summe[k]; else aus += summe[k];
    }
    betrag_text(aus, zahl, sizeof zahl); snprintf(monatszeilen[monats_n++], 96, "%s\t%s", T("Ausgaben"), zahl);
    betrag_text(ein, zahl, sizeof zahl); snprintf(monatszeilen[monats_n++], 96, "%s\t%s", T("Einnahmen"), zahl);
    betrag_text(ein - aus, zahl, sizeof zahl); snprintf(monatszeilen[monats_n++], 96, "%s\t%s", T("Saldo"), zahl);
    snprintf(titel, sizeof titel, "%s %d", T(MONATE[m_monat - 1]), m_jahr);
    ui_seite(titel, NULL, monats_n, 0, monat_zeile, knoepfe_monat, 3);
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[96];
    if (ansicht == 1 && gewaehlt >= 0) { einzelansicht(); return; }
    if (ansicht == 2) { monatsansicht(); return; }
    ansicht = 0;
    snprintf(titel, sizeof titel, T("%s: %d Einträge"), T("Haushaltsbuch"), alle->anzahl);
    ui_seite(titel, NULL, alle->anzahl, erste, zeile_zeichnen, knoepfe_liste, 5);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k, i;
    if (ansicht == 1) { k = ui_knopf_bei(x, y, 2); if (k >= 0) knoepfe_einzeln[k].tun(); return 1; }
    if (ansicht == 2) { k = ui_knopf_bei(x, y, 3); if (k >= 0) knoepfe_monat[k].tun(); return 1; }
    k = ui_knopf_bei(x, y, 5);
    if (k >= 0) { knoepfe_liste[k].tun(); return 1; }
    i = ui_zeile_bei(y, erste, alle->anzahl);
    if (i >= 0) { gewaehlt = index_nr(i); ansicht = 1; zeichne(); return 1; }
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
        heute_monat();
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

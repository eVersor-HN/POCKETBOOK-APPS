/* Kalender - Termine und Geburtstage auf dem PocketBook.
 *
 * Speichert unter /mnt/ext1/Daten/kalender.txt: je Zeile ein Eintrag, Felder
 * durch Tabulator getrennt: Datum, Text.
 *   Datum "2026-09-14"  = einmaliger Termin
 *   Datum "--09-14"     = jaehrlich wiederkehrend, etwa ein Geburtstag
 *
 * Ansichten: Monatsblatt mit markierten Tagen, Tagesansicht, und eine Liste
 * der naechsten Termine. Gerechnet wird alles selbst, ohne Netz.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "kalender.txt"

static Liste *termine;
static int jahr, monat;          /* angezeigter Monat */
static int t_jahr, t_monat, t_tag;   /* heute */
static int tag = 0;              /* gewaehlter Tag in der Tagesansicht */
static int ansicht = 0;          /* 0 Monat, 1 Tag, 2 naechste Termine */
static int erste = 0;
static Liste *tagesliste;        /* Eintraege des gewaehlten Tages */
static int  tageszeiger[MAX_ZEILEN];

static void zeichne(void);

/* ---------- Rechnen mit Daten ---------- */

static int schaltjahr(int j)
{
    return (j % 4 == 0 && j % 100 != 0) || (j % 400 == 0);
}

static int tage_im_monat(int j, int m)
{
    static const int t[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m == 2 && schaltjahr(j)) return 29;
    return t[m - 1];
}

/* Wochentag nach Zeller: 0 = Montag ... 6 = Sonntag */
static int wochentag_jmt(int j, int m, int t)
{
    int k, c, w;
    if (m < 3) { m += 12; j--; }
    k = j % 100; c = j / 100;
    w = (t + (13 * (m + 1)) / 5 + k + k / 4 + c / 4 + 5 * c) % 7;
    /* Zeller: 0 = Samstag. Umrechnen auf 0 = Montag */
    return (w + 5) % 7;
}

static void heute_holen(void)
{
    time_t z = time(NULL);
    struct tm *tm = localtime(&z);
    t_jahr = tm->tm_year + 1900;
    t_monat = tm->tm_mon + 1;
    t_tag = tm->tm_mday;
}

/* Passt der Eintrag auf diesen Tag? Jahresunabhaengig, wenn er mit -- beginnt. */
static int passt(const char *datum, int j, int m, int t)
{
    int dj, dm, dt;
    if (!datum || !*datum) return 0;
    if (datum[0] == '-' && datum[1] == '-') {
        if (sscanf(datum + 2, "%d-%d", &dm, &dt) != 2) return 0;
        return dm == m && dt == t;
    }
    if (sscanf(datum, "%d-%d-%d", &dj, &dm, &dt) != 3) return 0;
    return dj == j && dm == m && dt == t;
}

static int eintraege_am(int j, int m, int t)
{
    int i, n = 0;
    char datum[32];
    for (i = 0; i < termine->anzahl; i++) {
        feld(termine->zeile[i], 0, datum, sizeof(datum));
        if (passt(datum, j, m, t)) n++;
    }
    return n;
}

static void tagesliste_bauen(void)
{
    int i;
    char datum[32], text[MAX_LAENGE];
    for (i = 0; i < tagesliste->anzahl; i++) free(tagesliste->zeile[i]);
    tagesliste->anzahl = 0;
    for (i = 0; i < termine->anzahl; i++) {
        feld(termine->zeile[i], 0, datum, sizeof(datum));
        if (!passt(datum, jahr, monat, tag)) continue;
        feld(termine->zeile[i], 1, text, sizeof(text));
        tageszeiger[tagesliste->anzahl] = i;
        liste_anhaengen(tagesliste, text);
    }
}

/* Liste der naechsten 60 Tage */
static void vorschau_bauen(void)
{
    int d, j = t_jahr, m = t_monat, t = t_tag, i;
    char datum[32], text[MAX_LAENGE], zeile[MAX_LAENGE];
    for (i = 0; i < tagesliste->anzahl; i++) free(tagesliste->zeile[i]);
    tagesliste->anzahl = 0;
    for (d = 0; d < 60; d++) {
        for (i = 0; i < termine->anzahl; i++) {
            feld(termine->zeile[i], 0, datum, sizeof(datum));
            if (!passt(datum, j, m, t)) continue;
            feld(termine->zeile[i], 1, text, sizeof(text));
            snprintf(zeile, sizeof(zeile), "%02d.%02d.\t%s", t, m, text);
            tageszeiger[tagesliste->anzahl] = i;
            liste_anhaengen(tagesliste, zeile);
        }
        t++;
        if (t > tage_im_monat(j, m)) { t = 1; m++; if (m > 12) { m = 1; j++; } }
    }
}

/* ---------- Bearbeiten ---------- */

static int neu_jaehrlich = 0;

static void neu_fertig(char *text)
{
    char sauber[MAX_LAENGE], zeile[MAX_LAENGE], datum[32];
    char *p;
    snprintf(sauber, sizeof(sauber), "%s", text ? text : "");
    kuerzen(sauber);
    while ((p = strchr(sauber, '\t'))) *p = ' ';
    if (!sauber[0]) { zeichne(); return; }
    if (neu_jaehrlich) snprintf(datum, sizeof(datum), "--%02d-%02d", monat, tag);
    else snprintf(datum, sizeof(datum), "%04d-%02d-%02d", jahr, monat, tag);
    snprintf(zeile, sizeof(zeile), "%s\t%s", datum, sauber);
    liste_anhaengen(termine, zeile);
    liste_sortieren(termine);
    liste_speichern(termine, DATEI);
    tagesliste_bauen();
    zeichne();
}

static void k_neu(void)      { neu_jaehrlich = 0; ui_eingabe("Termin an diesem Tag", "", neu_fertig); }
static void k_geburtstag(void){ neu_jaehrlich = 1; ui_eingabe("Jährlich, etwa Geburtstag", "", neu_fertig); }

static int loesch_index = -1;

static void loeschen_wirklich(void)
{
    if (loesch_index < 0) return;
    liste_loeschen(termine, loesch_index);
    liste_speichern(termine, DATEI);
    loesch_index = -1;
    tagesliste_bauen();
    zeichne();
}

/* ---------- Navigation ---------- */

static void k_vor(void)  { monat++; if (monat > 12) { monat = 1; jahr++; } zeichne(); }
static void k_rueck(void){ monat--; if (monat < 1) { monat = 12; jahr--; } zeichne(); }
static void k_heute(void){ heute_holen(); jahr = t_jahr; monat = t_monat; ansicht = 0; zeichne(); }
static void k_monat(void){ ansicht = 0; zeichne(); }

static void k_vorschau(void)
{
    ansicht = 2; erste = 0; vorschau_bauen(); zeichne();
}

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_monat[5] = {
    { "Zurück", k_ende }, { "Heute", k_heute }, { "Termine", k_vorschau }, { "<", k_rueck }, { ">", k_vor }
};
static Knopf knoepfe_tag[3] = {
    { "Zurück", k_monat }, { "Neu", k_neu }, { "Jährlich", k_geburtstag }
};
static Knopf knoepfe_vorschau[3] = {
    { "Zurück", k_monat }, { "<", NULL }, { ">", NULL }
};

static void k_zurueck(void)
{
    int p = ui_zeilen_je_seite();
    erste -= p; if (erste < 0) erste = 0;
    zeichne();
}

static void k_weiter(void)
{
    int p = ui_zeilen_je_seite();
    if (erste + p < tagesliste->anzahl) erste += p;
    zeichne();
}

/* ---------- Zeichnen ---------- */

static const char *MONATSNAME[] = { "Januar", "Februar", "März", "April", "Mai", "Juni",
                                    "Juli", "August", "September", "Oktober", "November", "Dezember" };
static const char *WOCHENTAG[] = { "Mo", "Di", "Mi", "Do", "Fr", "Sa", "So" };

static void monatsblatt(void)
{
    int b = ui_breite(), h = ui_hoehe(), z = ui_zeilenhoehe();
    int kopf = z, fuss = z * 5 / 4;
    int spalte = b / 7;
    int oben = kopf + z;                 /* unter der Wochentagszeile */
    int platz = h - fuss - oben;
    int zeilen = 6;
    int zh = platz / zeilen;
    int erster = wochentag_jmt(jahr, monat, 1);
    int tage = tage_im_monat(jahr, monat);
    int i, t, x, y, sp, ze;
    char titel[64], zahl[8];

    snprintf(titel, sizeof(titel), "%s %d", T(MONATSNAME[monat - 1]), jahr);
    ui_seite(titel, NULL, 0, 0, NULL, knoepfe_monat, 5);

    for (i = 0; i < 7; i++)
        ui_klein(i * spalte, kopf, spalte, z, T(WOCHENTAG[i]), ALIGN_CENTER);

    for (t = 1; t <= tage; t++) {
        int pos = erster + t - 1;
        sp = pos % 7; ze = pos / 7;
        x = sp * spalte; y = oben + ze * zh;
        snprintf(zahl, sizeof(zahl), "%d", t);
        if (jahr == t_jahr && monat == t_monat && t == t_tag) {
            FillArea(x + 4, y + 2, spalte - 8, zh - 6, LGRAY);
        }
        ui_fett(x, y, spalte, zh * 2 / 3, zahl, ALIGN_CENTER);
        if (eintraege_am(jahr, monat, t) > 0) {
            int m = x + spalte / 2;
            FillArea(m - 5, y + zh * 2 / 3 + 2, 10, 10, BLACK);
        }
    }
    ui_zeigen();
}

static void zeile_tag(int i, int x, int y, int b, int h)
{
    ui_text(x, y, b, h, tagesliste->zeile[i], ALIGN_LEFT);
}

static void zeile_vorschau(int i, int x, int y, int b, int h)
{
    char datum[16], text[MAX_LAENGE];
    feld(tagesliste->zeile[i], 0, datum, sizeof(datum));
    feld(tagesliste->zeile[i], 1, text, sizeof(text));
    {
        int d = b / 4;
        ui_klein(x, y, d, h, datum, ALIGN_LEFT);
        ui_text(x + d, y, b - d, h, text, ALIGN_LEFT);
    }
}

static void zeichne(void)
{
    char titel[64];
    if (ansicht == 0) { monatsblatt(); return; }
    if (ansicht == 1) {
        snprintf(titel, sizeof(titel), "%d. %s %d", tag, T(MONATSNAME[monat - 1]), jahr);
        ui_seite(titel, tagesliste->zeile, tagesliste->anzahl, erste, zeile_tag, knoepfe_tag, 3);
        ui_zeigen();
        return;
    }
    knoepfe_vorschau[1].tun = k_zurueck;
    knoepfe_vorschau[2].tun = k_weiter;
    ui_seite("Nächste 60 Tage", tagesliste->zeile, tagesliste->anzahl, erste,
             zeile_vorschau, knoepfe_vorschau, 3);
    ui_zeigen();
}

/* ---------- Ereignisse ---------- */

static int tippen(int x, int y)
{
    int k, i;
    if (ansicht == 0) {
        int b = ui_breite(), h = ui_hoehe(), z = ui_zeilenhoehe();
        int kopf = z, fuss = z * 5 / 4, spalte = b / 7;
        int oben = kopf + z, platz = h - fuss - oben, zh = platz / 6;
        int erster, tage, pos, sp, ze, t;
        k = ui_knopf_bei(x, y, 5);
        if (k >= 0) { knoepfe_monat[k].tun(); return 1; }
        if (y < oben) return 0;
        sp = x / spalte; ze = (y - oben) / zh;
        erster = wochentag_jmt(jahr, monat, 1);
        tage = tage_im_monat(jahr, monat);
        pos = ze * 7 + sp;
        t = pos - erster + 1;
        if (t >= 1 && t <= tage) {
            tag = t; ansicht = 1; erste = 0; tagesliste_bauen(); zeichne();
            return 1;
        }
        return 0;
    }
    if (ansicht == 1) {
        k = ui_knopf_bei(x, y, 3);
        if (k >= 0) { knoepfe_tag[k].tun(); return 1; }
        i = ui_zeile_bei(y, erste, tagesliste->anzahl);
        if (i >= 0) {
            loesch_index = tageszeiger[i];
            ui_frage("Diesen Eintrag löschen?", loeschen_wirklich);
            return 1;
        }
        return 0;
    }
    k = ui_knopf_bei(x, y, 3);
    if (k >= 0) { knoepfe_vorschau[k].tun(); return 1; }
    return 0;
}


/* Englische Fassung der Beschriftungen; siehe sprache.h */
static const char *SPRACHE[][2] = {
    {"Termin an diesem Tag", "Event on this day"},
    {"Jährlich, etwa Geburtstag", "Yearly, e.g. birthday"},
    {"Termine", "Events"},
    {"Jährlich", "Yearly"},
    {"Monat", "Month"},
    {"Nächste 60 Tage", "Next 60 days"},
};

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        termine = liste_neu();
        tagesliste = liste_neu();
        liste_laden(termine, DATEI);
        liste_sortieren(termine);
        heute_holen();
        jahr = t_jahr; monat = t_monat; tag = t_tag;
        zeichne();
        return 1;
    case EVT_SHOW:
        zeichne();
        return 1;
    case EVT_POINTERUP:
        return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (p1 == IV_KEY_PREV) { if (ansicht == 0) k_rueck(); else k_zurueck(); return 1; }
        if (p1 == IV_KEY_NEXT) { if (ansicht == 0) k_vor(); else k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) {
            if (ansicht != 0) { ansicht = 0; zeichne(); return 1; }
            CloseApp();
        }
        return 0;
    case EVT_EXIT:
        liste_frei(termine);
        liste_frei(tagesliste);
        return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

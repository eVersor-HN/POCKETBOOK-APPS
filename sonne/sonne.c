/* Sonne und Mond - Auf- und Untergang, Dämmerung, Tageslänge, Mondphase.
 *
 * Gerechnet wird offline aus Breite und Länge des Orts, nach dem gängigen
 * Näherungsverfahren für die Sonnenposition (Genauigkeit wenige Minuten)
 * und dem mittleren synodischen Monat für die Mondphase (Genauigkeit ein
 * halber Tag). Für die Planung von Tageslicht, Kerzen und Nachtwachen
 * reicht das; für die Navigation nach Gestirnen gibt es die Sternkarten.
 *
 * Der Ort steht in /mnt/ext1/Daten/sonne_ort.txt:  Breite  Länge  Name
 * Ohne Datei wird die Mitte Deutschlands genommen.
 *
 * Zeitzone: die des Geräts. Die Umrechnung nimmt den Versatz, den die
 * Systemuhr für den jeweiligen Tag kennt, samt Sommerzeit.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "sonne_ort.txt"
#define TAGE 14

static const char *SPRACHE[][2] = {
    {"Sonne und Mond", "Sun and moon"}, {"Ort", "Place"}, {"Heute", "Today"},
    {"Breite (Grad, Nord positiv)", "Latitude (degrees, north positive)"},
    {"Länge (Grad, Ost positiv)", "Longitude (degrees, east positive)"}, {"Ortsname", "Place name"},
    {"%s  %.2f° %.2f°", "%s  %.2f° %.2f°"}, {"Mitte Deutschlands", "Centre of Germany"},
    {"Auf %s  Unter %s", "Rise %s  Set %s"}, {"Tag %s  Dämmerung %s-%s", "Day %s  Twilight %s-%s"},
    {"Mond %d%% zunehmend", "Moon %d%% waxing"}, {"Mond %d%% abnehmend", "Moon %d%% waning"},
    {"Neumond", "New moon"}, {"Vollmond", "Full moon"},
    {"Polartag", "Polar day"}, {"Polarnacht", "Polar night"},
    {"Mo", "Mo"}, {"Di", "Tu"}, {"Mi", "We"}, {"Do", "Th"}, {"Fr", "Fr"}, {"Sa", "Sa"}, {"So", "Su"},
    {"Zeiten in Ortszeit des Geräts. Antippen zeigt Dämmerung und Mond.", "Times in the device's local time. Tap a row for twilight and moon."},
};

static double breite = 51.16, laenge = 10.45;
static char ortname[96] = "";
static int versatz = 0;             /* Tage ab heute */
static int gewaehlt = -1;
static Liste *ort;
static char entwurf[MAX_LAENGE];

static void zeichne(void);

/* ---------- Astronomie ---------- */

#define PI 3.14159265358979323846
#define RAD (PI / 180.0)

static double julian(int j, int m, int t)
{
    int a = (14 - m) / 12, y = j + 4800 - a, mo = m + 12 * a - 3;
    return t + (153 * mo + 2) / 5 + 365L * y + y / 4 - y / 100 + y / 400 - 32045 - 0.5;
}

typedef struct {
    int gueltig;            /* 0 normal, 1 Polartag, -1 Polarnacht */
    double auf, unter;      /* Stunden UTC */
    double daemm_auf, daemm_unter;
    double transit;
} Sonnentag;

static double frac(double x) { return x - floor(x); }

static void sonne_rechnen(double jd, Sonnentag *s)
{
    double n = jd - 2451545.0 + 0.0008;
    double js = n - laenge / 360.0;
    double M = fmod(357.5291 + 0.98560028 * js, 360.0);
    double C = 1.9148 * sin(M * RAD) + 0.02 * sin(2 * M * RAD) + 0.0003 * sin(3 * M * RAD);
    double L = fmod(M + C + 180 + 102.9372, 360.0);
    double jt = 2451545.0 + js + 0.0053 * sin(M * RAD) - 0.0069 * sin(2 * L * RAD);
    double dekl = asin(sin(L * RAD) * sin(23.44 * RAD));
    double cosw = (sin(-0.83 * RAD) - sin(breite * RAD) * sin(dekl)) / (cos(breite * RAD) * cos(dekl));
    double cosd = (sin(-6.0 * RAD) - sin(breite * RAD) * sin(dekl)) / (cos(breite * RAD) * cos(dekl));
    double w, wd;
    s->transit = frac(jt + 0.5) * 24;
    if (cosw <= -1) { s->gueltig = 1; return; }
    if (cosw >= 1) { s->gueltig = -1; return; }
    s->gueltig = 0;
    w = acos(cosw) / RAD;
    s->auf = frac(jt - w / 360.0 + 0.5) * 24;
    s->unter = frac(jt + w / 360.0 + 0.5) * 24;
    if (cosd <= -1) { s->daemm_auf = s->auf; s->daemm_unter = s->unter; }
    else if (cosd >= 1) { s->daemm_auf = s->auf; s->daemm_unter = s->unter; }
    else { wd = acos(cosd) / RAD; s->daemm_auf = frac(jt - wd / 360.0 + 0.5) * 24; s->daemm_unter = frac(jt + wd / 360.0 + 0.5) * 24; }
}

/* Mondalter in Tagen seit Neumond, 0 bis 29,53 */
static double mondalter(double jd)
{
    double s = 29.530588853;
    double a = fmod(jd - 2451550.1, s);
    return a < 0 ? a + s : a;
}

static void tag_datum(int versatz_tage, struct tm *t)
{
    time_t s = time(NULL) + (time_t)versatz_tage * 86400;
    *t = *localtime(&s);
}

static double lokal(double utc, struct tm *t)
{
    /* Versatz der Systemzeit an jenem Tag, samt Sommerzeit */
    struct tm m = *t;
    time_t s;
    m.tm_hour = 12; m.tm_min = 0; m.tm_sec = 0; m.tm_isdst = -1;
    s = mktime(&m);
    m = *localtime(&s);
    utc += m.tm_gmtoff / 3600.0;
    while (utc < 0) utc += 24;
    while (utc >= 24) utc -= 24;
    return utc;
}

static void uhr(double h, char *aus, int n)
{
    int m = (int)(h * 60 + 0.5);
    snprintf(aus, n, "%02d:%02d", (m / 60) % 24, m % 60);
}

static void dauer(double a, double u, char *aus, int n)
{
    double d = u - a;
    int m;
    if (d < 0) d += 24;
    m = (int)(d * 60 + 0.5);
    snprintf(aus, n, "%d:%02dh", m / 60, m % 60);
}

/* ---------- Ort ---------- */

static void ort_laden(void)
{
    char b[32], l[32];
    liste_laden(ort, DATEI);
    if (ort->anzahl == 0) { snprintf(ortname, sizeof ortname, "%s", T("Mitte Deutschlands")); return; }
    feld(ort->zeile[0], 0, b, sizeof b); feld(ort->zeile[0], 1, l, sizeof l);
    feld(ort->zeile[0], 2, ortname, sizeof ortname);
    { char *p; while ((p = strchr(b, ','))) *p = '.'; while ((p = strchr(l, ','))) *p = '.'; }
    breite = atof(b); laenge = atof(l);
    if (breite > 89) breite = 89; if (breite < -89) breite = -89;
}

static void ort_fertig(void)
{
    if (ort->anzahl == 0) liste_anhaengen(ort, entwurf); else liste_setzen(ort, 0, entwurf);
    liste_speichern(ort, DATEI);
    ort_laden();
    zeichne();
}

static const char *ORT_FELDER[] = { "#Breite (Grad, Nord positiv)", "#Länge (Grad, Ost positiv)", "Ortsname" };

static void k_ort(void)
{
    if (ort->anzahl) snprintf(entwurf, sizeof entwurf, "%s", ort->zeile[0]);
    else snprintf(entwurf, sizeof entwurf, "%.2f\t%.2f\t%s", breite, laenge, ortname);
    ui_formular(ORT_FELDER, 3, entwurf, sizeof entwurf, ort_fertig);
}

static void k_heute(void)   { versatz = 0; gewaehlt = -1; zeichne(); }
static void k_zurueck(void) { versatz -= TAGE; gewaehlt = -1; zeichne(); }
static void k_weiter(void)  { versatz += TAGE; gewaehlt = -1; zeichne(); }

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe[5] = { { "Zurück", k_ende }, { "Ort", k_ort }, { "Heute", k_heute }, { "<", k_zurueck }, { ">", k_weiter } };

/* ---------- Zeichnen ---------- */

static const char *WT[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    struct tm t;
    Sonnentag s;
    double jd, alter;
    char links[96], rechts[96], a[8], u[8], d[16];
    int sp = ui_spalte_rechts();
    tag_datum(versatz + i, &t);
    jd = julian(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    sonne_rechnen(jd, &s);
    alter = mondalter(jd + 0.5);
    if (s.gueltig == 0) {
        uhr(lokal(s.auf, &t), a, sizeof a); uhr(lokal(s.unter, &t), u, sizeof u);
        dauer(s.auf, s.unter, d, sizeof d);
        snprintf(links, sizeof links, "%s %02d.%02d.   %s - %s", T(WT[t.tm_wday]), t.tm_mday, t.tm_mon + 1, a, u);
    } else {
        snprintf(links, sizeof links, "%s %02d.%02d.   %s", T(WT[t.tm_wday]), t.tm_mday, t.tm_mon + 1,
                 T(s.gueltig > 0 ? "Polartag" : "Polarnacht"));
        d[0] = 0;
    }
    {
        int proz = (int)((1 - cos(2 * PI * alter / 29.530588853)) / 2 * 100 + 0.5);
        snprintf(rechts, sizeof rechts, "%s  %d%%%s", d, proz, alter < 14.77 ? "+" : "-");
    }
    if (versatz + i == 0) { ui_fett(x, y, b - sp, h, links, ALIGN_LEFT); ui_fett(x + b - sp, y, sp, h, rechts, ALIGN_RIGHT); }
    else { ui_text(x, y, b - sp, h, links, ALIGN_LEFT); ui_klein(x + b - sp, y, sp, h, rechts, ALIGN_RIGHT); }
}

static void zeichne(void)
{
    char titel[160];
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), rand = ui_rand();
    snprintf(titel, sizeof titel, T("%s  %.2f° %.2f°"), ortname, breite, laenge);
    ui_seite(titel, NULL, TAGE, 0, zeile_zeichnen, knoepfe, 5);
    if (gewaehlt >= 0) {
        struct tm t; Sonnentag s; double jd, alter; char a[8], u[8], da[8], du[8], d[16], z[160];
        int y = zh + TAGE * zh + zh / 4;
        tag_datum(versatz + gewaehlt, &t);
        jd = julian(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
        sonne_rechnen(jd, &s);
        alter = mondalter(jd + 0.5);
        if (s.gueltig == 0) {
            uhr(lokal(s.auf, &t), a, sizeof a); uhr(lokal(s.unter, &t), u, sizeof u);
            uhr(lokal(s.daemm_auf, &t), da, sizeof da); uhr(lokal(s.daemm_unter, &t), du, sizeof du);
            dauer(s.auf, s.unter, d, sizeof d);
            snprintf(z, sizeof z, T("Auf %s  Unter %s"), a, u);
            ui_fett(rand, y, b - 2 * rand, zh, z, ALIGN_LEFT); y += zh * 3 / 4;
            snprintf(z, sizeof z, T("Tag %s  Dämmerung %s-%s"), d, da, du);
            ui_text(rand, y, b - 2 * rand, zh, z, ALIGN_LEFT); y += zh * 3 / 4;
        }
        {
            int proz = (int)((1 - cos(2 * PI * alter / 29.530588853)) / 2 * 100 + 0.5);
            if (alter < 1 || alter > 28.5) snprintf(z, sizeof z, "%s", T("Neumond"));
            else if (alter > 13.8 && alter < 15.8) snprintf(z, sizeof z, "%s", T("Vollmond"));
            else snprintf(z, sizeof z, T(alter < 14.77 ? "Mond %d%% zunehmend" : "Mond %d%% abnehmend"), proz);
            ui_text(rand, y, b - 2 * rand, zh, z, ALIGN_LEFT);
        }
    } else {
        ui_klein(rand, h - zh * 5 / 4 - zh, b - 2 * rand, zh,
                 T("Zeiten in Ortszeit des Geräts. Antippen zeigt Dämmerung und Mond."), ALIGN_LEFT);
    }
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k = ui_knopf_bei(x, y, 5), i;
    if (k >= 0) { knoepfe[k].tun(); return 1; }
    i = ui_zeile_bei(y, 0, TAGE);
    if (i >= 0) { gewaehlt = i; zeichne(); return 1; }
    return 0;
}

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        ort = liste_neu();
        ort_laden();
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (p1 == IV_KEY_PREV) { k_zurueck(); return 1; }
        if (p1 == IV_KEY_NEXT) { k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) CloseApp();
        return 0;
    case EVT_EXIT: liste_frei(ort); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

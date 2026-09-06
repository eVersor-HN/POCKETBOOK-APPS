/* Wörter raten - Galgenmännchen und Buchstabensalat.
 *
 * Wortlisten liegen in /mnt/ext1/Daten/woerter_de.txt und woerter_en.txt,
 * ein Wort je Zeile. Genommen wird die Liste zur Gerätesprache; fehlt die
 * Datei, gibt es einen kleinen eingebauten Vorrat.
 *
 * Galgen: Das Wort steht als Striche da, unten eine Tastatur mit allen
 * Buchstaben; jeder Fehlgriff baut ein Stück Galgen, nach acht ist Schluss.
 * Salat:  Die Buchstaben des Worts stehen durcheinander; »Lösung« zeigt es.
 *
 * Umlaute sind in UTF-8 zwei Byte lang; deshalb wird jedes Wort beim Laden
 * in einzelne Buchstaben zerlegt, nicht in Bytes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define MAX_B 24                     /* Buchstaben je Wort */
#define FEHLER_MAX 8

static const char *SPRACHE[][2] = {
    {"Wörter raten", "Word games"}, {"Galgen", "Hangman"}, {"Salat", "Scramble"}, {"Lösung", "Answer"},
    {"Gewonnen! %d Fehler", "You won! %d wrong"}, {"Verloren. Das Wort war:", "Lost. The word was:"},
    {"Fehler: %d von %d", "Wrong: %d of %d"}, {"Buchstabensalat", "Scramble"},
    {"Welches Wort steckt darin?", "Which word is hidden here?"},
    {"Neu", "New"}, {"Gewonnen %d, verloren %d", "Won %d, lost %d"},
};

static const char *EINGEBAUT_DE[] = {
    "APFEL", "BROT", "WASSER", "FEUER", "KERZE", "LAMPE", "GARTEN", "WALD", "FLUSS", "BERG",
    "HAUS", "FENSTER", "SCHLÜSSEL", "KÜCHE", "MESSER", "GABEL", "BÜCHER", "STRASSE", "BRÜCKE", "WOLKE",
};
static const char *EINGEBAUT_EN[] = {
    "APPLE", "BREAD", "WATER", "FIRE", "CANDLE", "LAMP", "GARDEN", "FOREST", "RIVER", "MOUNTAIN",
    "HOUSE", "WINDOW", "KEY", "KITCHEN", "KNIFE", "FORK", "BOOKS", "STREET", "BRIDGE", "CLOUD",
};

static const char *TASTEN_DE[] = {"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","Ä","Ö","Ü"};
static const char *TASTEN_EN[] = {"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z"};
#define SPALTEN 6

static Liste *woerter;
static const char **tasten;
static int n_tasten;
static int modus = 0;                /* 0 Galgen, 1 Salat */
static char wort[MAX_B][4];          /* Buchstaben des Worts, gross */
static int wort_n = 0;
static int geraten[MAX_B];           /* je Buchstabe: schon aufgedeckt? */
static int benutzt[32];              /* je Taste: schon gedrückt? */
static int fehler = 0, vorbei = 0, gewonnen = 0, gewonnen_n = 0, verloren_n = 0;
static int salat[MAX_B];             /* Reihenfolge der Buchstaben im Salat */
static int salat_gezeigt = 0;
static int tasten_oben, tasten_h, tasten_b;

static void zeichne(void);

/* ---------- Wörter ---------- */

static int buchstabe_lesen(const char *s, char *aus)
{
    unsigned char c = (unsigned char)s[0];
    int len = c >= 0xE0 ? 3 : (c >= 0xC0 ? 2 : 1);
    memcpy(aus, s, len); aus[len] = 0;
    if (len == 1 && aus[0] >= 'a' && aus[0] <= 'z') aus[0] -= 32;
    if (len == 2 && aus[0] == (char)0xC3) {
        if (aus[1] == (char)0xA4) aus[1] = (char)0x84;
        if (aus[1] == (char)0xB6) aus[1] = (char)0x96;
        if (aus[1] == (char)0xBC) aus[1] = (char)0x9C;
    }
    return len;
}

static int zerlegen(const char *s)
{
    int n = 0, i;
    while (*s && n < MAX_B) {
        s += buchstabe_lesen(s, wort[n]);
        /* Nur Buchstaben, die auf der Tastatur liegen */
        for (i = 0; i < n_tasten; i++) if (strcmp(tasten[i], wort[n]) == 0) break;
        if (i == n_tasten) return 0;
        n++;
    }
    return n;
}

static void neues_wort(void)
{
    int versuche = 0, i, j;
    do {
        const char *w;
        if (woerter->anzahl > 0) w = woerter->zeile[rand() % woerter->anzahl];
        else if (sprache_englisch()) w = EINGEBAUT_EN[rand() % 20];
        else w = EINGEBAUT_DE[rand() % 20];
        wort_n = zerlegen(w);
    } while ((wort_n < 3 || wort_n > 16) && ++versuche < 200);
    if (wort_n < 3) { wort_n = zerlegen(sprache_englisch() ? "WATER" : "WASSER"); }
    memset(geraten, 0, sizeof geraten);
    memset(benutzt, 0, sizeof benutzt);
    fehler = 0; vorbei = 0; gewonnen = 0; salat_gezeigt = 0;
    for (i = 0; i < wort_n; i++) salat[i] = i;
    for (i = wort_n - 1; i > 0; i--) { j = rand() % (i + 1); int h = salat[i]; salat[i] = salat[j]; salat[j] = h; }
    /* Ein Salat, der das Wort selbst ist, wäre keiner */
    for (i = 0; i < wort_n; i++) if (salat[i] != i) break;
    if (i == wort_n && wort_n > 1) { int h = salat[0]; salat[0] = salat[1]; salat[1] = h; }
}

static void taste(int k)
{
    int i, treffer = 0, offen = 0;
    if (vorbei || benutzt[k]) return;
    benutzt[k] = 1;
    for (i = 0; i < wort_n; i++) if (strcmp(wort[i], tasten[k]) == 0) { geraten[i] = 1; treffer = 1; }
    if (!treffer) fehler++;
    for (i = 0; i < wort_n; i++) if (!geraten[i]) offen++;
    if (offen == 0) { vorbei = 1; gewonnen = 1; gewonnen_n++; }
    else if (fehler >= FEHLER_MAX) { vorbei = 1; verloren_n++; }
}

/* ---------- Zeichnen ---------- */

static ifont *f_wort;

static void galgen_zeichnen(int x, int y, int h)
{
    /* x, y links unten; Bauteile nach Fehlerzahl */
    int w = h * 2 / 3, d = 4;
    if (fehler >= 1) FillArea(x, y - d, w, d, BLACK);                       /* Boden */
    if (fehler >= 2) FillArea(x + w / 5, y - h, d, h, BLACK);               /* Pfosten */
    if (fehler >= 3) FillArea(x + w / 5, y - h, w * 3 / 5, d, BLACK);       /* Balken */
    if (fehler >= 4) FillArea(x + w * 4 / 5 - d, y - h, d, h / 6, BLACK);   /* Seil */
    if (fehler >= 5) { int r = h / 12, i; for (i = r - 3; i <= r; i++) DrawCircle(x + w * 4 / 5 - d / 2, y - h + h / 6 + r, i, BLACK); } /* Kopf */
    if (fehler >= 6) FillArea(x + w * 4 / 5 - d, y - h + h / 6 + h / 6, d, h / 3, BLACK);  /* Rumpf */
    if (fehler >= 7) { DrawLine(x + w * 4 / 5, y - h + h / 3 + 4, x + w * 4 / 5 - h / 8, y - h + h / 2, BLACK);
                       DrawLine(x + w * 4 / 5, y - h + h / 3 + 4, x + w * 4 / 5 + h / 8, y - h + h / 2, BLACK); }  /* Arme */
    if (fehler >= 8) { DrawLine(x + w * 4 / 5, y - h + h / 2 + h / 6, x + w * 4 / 5 - h / 8, y - h / 6, BLACK);
                       DrawLine(x + w * 4 / 5, y - h + h / 2 + h / 6, x + w * 4 / 5 + h / 8, y - h / 6, BLACK); }  /* Beine */
}

static void wort_zeigen(int y, int alles)
{
    char zeile[MAX_B * 4 + MAX_B];
    int i, k = 0;
    for (i = 0; i < wort_n; i++) {
        if (i) zeile[k++] = ' ';
        if (geraten[i] || alles) { strcpy(zeile + k, wort[i]); k += strlen(wort[i]); }
        else zeile[k++] = '_';
    }
    zeile[k] = 0;
    SetFont(f_wort, BLACK);
    DrawTextRect(0, y, ui_breite(), ui_zeilenhoehe() * 3 / 2, zeile, ALIGN_CENTER | VALIGN_MIDDLE);
}

static void galgen_ansicht(void)
{
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), rand = ui_rand(), i, reihen;
    char t[96];
    static Knopf kn[4] = { { "Zurück", 0 }, { "Neu", 0 }, { "Lösung", 0 }, { "Salat", 0 } };
    snprintf(t, sizeof t, T("Gewonnen %d, verloren %d"), gewonnen_n, verloren_n);
    ui_seite(t, NULL, 0, 0, NULL, kn, 4);
    galgen_zeichnen(rand * 2, zh * 6, zh * 4);
    snprintf(t, sizeof t, T("Fehler: %d von %d"), fehler, FEHLER_MAX);
    ui_klein(b / 2, zh * 2, b / 2 - rand, zh, t, ALIGN_RIGHT);
    wort_zeigen(zh * 6 + zh / 2, vorbei);
    if (vorbei) {
        if (gewonnen) snprintf(t, sizeof t, T("Gewonnen! %d Fehler"), fehler);
        else snprintf(t, sizeof t, "%s", T("Verloren. Das Wort war:"));
        ui_fett(rand, zh * 8, b - 2 * rand, zh, t, ALIGN_CENTER);
    }
    /* Tastatur */
    reihen = (n_tasten + SPALTEN - 1) / SPALTEN;
    tasten_b = (b - 2 * rand) / SPALTEN;
    tasten_h = zh * 5 / 4;
    tasten_oben = h - zh * 5 / 4 - reihen * tasten_h - zh / 4;
    for (i = 0; i < n_tasten; i++) {
        int x = rand + (i % SPALTEN) * tasten_b, y = tasten_oben + (i / SPALTEN) * tasten_h;
        DrawRect(x + 3, y + 3, tasten_b - 6, tasten_h - 6, benutzt[i] ? LGRAY : BLACK);
        if (benutzt[i]) ui_klein(x, y, tasten_b, tasten_h, tasten[i], ALIGN_CENTER);
        else ui_fett(x, y, tasten_b, tasten_h, tasten[i], ALIGN_CENTER);
    }
    ui_zeigen();
}

static void salat_ansicht(void)
{
    int b = ui_breite(), zh = ui_zeilenhoehe(), rand = ui_rand(), i, k = 0;
    char zeile[MAX_B * 4 + MAX_B];
    static Knopf kn[4] = { { "Zurück", 0 }, { "Neu", 0 }, { "Lösung", 0 }, { "Galgen", 0 } };
    ui_seite("Buchstabensalat", NULL, 0, 0, NULL, kn, 4);
    ui_text(rand, zh * 2, b - 2 * rand, zh, T("Welches Wort steckt darin?"), ALIGN_CENTER);
    for (i = 0; i < wort_n; i++) { if (i) zeile[k++] = ' '; strcpy(zeile + k, wort[salat[i]]); k += strlen(wort[salat[i]]); }
    zeile[k] = 0;
    SetFont(f_wort, BLACK);
    DrawTextRect(0, zh * 4, b, zh * 2, zeile, ALIGN_CENTER | VALIGN_MIDDLE);
    if (salat_gezeigt) wort_zeigen(zh * 8, 1);
    ui_zeigen();
}

static void zeichne(void) { if (modus) salat_ansicht(); else galgen_ansicht(); }

static int tippen(int x, int y)
{
    int k = ui_knopf_bei(x, y, 4);
    if (k == 0) { CloseApp(); return 1; }
    if (k == 1) { neues_wort(); zeichne(); return 1; }
    if (k == 2) { if (modus) salat_gezeigt = 1; else { if (!vorbei) { vorbei = 1; verloren_n++; } } zeichne(); return 1; }
    if (k == 3) { modus = !modus; neues_wort(); zeichne(); return 1; }
    if (!modus && y >= tasten_oben && y < tasten_oben + ((n_tasten + SPALTEN - 1) / SPALTEN) * tasten_h) {
        int sp = (x - ui_rand()) / tasten_b, re = (y - tasten_oben) / tasten_h, i = re * SPALTEN + sp;
        if (sp >= 0 && sp < SPALTEN && i >= 0 && i < n_tasten) { taste(i); zeichne(); return 1; }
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
        srand((unsigned)time(NULL));
        f_wort = OpenFont(DEFAULTFONTB, ui_zeilenhoehe() * 3 / 4, 1);
        if (sprache_englisch()) { tasten = TASTEN_EN; n_tasten = 26; } else { tasten = TASTEN_DE; n_tasten = 29; }
        woerter = liste_neu();
        liste_laden(woerter, sprache_englisch() ? "woerter_en.txt" : "woerter_de.txt");
        neues_wort();
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS: if (p1 == IV_KEY_BACK) CloseApp(); return 0;
    case EVT_EXIT: liste_frei(woerter); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

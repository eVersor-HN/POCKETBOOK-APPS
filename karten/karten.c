/* Karteikarten - Lernen mit wachsenden Abständen.
 *
 * Kartensätze liegen in /mnt/ext1/Daten/karten/, eine Datei je Satz, je
 * Zeile »Frage  Antwort« (Tabulator). Der Dateiname ohne .txt ist der Name
 * des Satzes. Eigene Sätze lassen sich am Rechner in jedem Editor anlegen.
 *
 * Wer eine Karte weiß, schiebt sie eine Stufe höher; die Karte kommt dann
 * nach 1, 2, 4, 8, 16, 32 Tagen wieder. Wer sie nicht weiß, setzt sie auf
 * Stufe 0 zurück, und sie kommt noch in derselben Runde erneut.
 *
 * Der Lernstand steht in /mnt/ext1/Daten/karten_stand.txt:
 *     Satz  Nummer  Stufe  Fällig
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define ORDNER DATEN_ORDNER "/karten"
#define STAND  "karten_stand.txt"
#define MAX_SAETZE 64

static const char *SPRACHE[][2] = {
    {"Karteikarten", "Flashcards"}, {"Kartensatz wählen", "Choose a card set"},
    {"Antwort", "Answer"}, {"Gewusst", "Knew it"}, {"Nochmal", "Again"}, {"Sätze", "Sets"},
    {"%s: %d fällig von %d", "%s: %d due of %d"}, {"Alle fällig lernen", "Study all due"},
    {"Nichts fällig. Nächste Karte am %s.", "Nothing due. Next card on %s."},
    {"Üben", "Practise"}, {"Runde fertig: %d gewusst, %d nochmal", "Round done: %d known, %d again"},
    {"Keine Kartensätze gefunden. Sie gehören nach Daten/karten/, eine Datei je Satz, je Zeile »Frage<Tab>Antwort«.",
     "No card sets found. They belong in Daten/karten/, one file per set, each line »question<Tab>answer«."},
    {"Stufe %d", "Level %d"}, {"Frage", "Question"},
};

static const int ABSTAND[] = {1, 2, 4, 8, 16, 32, 64};
#define STUFEN 7

static char saetze[MAX_SAETZE][96];
static const char *satz_namen[MAX_SAETZE];
static int n_saetze = 0;
static char satz[96] = "";
static Liste *karten, *stand;
static int reihe[MAX_ZEILEN], reihe_n = 0, pos = 0;
static int gezeigt = 0, gewusst_n = 0, nochmal_n = 0;
static int alle_ueben = 0;
static char heute_s[32];

static void zeichne(void);

/* ---------- Sätze und Stand ---------- */

static int vergleich_namen(const void *a, const void *b) { return strcmp(*(const char **)a, *(const char **)b); }

static void saetze_suchen(void)
{
    DIR *d = opendir(ORDNER);
    struct dirent *e;
    n_saetze = 0;
    if (!d) return;
    while ((e = readdir(d)) && n_saetze < MAX_SAETZE) {
        int l = strlen(e->d_name);
        if (l > 4 && strcmp(e->d_name + l - 4, ".txt") == 0) {
            snprintf(saetze[n_saetze], 96, "%.*s", l - 4, e->d_name);
            satz_namen[n_saetze] = saetze[n_saetze];
            n_saetze++;
        }
    }
    closedir(d);
    if (n_saetze > 1) qsort(satz_namen, n_saetze, sizeof(char *), vergleich_namen);
}

/* Zeile im Stand für Karte nr des aktuellen Satzes, oder -1 */
static int stand_index(int nr)
{
    int i;
    char s[96], n[16];
    for (i = 0; i < stand->anzahl; i++) {
        feld(stand->zeile[i], 0, s, sizeof s);
        if (strcmp(s, satz) != 0) continue;
        feld(stand->zeile[i], 1, n, sizeof n);
        if (atoi(n) == nr) return i;
    }
    return -1;
}

static void stand_lesen(int nr, int *stufe, char *faellig, int n)
{
    int i = stand_index(nr);
    char s[16];
    *stufe = 0; faellig[0] = 0;
    if (i < 0) return;
    feld(stand->zeile[i], 2, s, sizeof s); *stufe = atoi(s);
    feld(stand->zeile[i], 3, faellig, n);
}

static void stand_setzen(int nr, int stufe)
{
    int i = stand_index(nr);
    char zeile[MAX_LAENGE], f[32];
    if (stufe < 0) stufe = 0;
    if (stufe >= STUFEN) stufe = STUFEN - 1;
    datum_plus(heute_s, ABSTAND[stufe], f, sizeof f);
    snprintf(zeile, sizeof zeile, "%s\t%d\t%d\t%s", satz, nr, stufe, f);
    if (i < 0) liste_anhaengen(stand, zeile); else liste_setzen(stand, i, zeile);
    liste_speichern(stand, STAND);
}

static int faellig(int nr)
{
    int stufe;
    char f[32];
    stand_lesen(nr, &stufe, f, sizeof f);
    return !f[0] || tage_bis(f) <= 0;
}

static void mischen(int *a, int n)
{
    int i, j, h;
    for (i = n - 1; i > 0; i--) { j = rand() % (i + 1); h = a[i]; a[i] = a[j]; a[j] = h; }
}

static void runde_bauen(void)
{
    int i;
    reihe_n = 0;
    for (i = 0; i < karten->anzahl; i++) if (alle_ueben || faellig(i)) reihe[reihe_n++] = i;
    mischen(reihe, reihe_n);
    pos = 0; gezeigt = 0; gewusst_n = 0; nochmal_n = 0;
}

static void satz_laden(const char *name)
{
    char pfad[160];
    snprintf(satz, sizeof satz, "%s", name);
    snprintf(pfad, sizeof pfad, "karten/%s.txt", name);
    liste_laden(karten, pfad);
    alle_ueben = 0;
    runde_bauen();
}

static void naechste_faellig(char *aus, int n)
{
    int i, best = 99999, stufe, t;
    char f[32];
    aus[0] = 0;
    for (i = 0; i < karten->anzahl; i++) {
        stand_lesen(i, &stufe, f, sizeof f);
        t = tage_bis(f);
        if (t < best) { best = t; snprintf(aus, n, "%s", f); }
    }
}

/* ---------- Knoepfe ---------- */

static void satz_gewaehlt(int i)
{
    if (i >= 0) satz_laden(satz_namen[i]);
    zeichne();
}

static void k_saetze(void)
{
    saetze_suchen();
    if (n_saetze == 0) { zeichne(); return; }
    ui_wahl("Kartensatz wählen", satz_namen, n_saetze, satz_gewaehlt);
}

static void k_antwort(void) { if (pos < reihe_n) { gezeigt = 1; zeichne(); } }

static void weiter_nach(int gewusst)
{
    int stufe, nr;
    char f[32];
    if (pos >= reihe_n || !gezeigt) return;
    nr = reihe[pos];
    stand_lesen(nr, &stufe, f, sizeof f);
    if (gewusst) { stand_setzen(nr, stufe + 1); gewusst_n++; pos++; }
    else {
        stand_setzen(nr, 0); nochmal_n++;
        /* ans Ende der Runde stellen */
        if (reihe_n < MAX_ZEILEN) { reihe[reihe_n++] = nr; }
        pos++;
    }
    gezeigt = 0;
    zeichne();
}

static void k_gewusst(void) { weiter_nach(1); }
static void k_nochmal(void) { weiter_nach(0); }
static void k_trotzdem(void) { alle_ueben = 1; runde_bauen(); zeichne(); }

static void k_ende(void) { CloseApp(); }
static Knopf kn[5] = { { "Zurück", k_ende }, { "Antwort", k_antwort }, { "Gewusst", k_gewusst }, { "Nochmal", k_nochmal }, { "Sätze", k_saetze } };
static Knopf kn_leer[3] = { { "Zurück", k_ende }, { "Üben", k_trotzdem }, { "Sätze", k_saetze } };
static Knopf kn_keine[2] = { { "Zurück", k_ende }, { "Sätze", k_saetze } };

/* ---------- Zeichnen ---------- */

static ifont *f_karte;

static void zeichne(void)
{
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), rand = ui_rand(), i, n_faellig = 0;
    char t[192], frage[MAX_LAENGE], antwort[MAX_LAENGE * 4];

    if (!satz[0] || karten->anzahl == 0) {
        ui_seite("Karteikarten", NULL, 0, 0, NULL, kn_keine, 2);
        ui_text(rand, zh * 2, b - 2 * rand, zh * 4, T(n_saetze ? "Kartensatz wählen" :
                "Keine Kartensätze gefunden. Sie gehören nach Daten/karten/, eine Datei je Satz, je Zeile »Frage<Tab>Antwort«."), ALIGN_LEFT);
        ui_zeigen();
        return;
    }
    for (i = 0; i < karten->anzahl; i++) if (faellig(i)) n_faellig++;
    snprintf(t, sizeof t, T("%s: %d fällig von %d"), satz, n_faellig, karten->anzahl);

    if (pos >= reihe_n) {
        char f[32];
        ui_seite(t, NULL, 0, 0, NULL, kn_leer, 3);
        if (reihe_n > 0) { snprintf(t, sizeof t, T("Runde fertig: %d gewusst, %d nochmal"), gewusst_n, nochmal_n); ui_fett(rand, zh * 2, b - 2 * rand, zh * 2, t, ALIGN_CENTER); }
        naechste_faellig(f, sizeof f);
        snprintf(t, sizeof t, T("Nichts fällig. Nächste Karte am %s."), f[0] ? f : "-");
        ui_text(rand, zh * 4, b - 2 * rand, zh * 2, t, ALIGN_CENTER);
        ui_zeigen();
        return;
    }
    ui_seite(t, NULL, 0, 0, NULL, kn, 5);
    feld(karten->zeile[reihe[pos]], 0, frage, sizeof frage);
    feld(karten->zeile[reihe[pos]], 1, antwort, sizeof antwort);
    {
        int stufe; char f[32];
        stand_lesen(reihe[pos], &stufe, f, sizeof f);
        snprintf(t, sizeof t, "%d / %d   %s", pos + 1, reihe_n, "");
        ui_klein(rand, zh + zh / 4, b / 2, zh * 2 / 3, t, ALIGN_LEFT);
        snprintf(t, sizeof t, T("Stufe %d"), stufe);
        ui_klein(b / 2, zh + zh / 4, b / 2 - rand, zh * 2 / 3, t, ALIGN_RIGHT);
    }
    DrawRect(rand, zh * 2, b - 2 * rand, h / 2 - zh * 2, BLACK);
    SetFont(f_karte, BLACK);
    DrawTextRect(rand * 2, zh * 2, b - 4 * rand, h / 2 - zh * 2, frage, ALIGN_CENTER | VALIGN_MIDDLE);
    if (gezeigt) {
        DrawLine(rand, h / 2 + zh / 2, b - rand, h / 2 + zh / 2, LGRAY);
        ui_text(rand * 2, h / 2 + zh / 2, b - 4 * rand, h - h / 2 - zh / 2 - zh * 5 / 4 - zh / 4, antwort, ALIGN_CENTER);
    }
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k;
    if (!satz[0] || karten->anzahl == 0) { k = ui_knopf_bei(x, y, 2); if (k >= 0) kn_keine[k].tun(); return 1; }
    if (pos >= reihe_n) { k = ui_knopf_bei(x, y, 3); if (k >= 0) kn_leer[k].tun(); return 1; }
    k = ui_knopf_bei(x, y, 5);
    if (k >= 0) { kn[k].tun(); return 1; }
    /* Tipp auf die Karte deckt die Antwort auf */
    if (y > ui_zeilenhoehe() * 2 && !gezeigt) { k_antwort(); return 1; }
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
        heute(heute_s, sizeof heute_s);
        f_karte = OpenFont(DEFAULTFONTB, ui_zeilenhoehe() * 55 / 100, 1);
        karten = liste_neu(); stand = liste_neu();
        liste_laden(stand, STAND);
        saetze_suchen();
        if (n_saetze == 1) { satz_laden(satz_namen[0]); zeichne(); }
        else if (n_saetze > 1) { zeichne(); ui_wahl("Kartensatz wählen", satz_namen, n_saetze, satz_gewaehlt); }
        else zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS: if (p1 == IV_KEY_BACK) CloseApp(); return 0;
    case EVT_EXIT: liste_frei(karten); liste_frei(stand); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

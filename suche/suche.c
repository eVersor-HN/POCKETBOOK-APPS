/* Suche - Bücher in der Bibliothek finden und oeffnen.
 *
 * Grundlage ist ein Verzeichnis, das am Rechner gebaut und mitkopiert wird:
 * /mnt/ext1/Daten/buchindex.txt, je Zeile ein Buch, Felder durch Tabulator:
 * Autor, Titel, Thema, Pfad.
 *
 * Das behebt die groesste Schwaeche des Lesers: Er kann nicht nach Autor oder
 * Stichwort ueber den ganzen Bestand suchen. Diese App sucht in allen Feldern
 * zugleich und oeffnet das gefundene Buch unmittelbar.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "buchindex.txt"

static Liste *alle;
static Liste *sicht;
static int    zeiger[MAX_ZEILEN];
static char   suche[128] = "";
static int    erste = 0;
static int    gewaehlt = -1;
static int    ansicht = 0;      /* 0 Liste, 1 Einzelansicht */

static void zeichne(void);

/* ---------- Suche ---------- */

/* Sucht alle Woerter der Anfrage, unabhaengig von der Reihenfolge:
 * "grimm märchen" findet auch "Märchen der Brüder Grimm". */
static int passt(const char *zeile, const char *anfrage)
{
    char rest[128], *wort, *speicher = NULL;
    if (!anfrage[0]) return 1;
    snprintf(rest, sizeof(rest), "%s", anfrage);
    wort = strtok_r(rest, " ", &speicher);
    while (wort) {
        if (!enthaelt(zeile, wort)) return 0;
        wort = strtok_r(NULL, " ", &speicher);
    }
    return 1;
}

static void sicht_bauen(void)
{
    int i;
    for (i = 0; i < sicht->anzahl; i++) free(sicht->zeile[i]);
    sicht->anzahl = 0;
    if (!suche[0]) { erste = 0; return; }
    for (i = 0; i < alle->anzahl && sicht->anzahl < 500; i++) {
        if (!passt(alle->zeile[i], suche)) continue;
        zeiger[sicht->anzahl] = i;
        liste_anhaengen(sicht, alle->zeile[i]);
    }
    if (erste >= sicht->anzahl) erste = 0;
}

/* ---------- Knoepfe ---------- */

static void suche_gesetzt(char *text)
{
    snprintf(suche, sizeof(suche), "%s", text ? text : "");
    kuerzen(suche);
    erste = 0;
    sicht_bauen();
    zeichne();
}

static void k_suchen(void)  { ui_eingabe("Autor, Titel oder Stichwort", suche, suche_gesetzt); }
static void k_liste(void)   { ansicht = 0; gewaehlt = -1; zeichne(); }

static void k_oeffnen(void)
{
    char pfad[MAX_LAENGE], voll[MAX_LAENGE];
    if (gewaehlt < 0) return;
    feld(alle->zeile[gewaehlt], 3, pfad, sizeof(pfad));
    if (!pfad[0]) { ui_hinweis("Zu diesem Eintrag ist kein Pfad hinterlegt."); return; }
    if (pfad[0] == '/') snprintf(voll, sizeof(voll), "%s", pfad);
    else snprintf(voll, sizeof(voll), T("/mnt/ext1/%s"), pfad);
    /* Rueckwaertsschraegstriche aus der Windows-Schreibweise wandeln */
    { char *p; for (p = voll; *p; p++) if (*p == '\\') *p = '/'; }
    OpenBook(voll, "", 0);
}

static void k_zurueck(void)
{
    int p = ui_zeilen_je_seite();
    erste -= p; if (erste < 0) erste = 0;
    zeichne();
}

static void k_weiter(void)
{
    int p = ui_zeilen_je_seite();
    if (erste + p < sicht->anzahl) erste += p;
    zeichne();
}

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_liste[4] = {
    { "Zurück", k_ende }, { "Suchen", k_suchen }, { "<", k_zurueck }, { ">", k_weiter }
};
static Knopf knoepfe_einzeln[2] = {
    { "Zurück", k_liste }, { "Buch öffnen", k_oeffnen }
};

/* ---------- Zeichnen ---------- */

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    char autor[MAX_LAENGE], titel[MAX_LAENGE], thema[MAX_LAENGE];
    feld(sicht->zeile[i], 0, autor, sizeof(autor));
    feld(sicht->zeile[i], 1, titel, sizeof(titel));
    feld(sicht->zeile[i], 2, thema, sizeof(thema));
    ui_text(x, y, b, h * 3 / 5, titel[0] ? titel : autor, ALIGN_LEFT);
    {
        char unten[MAX_LAENGE];
        if (autor[0] && titel[0]) snprintf(unten, sizeof(unten), "%s  |  %s", autor, thema);
        else snprintf(unten, sizeof(unten), "%s", thema);
        ui_klein(x, y + h * 3 / 5, b, h * 2 / 5, unten, ALIGN_LEFT);
    }
}

static void einzelansicht(void)
{
    int b = ui_breite(), z = ui_zeilenhoehe(), y;
    char autor[MAX_LAENGE], titel[MAX_LAENGE], thema[MAX_LAENGE], pfad[MAX_LAENGE];
    feld(alle->zeile[gewaehlt], 0, autor, sizeof(autor));
    feld(alle->zeile[gewaehlt], 1, titel, sizeof(titel));
    feld(alle->zeile[gewaehlt], 2, thema, sizeof(thema));
    feld(alle->zeile[gewaehlt], 3, pfad, sizeof(pfad));
    ui_seite("Gefunden", NULL, 0, 0, NULL, knoepfe_einzeln, 2);
    y = z + z / 2;
    ui_klein(ui_rand(), y, b - 2 * ui_rand(), z * 2 / 3, T("Titel"), ALIGN_LEFT);
    ui_text(ui_rand(), y + z * 2 / 3, b - 2 * ui_rand(), z * 2, titel, ALIGN_LEFT);
    y += z * 3;
    ui_klein(ui_rand(), y, b - 2 * ui_rand(), z * 2 / 3, T("Autor"), ALIGN_LEFT);
    ui_text(ui_rand(), y + z * 2 / 3, b - 2 * ui_rand(), z, autor[0] ? autor : "-", ALIGN_LEFT);
    y += z * 2;
    ui_klein(ui_rand(), y, b - 2 * ui_rand(), z * 2 / 3, T("Thema"), ALIGN_LEFT);
    ui_text(ui_rand(), y + z * 2 / 3, b - 2 * ui_rand(), z, thema, ALIGN_LEFT);
    y += z * 2;
    ui_klein(ui_rand(), y, b - 2 * ui_rand(), z, pfad, ALIGN_LEFT);
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[160];
    if (ansicht == 1 && gewaehlt >= 0) { einzelansicht(); return; }
    if (!suche[0]) {
        ui_seite("Bibliothek durchsuchen", NULL, 0, 0, NULL, knoepfe_liste, 4);
        {
            int b = ui_breite(), z = ui_zeilenhoehe();
            char hinweis[512];
            snprintf(hinweis, sizeof(hinweis),
                     "%d Bücher im Verzeichnis.\n\n"
                     "Unten auf »Suchen« tippen und Autor, Titel oder ein Stichwort eingeben. "
                     "Mehrere Wörter dürfen in beliebiger Reihenfolge stehen: "
                     "»grimm märchen« findet auch »Märchen der Brüder Grimm«.\n\n"
                     "Ein Treffer wird angetippt und lässt sich dann unmittelbar öffnen.",
                     alle->anzahl);
            ui_text(ui_rand(), z * 2, b - 2 * ui_rand(), ui_hoehe() - z * 4, hinweis, ALIGN_LEFT);
        }
        ui_zeigen();
        return;
    }
    snprintf(titel, sizeof(titel), T("%s: %d Treffer"), suche, sicht->anzahl);
    ui_seite(titel, sicht->zeile, sicht->anzahl, erste, zeile_zeichnen, knoepfe_liste, 4);
    ui_zeigen();
}

/* ---------- Ereignisse ---------- */

static int tippen(int x, int y)
{
    int k, i;
    int n = (ansicht == 1) ? 2 : 4;
    Knopf *satz = (ansicht == 1) ? knoepfe_einzeln : knoepfe_liste;
    k = ui_knopf_bei(x, y, n);
    if (k >= 0 && k < n) { satz[k].tun(); return 1; }
    if (ansicht == 0 && suche[0]) {
        i = ui_zeile_bei(y, erste, sicht->anzahl);
        if (i >= 0) { gewaehlt = zeiger[i]; ansicht = 1; zeichne(); return 1; }
    }
    return 0;
}


/* Englische Fassung der Beschriftungen; siehe sprache.h */
static const char *SPRACHE[][2] = {
    {"Autor, Titel oder Stichwort", "Author, title or keyword"},
    {"Zu diesem Eintrag ist kein Pfad hinterlegt.", "No path is stored for this entry."},
    {"Buch öffnen", "Open book"},
    {"Zurück zur Liste", "Back to list"},
    {"Gefunden", "Found"},
    {"Titel", "Title"},
    {"Autor", "Author"},
    {"Thema", "Subject"},
    {"Bibliothek durchsuchen", "Search library"},
    {"%d Bücher im Verzeichnis.\n\n", "%d books in the index.\n\n"},
    {"Unten auf »Suchen« tippen und Autor, Titel oder ein Stichwort eingeben.  ", "Tap »Search« below and enter an author, title or keyword.  "},
    {"Mehrere Wörter dürfen in beliebiger Reihenfolge stehen:  ", "Several words may appear in any order:  "},
    {"»grimm märchen« findet auch »Märchen der Brüder Grimm«.\n\n", "»grimm tales« also finds »Tales of the Brothers Grimm«.\n\n"},
    {"Ein Treffer wird angetippt und lässt sich dann unmittelbar öffnen.", "Tap a hit to open the book directly."},
    {"%s: %d Treffer", "%s: %d hits"},
    {"Kein Buchverzeichnis gefunden. Es gehört nach Daten/buchindex.txt.", "No book index found. It belongs in Daten/buchindex.txt."},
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
        if (liste_laden(alle, DATEI) == 0)
            ui_hinweis("Kein Buchverzeichnis gefunden. Es gehört nach Daten/buchindex.txt.");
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

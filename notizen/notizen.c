/* Notizen - kurze Aufzeichnungen auf dem PocketBook, nach Kategorien geordnet.
 *
 * Speichert unter /mnt/ext1/Daten/notizen.txt, je Zeile eine Notiz, Felder
 * durch Tabulator getrennt:
 *
 *     Zeitpunkt  Kategorie  Text  [Geaendert]
 *
 * Der Zeitpunkt (JJJJ-MM-TT HH:MM) wird beim Anlegen gesetzt und bleibt
 * danach stehen; wer eine Notiz aendert, bekommt den Aenderungszeitpunkt
 * als viertes Feld dazu. Neue Notizen stehen oben.
 *
 * Kategorien liegen in notizen_kategorien.txt, eine je Zeile, damit sie auch
 * ohne Notiz bestehen bleiben. Dazu kommt, was in den Notizen selbst steht.
 * Aeltere Dateien mit nur zwei Feldern (Zeitpunkt, Text) werden beim Laden
 * still auf das neue Format gebracht.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI      "notizen.txt"
#define KATEGORIEN "notizen_kategorien.txt"
#define MAX_KAT    64

/* Felder einer Notizzeile */
enum { F_ZEIT, F_KAT, F_TEXT, F_GEAENDERT };

static Liste *notizen;
static Liste *kategorien;

static int erste = 0;              /* erste sichtbare Zeile der Liste */
static int gewaehlt = -1;          /* Index in notizen */
static int ansicht = 0;            /* 0 Liste, 1 Einzelansicht, 2 Kategoriewahl */
static int bearbeite_neu = 0;
static char filter[MAX_KAT] = "";  /* leer: alle Kategorien */

/* Sicht: welche Notizen unter dem Filter zu sehen sind */
static int sicht[MAX_ZEILEN];
static int sicht_n = 0;

/* Wozu die Kategoriewahl gerade offen ist */
enum { W_FILTER, W_NEU, W_UMHAENGEN };
static int wahl_zweck = W_FILTER;
static char kat_neu[MAX_KAT];      /* Kategorie fuer die naechste neue Notiz */

/* Eintraege der Kategoriewahl: erster Eintrag ist »Alle« oder »Ohne« */
static char *wahl_eintrag[MAX_ZEILEN];
static int wahl_n = 0;

static void zeichne(void);

/* ---------- Daten ---------- */

static void speichern(void)
{
    if (!liste_speichern(notizen, DATEI))
        ui_hinweis("Die Notizen ließen sich nicht schreiben.");
}

static void kategorien_speichern(void)
{
    if (!liste_speichern(kategorien, KATEGORIEN))
        ui_hinweis("Die Kategorien ließen sich nicht schreiben.");
}

static int kategorie_bekannt(const char *k)
{
    int i;
    for (i = 0; i < kategorien->anzahl; i++)
        if (strcmp(kategorien->zeile[i], k) == 0) return 1;
    return 0;
}

static void kategorie_merken(const char *k)
{
    if (!k[0] || kategorie_bekannt(k)) return;
    liste_anhaengen(kategorien, k);
    liste_sortieren(kategorien);
    kategorien_speichern();
}

/* Alte Zeilen (Zeitpunkt, Text) auf das neue Format bringen und die in den
 * Notizen genannten Kategorien in die Kategorienliste uebernehmen. */
static void laden(void)
{
    int i, umgebaut = 0;
    char zeit[32], text[MAX_LAENGE], kat[MAX_KAT], neu[MAX_LAENGE];

    liste_laden(notizen, DATEI);
    liste_laden(kategorien, KATEGORIEN);
    for (i = 0; i < notizen->anzahl; i++) {
        if (feld_anzahl(notizen->zeile[i]) == 2) {
            feld(notizen->zeile[i], 0, zeit, sizeof(zeit));
            feld(notizen->zeile[i], 1, text, sizeof(text));
            snprintf(neu, sizeof(neu), "%s\t\t%s", zeit, text);
            liste_setzen(notizen, i, neu);
            umgebaut = 1;
        }
        feld(notizen->zeile[i], F_KAT, kat, sizeof(kat));
        if (kat[0] && !kategorie_bekannt(kat)) liste_anhaengen(kategorien, kat);
    }
    liste_sortieren(kategorien);
    if (umgebaut) speichern();
}

static void sicht_bauen(void)
{
    int i;
    char kat[MAX_KAT];
    sicht_n = 0;
    for (i = 0; i < notizen->anzahl; i++) {
        if (filter[0]) {
            feld(notizen->zeile[i], F_KAT, kat, sizeof(kat));
            if (strcmp(kat, filter) != 0) continue;
        }
        sicht[sicht_n++] = i;
    }
    if (erste >= sicht_n) erste = 0;
}

static int notizen_in(const char *kat)
{
    int i, n = 0;
    char k[MAX_KAT];
    for (i = 0; i < notizen->anzahl; i++) {
        feld(notizen->zeile[i], F_KAT, k, sizeof(k));
        if (strcmp(k, kat) == 0) n++;
    }
    return n;
}

/* ---------- Eingabe ---------- */

static void eingabe_fertig(char *text)
{
    char sauber[MAX_LAENGE], zeile[MAX_LAENGE], zeit[32];
    char *p;
    snprintf(sauber, sizeof(sauber), "%s", text ? text : "");
    kuerzen(sauber);
    while ((p = strchr(sauber, '\t'))) *p = ' ';
    if (!sauber[0]) { bearbeite_neu = 0; zeichne(); return; }

    if (bearbeite_neu) {
        int i;
        jetzt(zeit, sizeof(zeit));
        snprintf(zeile, sizeof(zeile), "%s\t%s\t%s", zeit, kat_neu, sauber);
        liste_anhaengen(notizen, zeile);
        for (i = notizen->anzahl - 1; i > 0; i--) liste_tauschen(notizen, i, i - 1);
        kategorie_merken(kat_neu);
        erste = 0;
    } else if (gewaehlt >= 0) {
        /* Erstellzeitpunkt und Kategorie bleiben, Aenderung wird vermerkt */
        char alt_zeit[32], kat[MAX_KAT];
        feld(notizen->zeile[gewaehlt], F_ZEIT, alt_zeit, sizeof(alt_zeit));
        feld(notizen->zeile[gewaehlt], F_KAT, kat, sizeof(kat));
        jetzt(zeit, sizeof(zeit));
        snprintf(zeile, sizeof(zeile), "%s\t%s\t%s\t%s", alt_zeit, kat, sauber, zeit);
        liste_setzen(notizen, gewaehlt, zeile);
    }
    bearbeite_neu = 0;
    speichern();
    sicht_bauen();
    ansicht = 0;
    gewaehlt = -1;
    zeichne();
}

static void text_eingeben_neu(void)
{
    bearbeite_neu = 1;
    ui_eingabe(kat_neu[0] ? kat_neu : "Neue Notiz", "", eingabe_fertig);
}

/* Eine neue Kategorie wurde eingetippt */
static void kategorie_eingegeben(char *text)
{
    char sauber[MAX_KAT];
    char *p;
    snprintf(sauber, sizeof(sauber), "%s", text ? text : "");
    kuerzen(sauber);
    while ((p = strchr(sauber, '\t'))) *p = ' ';
    if (!sauber[0]) { zeichne(); return; }
    kategorie_merken(sauber);

    if (wahl_zweck == W_NEU) {
        snprintf(kat_neu, sizeof(kat_neu), "%s", sauber);
        ansicht = 0;
        text_eingeben_neu();
        return;
    }
    if (wahl_zweck == W_UMHAENGEN && gewaehlt >= 0) {
        char zeile[MAX_LAENGE], zeit[32], t[MAX_LAENGE], g[32];
        feld(notizen->zeile[gewaehlt], F_ZEIT, zeit, sizeof(zeit));
        feld(notizen->zeile[gewaehlt], F_TEXT, t, sizeof(t));
        feld(notizen->zeile[gewaehlt], F_GEAENDERT, g, sizeof(g));
        snprintf(zeile, sizeof(zeile), "%s\t%s\t%s\t%s", zeit, sauber, t, g);
        liste_setzen(notizen, gewaehlt, zeile);
        speichern();
        sicht_bauen();
        ansicht = 1;
        zeichne();
        return;
    }
    /* W_FILTER: gleich darauf filtern */
    snprintf(filter, sizeof(filter), "%s", sauber);
    erste = 0;
    sicht_bauen();
    ansicht = 0;
    zeichne();
}

/* ---------- Kategoriewahl ---------- */

static void wahl_oeffnen(int zweck)
{
    int i;
    wahl_zweck = zweck;
    wahl_n = 0;
    wahl_eintrag[wahl_n++] = (zweck == W_FILTER) ? "Alle Notizen" : "Ohne Kategorie";
    for (i = 0; i < kategorien->anzahl && wahl_n < MAX_ZEILEN; i++)
        wahl_eintrag[wahl_n++] = kategorien->zeile[i];
    ansicht = 2;
    zeichne();
}

static void wahl_getroffen(int i)
{
    const char *k = (i == 0) ? "" : wahl_eintrag[i];

    if (wahl_zweck == W_NEU) {
        snprintf(kat_neu, sizeof(kat_neu), "%s", k);
        ansicht = 0;
        text_eingeben_neu();
        return;
    }
    if (wahl_zweck == W_UMHAENGEN && gewaehlt >= 0) {
        char zeile[MAX_LAENGE], zeit[32], t[MAX_LAENGE], g[32];
        feld(notizen->zeile[gewaehlt], F_ZEIT, zeit, sizeof(zeit));
        feld(notizen->zeile[gewaehlt], F_TEXT, t, sizeof(t));
        feld(notizen->zeile[gewaehlt], F_GEAENDERT, g, sizeof(g));
        snprintf(zeile, sizeof(zeile), "%s\t%s\t%s\t%s", zeit, k, t, g);
        liste_setzen(notizen, gewaehlt, zeile);
        speichern();
        sicht_bauen();
        ansicht = 1;
        zeichne();
        return;
    }
    snprintf(filter, sizeof(filter), "%s", k);
    erste = 0;
    sicht_bauen();
    ansicht = 0;
    zeichne();
}

static void k_kat_neu(void)
{
    ui_eingabe("Neue Kategorie", "", kategorie_eingegeben);
}

/* Kategorien ohne Notizen aus der Liste nehmen */
static void aufraeumen_wirklich(void)
{
    int i, weg = 0;
    for (i = kategorien->anzahl - 1; i >= 0; i--)
        if (notizen_in(kategorien->zeile[i]) == 0) { liste_loeschen(kategorien, i); weg++; }
    kategorien_speichern();
    if (filter[0] && !kategorie_bekannt(filter)) filter[0] = 0;
    sicht_bauen();
    if (weg == 0) ui_hinweis("Alle Kategorien werden benutzt.");
    wahl_oeffnen(wahl_zweck);
}

static void k_kat_aufraeumen(void)
{
    ui_frage("Kategorien ohne Notizen entfernen?", aufraeumen_wirklich);
}

static void k_kat_zurueck(void)
{
    ansicht = (wahl_zweck == W_UMHAENGEN && gewaehlt >= 0) ? 1 : 0;
    zeichne();
}

/* ---------- Knoepfe ---------- */

static void k_neu(void)
{
    if (filter[0]) {
        /* Innerhalb einer Kategorie landet Neues gleich dort */
        snprintf(kat_neu, sizeof(kat_neu), "%s", filter);
        text_eingeben_neu();
    } else {
        wahl_oeffnen(W_NEU);
    }
}

static void k_filter(void)   { wahl_oeffnen(W_FILTER); }
static void k_umhaengen(void) { if (gewaehlt >= 0) wahl_oeffnen(W_UMHAENGEN); }

static void k_aendern(void)
{
    char text[MAX_LAENGE];
    if (gewaehlt < 0) return;
    bearbeite_neu = 0;
    feld(notizen->zeile[gewaehlt], F_TEXT, text, sizeof(text));
    ui_eingabe("Notiz ändern", text, eingabe_fertig);
}

static void loeschen_wirklich(void)
{
    if (gewaehlt < 0) return;
    liste_loeschen(notizen, gewaehlt);
    speichern();
    sicht_bauen();
    gewaehlt = -1;
    ansicht = 0;
    zeichne();
}

static void k_loeschen(void) { ui_frage("Diese Notiz löschen?", loeschen_wirklich); }
static void k_liste(void)    { ansicht = 0; gewaehlt = -1; zeichne(); }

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
    { "Zurück", k_ende }, { "Neu", k_neu }, { "Kategorie", k_filter }, { "<", k_zurueck }, { ">", k_weiter }
};
static Knopf knoepfe_einzeln[4] = {
    { "Zurück", k_liste }, { "Ändern", k_aendern }, { "Kategorie", k_umhaengen }, { "Löschen", k_loeschen }
};
static Knopf knoepfe_wahl[3] = {
    { "Zurück", k_kat_zurueck }, { "Neu", k_kat_neu }, { "Aufräumen", k_kat_aufraeumen }
};

/* ---------- Zeichnen ---------- */

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    char zeit[32], kat[MAX_KAT], text[MAX_LAENGE], links[MAX_LAENGE + MAX_KAT + 4];
    const char *z = notizen->zeile[sicht[i]];
    feld(z, F_ZEIT, zeit, sizeof(zeit));
    feld(z, F_KAT, kat, sizeof(kat));
    feld(z, F_TEXT, text, sizeof(text));
    /* Ohne Filter steht die Kategorie vor dem Text, sonst waere sie unsichtbar */
    if (!filter[0] && kat[0]) snprintf(links, sizeof(links), "%s: %s", kat, text);
    else snprintf(links, sizeof(links), "%s", text);
    {
        int r = ui_spalte_rechts();
        ui_text(x, y, b - r - ui_rand(), h, links, ALIGN_LEFT);
        ui_klein(x + b - r, y, r, h, zeit, ALIGN_RIGHT);
    }
}

static void wahl_zeichnen(int i, int x, int y, int b, int h)
{
    char rechts[32];
    if (i == 0) {
        ui_fett(x, y, b, h, wahl_eintrag[0], ALIGN_LEFT);
        return;
    }
    ui_text(x, y, b - ui_spalte_rechts(), h, wahl_eintrag[i], ALIGN_LEFT);
    snprintf(rechts, sizeof(rechts), "%d", notizen_in(wahl_eintrag[i]));
    ui_klein(x + b - ui_spalte_rechts(), y, ui_spalte_rechts(), h, rechts, ALIGN_RIGHT);
}

static void einzelansicht(void)
{
    int b = ui_breite(), z = ui_zeilenhoehe();
    char zeit[32], kat[MAX_KAT], text[MAX_LAENGE], g[32], kopf[128];
    const char *n = notizen->zeile[gewaehlt];
    feld(n, F_ZEIT, zeit, sizeof(zeit));
    feld(n, F_KAT, kat, sizeof(kat));
    feld(n, F_TEXT, text, sizeof(text));
    feld(n, F_GEAENDERT, g, sizeof(g));
    ui_seite(kat[0] ? kat : "Notiz", NULL, 0, 0, NULL, knoepfe_einzeln, 4);
    if (g[0]) snprintf(kopf, sizeof(kopf), T("%s   (geändert %s)"), zeit, g);
    else snprintf(kopf, sizeof(kopf), "%s", zeit);
    ui_klein(ui_rand(), z + 8, b - 2 * ui_rand(), z * 2 / 3, kopf, ALIGN_LEFT);
    /* Der Text wird von DrawTextRect selbst umgebrochen */
    ui_text(ui_rand(), z * 2, b - 2 * ui_rand(), ui_hoehe() - z * 3 - 40, text, ALIGN_LEFT);
    ui_zeigen();
}

static void zeichne(void)
{
    char titel[MAX_KAT + 16];
    if (ansicht == 1 && gewaehlt >= 0) { einzelansicht(); return; }
    if (ansicht == 2) {
        const char *t = (wahl_zweck == W_FILTER) ? "Kategorie zeigen"
                      : (wahl_zweck == W_NEU) ? "Notiz in Kategorie" : "Kategorie zuweisen";
        ui_seite(t, NULL, wahl_n, 0, wahl_zeichnen, knoepfe_wahl, 3);
        ui_zeigen();
        return;
    }
    ansicht = 0;
    if (filter[0]) snprintf(titel, sizeof(titel), T("Notizen: %s"), filter);
    else snprintf(titel, sizeof(titel), "%s", T("Notizen"));
    ui_seite(titel, NULL, sicht_n, erste, zeile_zeichnen, knoepfe_liste, 5);
    ui_zeigen();
}

/* ---------- Ereignisse ---------- */

static int tippen(int x, int y)
{
    int k, i, n;
    Knopf *satz;

    if (ansicht == 2)      { satz = knoepfe_wahl;    n = 3; }
    else if (ansicht == 1) { satz = knoepfe_einzeln; n = 4; }
    else                   { satz = knoepfe_liste;   n = 5; }

    k = ui_knopf_bei(x, y, n);
    if (k >= 0 && k < n) { satz[k].tun(); return 1; }

    if (ansicht == 2) {
        i = ui_zeile_bei(y, 0, wahl_n);
        if (i >= 0) { wahl_getroffen(i); return 1; }
    } else if (ansicht == 0) {
        i = ui_zeile_bei(y, erste, sicht_n);
        if (i >= 0) { gewaehlt = sicht[i]; ansicht = 1; zeichne(); return 1; }
    }
    return 0;
}


/* Englische Fassung der Beschriftungen; siehe sprache.h */
static const char *SPRACHE[][2] = {
    {"Die Notizen ließen sich nicht schreiben.", "The notes could not be written."},
    {"Die Kategorien ließen sich nicht schreiben.", "The categories could not be written."},
    {"Neue Notiz", "New note"},
    {"Alle Notizen", "All notes"},
    {"Ohne Kategorie", "No category"},
    {"Neue Kategorie", "New category"},
    {"Alle Kategorien werden benutzt.", "All categories are in use."},
    {"Kategorien ohne Notizen entfernen?", "Remove categories without notes?"},
    {"Notiz ändern", "Edit note"},
    {"Diese Notiz löschen?", "Delete this note?"},
    {"Aufräumen", "Clean up"},
    {"%s   (geändert %s)", "%s   (edited %s)"},
    {"Kategorie zeigen", "Show category"},
    {"Notiz in Kategorie", "Note in category"},
    {"Kategorie zuweisen", "Assign category"},
    {"Notizen: %s", "Notes: %s"},
    {"Notizen", "Notes"},
};

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        notizen = liste_neu();
        kategorien = liste_neu();
        laden();
        sicht_bauen();
        zeichne();
        return 1;
    case EVT_SHOW:
        zeichne();
        return 1;
    case EVT_POINTERUP:
        return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (ansicht == 0 && p1 == IV_KEY_PREV) { k_zurueck(); return 1; }
        if (ansicht == 0 && p1 == IV_KEY_NEXT) { k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) {
            if (ansicht == 2) { k_kat_zurueck(); return 1; }
            if (ansicht == 1) { k_liste(); return 1; }
            CloseApp();
        }
        return 0;
    case EVT_EXIT:
        liste_frei(notizen);
        liste_frei(kategorien);
        return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

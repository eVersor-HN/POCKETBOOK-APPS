/* Glaube - Bibelwort zum Anliegen, Wort für heute, Gebete.
 *
 * Wer etwas bedrückt, wählt eine Kategorie und ein Thema und bekommt ein
 * Bibelwort dazu; »Nächstes« zeigt das nächste zum selben Thema. Dazu ein
 * Wort für den Tag, das sich aus dem Datum ergibt und darum am selben Tag
 * dasselbe bleibt. Die Gebete stehen in Gruppen: Grundgebete, Morgen und
 * Abend, Tischgebete, Stoßgebete, Rosenkranz, Umkehr und Beichte, besondere
 * Lagen, Psalmen. Zu jedem Thema beginnt die Anzeige bei einem zufälligen
 * Wort, damit nicht jedes Öffnen dasselbe zeigt.
 *
 * Alle Texte liegen in /mnt/ext1/Daten/glaube/ als Textdateien und lassen
 * sich am Rechner ergänzen:
 *     bibel_de.txt / bibel_en.txt     Kategorie  Thema  Stelle  Text
 *     gebete_de.txt / gebete_en.txt   Gruppe  Titel  Text (\n als Umbruch)
 * Welche Übersetzung, steht in glaube/quelle_de.txt bzw. quelle_en.txt (eine
 * Zeile); fehlt die Datei, gilt Luther 1912 bzw. King James Version.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

static const char *SPRACHE[][2] = {
    {"Glaube", "Faith"}, {"Bibelwort zu einem Anliegen", "A Bible word for a concern"},
    {"Wort für heute", "Word for today"}, {"Gebete", "Prayers"},
    {"Was beschäftigt dich?", "What is on your mind?"}, {"Genauer", "More precisely"},
    {"Nächstes", "Next"}, {"Thema", "Topic"}, {"Menü", "Menu"}, {"Gebet wählen", "Choose a prayer"},
    {"Gruppe", "Group"}, {"Seite %d von %d", "Page %d of %d"},
    {"Anderes", "Another"}, {"Gebet %d von %d", "Prayer %d of %d"},
    {"Keine Texte gefunden. Sie gehören nach Daten/glaube/.", "No texts found. They belong in Daten/glaube/."},
    {"Mo", "Mo"}, {"Di", "Tu"}, {"Mi", "We"}, {"Do", "Th"}, {"Fr", "Fr"}, {"Sa", "Sa"}, {"So", "Su"},
};

static Liste *bibel, *gebete;
static char quelle[96] = "";           /* Name der Übersetzung, aus glaube/quelle_*.txt */
static int ansicht = 0;             /* 0 Menü, 1 Bibelwort, 2 Gebet */

/* Auswahl */
static char *kategorien[64], *themen[64], *gruppen[32], *titel_[128];
static int n_kat, n_them, n_grup, n_tit;
static char kat[96], thema[96], gruppe[96];
static int treffer[MAX_ZEILEN], n_treffer = 0, treffer_pos = 0;
static int heute_wort = 0;

/* Gebet */
static int gebet_index = -1;
static char gebet_text[MAX_LAENGE * 4];
static int seite_start[64], seiten = 0, seite = 0;
/* Zu einem Titel kann es mehrere Gebete geben (gleiche Gruppe, gleicher
 * Titel); beim Öffnen wird eines zufällig gewählt, »Anderes« blättert */
static int varianten[32], n_var = 0, var_pos = 0;

static void zeichne(void);

/* ---------- Daten ---------- */

static int in_liste(char **l, int n, const char *s)
{
    int i;
    for (i = 0; i < n; i++) if (strcmp(l[i], s) == 0) return 1;
    return 0;
}

/* Eindeutige Werte eines Felds, in der Reihenfolge des ersten Auftretens;
 * mit filterfeld/filter nur die Zeilen, die dort passen. */
static int sammeln(Liste *l, int feldnr, int filterfeld, const char *filter, char **aus, int max)
{
    int i, n = 0;
    static char puffer[128][96];
    char f[96];
    for (i = 0; i < l->anzahl && n < max && n < 128; i++) {
        if (filter) { feld(l->zeile[i], filterfeld, f, sizeof f); if (strcmp(f, filter) != 0) continue; }
        feld(l->zeile[i], feldnr, puffer[n], 96);
        if (!in_liste(aus, n, puffer[n])) { aus[n] = puffer[n]; n++; }
    }
    return n;
}

static void treffer_bauen(void)
{
    int i;
    char k[96], t[96];
    n_treffer = 0;
    for (i = 0; i < bibel->anzahl; i++) {
        feld(bibel->zeile[i], 0, k, sizeof k); feld(bibel->zeile[i], 1, t, sizeof t);
        if (strcmp(k, kat) == 0 && strcmp(t, thema) == 0) treffer[n_treffer++] = i;
    }
    treffer_pos = 0;
}

static void entkommen(const char *s, char *aus, int n)
{
    int k = 0;
    while (*s && k < n - 1) {
        if (s[0] == '\\' && s[1] == 'n') { aus[k++] = '\n'; s += 2; }
        else aus[k++] = *s++;
    }
    aus[k] = 0;
}

/* Den Gebetstext in Seiten teilen, an Zeilenumbrüchen */
static void seiten_bauen(void)
{
    int b = ui_breite() - 2 * ui_rand(), zh = ui_zeilenhoehe();
    int frei = ui_hoehe() - zh * 2 - zh * 5 / 4 - zh / 2;
    int len = strlen(gebet_text), pos = 0;
    seiten = 0;
    seite_start[seiten++] = 0;
    while (pos < len && seiten < 64) {
        int ende = pos, letztes_gut = pos;
        char probe[MAX_LAENGE * 4];
        while (ende < len) {
            /* bis zum nächsten Umbruch oder Ende */
            int e = ende;
            while (e < len && gebet_text[e] != '\n') e++;
            memcpy(probe, gebet_text + pos, e - pos); probe[e - pos] = 0;
            if (ui_texthoehe(b, probe) > frei) break;
            letztes_gut = e;
            ende = e + 1;
        }
        if (letztes_gut == pos) letztes_gut = pos + (len - pos < 600 ? len - pos : 600);
        pos = letztes_gut;
        while (pos < len && gebet_text[pos] == '\n') pos++;
        if (pos < len) seite_start[seiten++] = pos;
    }
    seite = 0;
}

/* ---------- Auswahl ---------- */

static void thema_gewaehlt(int i)
{
    if (i < 0) { ansicht = 0; zeichne(); return; }
    snprintf(thema, sizeof thema, "%s", themen[i]);
    treffer_bauen();
    /* nicht immer mit demselben Wort beginnen */
    treffer_pos = n_treffer ? rand() % n_treffer : 0;
    heute_wort = 0;
    ansicht = 1;
    zeichne();
}

static void kategorie_gewaehlt(int i)
{
    if (i < 0) { ansicht = 0; zeichne(); return; }
    snprintf(kat, sizeof kat, "%s", kategorien[i]);
    n_them = sammeln(bibel, 1, 0, kat, themen, 64);
    ui_wahl("Genauer", (const char **)themen, n_them, thema_gewaehlt);
}

static void bibelwort_waehlen(void)
{
    n_kat = sammeln(bibel, 0, 0, NULL, kategorien, 64);
    ui_wahl("Was beschäftigt dich?", (const char **)kategorien, n_kat, kategorie_gewaehlt);
}

static void gebet_laden(int k)
{
    char roh[MAX_LAENGE * 4];
    gebet_index = k;
    feld(gebete->zeile[gebet_index], 2, roh, sizeof roh);
    entkommen(roh, gebet_text, sizeof gebet_text);
    seiten_bauen();
}

static void gebet_gewaehlt(int i)
{
    int k;
    char g[96], t[96];
    if (i < 0 || i >= n_tit) { ansicht = 0; zeichne(); return; }
    n_var = 0;
    for (k = 0; k < gebete->anzahl && n_var < 32; k++) {
        feld(gebete->zeile[k], 0, g, sizeof g);
        feld(gebete->zeile[k], 1, t, sizeof t);
        if (strcmp(g, gruppe) == 0 && strcmp(t, titel_[i]) == 0) varianten[n_var++] = k;
    }
    if (!n_var) { gebet_index = -1; ansicht = 0; zeichne(); return; }
    var_pos = rand() % n_var;
    gebet_laden(varianten[var_pos]);
    ansicht = 2;
    zeichne();
}

static void gruppe_gewaehlt(int i)
{
    if (i < 0) { ansicht = 0; zeichne(); return; }
    snprintf(gruppe, sizeof gruppe, "%s", gruppen[i]);
    n_tit = sammeln(gebete, 1, 0, gruppe, titel_, 128);
    ui_wahl("Gebet wählen", (const char **)titel_, n_tit, gebet_gewaehlt);
}

static void gebete_waehlen(void)
{
    n_grup = sammeln(gebete, 0, 0, NULL, gruppen, 32);
    ui_wahl("Gebete", (const char **)gruppen, n_grup, gruppe_gewaehlt);
}

static void wort_fuer_heute(void)
{
    char h[32];
    int i;
    heute(h, sizeof h);
    /* Aus dem Datum eine Zahl, die jeden Tag anders ist */
    i = tage_bis(h);  (void)i;
    heute_wort = 1;
    n_treffer = bibel->anzahl;
    for (i = 0; i < bibel->anzahl; i++) treffer[i] = i;
    treffer_pos = bibel->anzahl ? (int)((time(NULL) / 86400) % bibel->anzahl) : 0;
    ansicht = 1;
    zeichne();
}

/* ---------- Knöpfe ---------- */

static void k_naechstes(void) { if (n_treffer) treffer_pos = (treffer_pos + 1) % n_treffer; zeichne(); }
static void k_thema(void)     { bibelwort_waehlen(); }
static void k_menue(void)     { ansicht = 0; zeichne(); }
static void k_gebete(void)    { gebete_waehlen(); }
static void k_seite_zurueck(void) { if (seite > 0) seite--; zeichne(); }
static void k_seite_weiter(void)  { if (seite + 1 < seiten) seite++; zeichne(); }
static void k_anderes(void)
{
    if (n_var > 1) { var_pos = (var_pos + 1) % n_var; gebet_laden(varianten[var_pos]); }
    zeichne();
}

static void k_ende(void) { CloseApp(); }
static Knopf kn_menue[1] = { { "Zurück", k_ende } };
static Knopf kn_wort[3]  = { { "Zurück", k_menue }, { "Nächstes", k_naechstes }, { "Thema", k_thema } };
static Knopf kn_gebet[4] = { { "Zurück", k_menue }, { "Gebete", k_gebete }, { "<", k_seite_zurueck }, { ">", k_seite_weiter } };
static Knopf kn_gebet5[5] = { { "Zurück", k_menue }, { "Gebete", k_gebete }, { "Anderes", k_anderes }, { "<", k_seite_zurueck }, { ">", k_seite_weiter } };

/* ---------- Zeichnen ---------- */

static ifont *f_wort;
static const char *MENUE[] = { "Bibelwort zu einem Anliegen", "Wort für heute", "Gebete" };

static void menue_zeile(int i, int x, int y, int b, int h)
{
    ui_text(x, y, b, h, T(MENUE[i]), ALIGN_LEFT);
}

static void zeichne(void)
{
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), rand = ui_rand();
    char t[160];

    if (ansicht == 1 && n_treffer > 0) {
        char stelle[96], text[MAX_LAENGE * 2], k2[96], t2[96];
        const char *z = bibel->zeile[treffer[treffer_pos]];
        feld(z, 0, k2, sizeof k2); feld(z, 1, t2, sizeof t2);
        feld(z, 2, stelle, sizeof stelle); feld(z, 3, text, sizeof text);
        if (heute_wort) snprintf(t, sizeof t, "%s", T("Wort für heute"));
        else snprintf(t, sizeof t, "%s", t2);
        ui_seite(t, NULL, 0, 0, NULL, kn_wort, 3);
        ui_klein(rand, zh + zh / 4, b - 2 * rand, zh * 2 / 3, k2, ALIGN_LEFT);
        SetFont(f_wort, BLACK);
        DrawTextRect(rand, zh * 2 + zh / 4, b - 2 * rand, h - zh * 5 - zh * 5 / 4, text, ALIGN_LEFT);
        ui_fett(rand, h - zh * 5 / 4 - zh * 2, b - 2 * rand, zh, stelle, ALIGN_RIGHT);
        snprintf(t, sizeof t, "%s  ·  %d/%d", quelle, treffer_pos + 1, n_treffer);
        ui_klein(rand, h - zh * 5 / 4 - zh, b - 2 * rand, zh * 2 / 3, t, ALIGN_RIGHT);
        ui_zeigen();
        return;
    }
    if (ansicht == 2 && gebet_index >= 0) {
        char titel[96], seitentext[MAX_LAENGE * 4];
        int ende = (seite + 1 < seiten) ? seite_start[seite + 1] : (int)strlen(gebet_text);
        feld(gebete->zeile[gebet_index], 1, titel, sizeof titel);
        if (n_var > 1) ui_seite(titel, NULL, 0, 0, NULL, kn_gebet5, 5);
        else ui_seite(titel, NULL, 0, 0, NULL, kn_gebet, 4);
        memcpy(seitentext, gebet_text + seite_start[seite], ende - seite_start[seite]);
        seitentext[ende - seite_start[seite]] = 0;
        ui_absatz(rand, zh + zh / 3, b - 2 * rand, h - zh * 2 - zh * 5 / 4, seitentext);
        if (seiten > 1) { snprintf(t, sizeof t, T("Seite %d von %d"), seite + 1, seiten); ui_klein(rand, h - zh * 5 / 4 - zh * 2 / 3, b - 2 * rand, zh * 2 / 3, t, ALIGN_RIGHT); }
        if (n_var > 1) { snprintf(t, sizeof t, T("Gebet %d von %d"), var_pos + 1, n_var); ui_klein(rand, h - zh * 5 / 4 - zh * 2 / 3, b - 2 * rand, zh * 2 / 3, t, ALIGN_LEFT); }
        ui_zeigen();
        return;
    }
    ansicht = 0;
    ui_seite("Glaube", NULL, 3, 0, menue_zeile, kn_menue, 1);
    if (bibel->anzahl == 0)
        ui_klein(rand, zh * 6, b - 2 * rand, zh * 2, T("Keine Texte gefunden. Sie gehören nach Daten/glaube/."), ALIGN_LEFT);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k, i;
    if (ansicht == 1) { k = ui_knopf_bei(x, y, 3); if (k >= 0) kn_wort[k].tun(); return 1; }
    if (ansicht == 2) {
        if (n_var > 1) { k = ui_knopf_bei(x, y, 5); if (k >= 0) kn_gebet5[k].tun(); }
        else { k = ui_knopf_bei(x, y, 4); if (k >= 0) kn_gebet[k].tun(); }
        return 1;
    }
    k = ui_knopf_bei(x, y, 1);
    if (k >= 0) { kn_menue[k].tun(); return 1; }
    i = ui_zeile_bei(y, 0, 3);
    if (i == 0) bibelwort_waehlen();
    else if (i == 1) wort_fuer_heute();
    else if (i == 2) gebete_waehlen();
    return i >= 0;
}

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT: {
        char h[32];
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        f_wort = OpenFont(DEFAULTFONT, ui_zeilenhoehe() * 58 / 100, 1);
        bibel = liste_neu(); gebete = liste_neu();
        liste_laden(bibel, sprache_englisch() ? "glaube/bibel_en.txt" : "glaube/bibel_de.txt");
        liste_laden(gebete, sprache_englisch() ? "glaube/gebete_en.txt" : "glaube/gebete_de.txt");
        {
            Liste *q = liste_neu();
            liste_laden(q, sprache_englisch() ? "glaube/quelle_en.txt" : "glaube/quelle_de.txt");
            snprintf(quelle, sizeof quelle, "%s", q->anzahl ? q->zeile[0] : (sprache_englisch() ? "King James Version" : "Luther 1912"));
            liste_frei(q);
        }
        heute(h, sizeof h); (void)h;
        srand((unsigned)time(NULL));
        zeichne();
        return 1; }
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (ansicht == 2 && p1 == IV_KEY_PREV) { k_seite_zurueck(); return 1; }
        if (ansicht == 2 && p1 == IV_KEY_NEXT) { k_seite_weiter(); return 1; }
        if (ansicht == 1 && p1 == IV_KEY_NEXT) { k_naechstes(); return 1; }
        if (p1 == IV_KEY_BACK) { if (ansicht) { k_menue(); return 1; } CloseApp(); }
        return 0;
    case EVT_EXIT: liste_frei(bibel); liste_frei(gebete); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

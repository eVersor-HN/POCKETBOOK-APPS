/* Einkauf - Einkaufsliste fuer das PocketBook.
 *
 * Speichert unter /mnt/ext1/Daten/einkauf.txt: je Zeile ein Posten, Felder
 * durch Tabulator getrennt: Haken, Menge, Ware.
 * Ein Haken ist ein "x", ein offener Posten ein "-".
 *
 * Bedienung: Antippen hakt ab und wieder auf. Unten: Neu, Erledigte weg,
 * Vorrat (haeufige Waren zum Antippen), Blaettern.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI  "einkauf.txt"
#define HAEUFIG "einkauf_haeufig.txt"

static Liste *posten;
static Liste *haeufig;     /* Waren, die man oft braucht */
static int erste = 0;
static int ansicht = 0;    /* 0 Liste, 1 haeufige Waren */
static char entwurf[MAX_LAENGE];

static void zeichne(void);

/* ---------- Daten ---------- */

static void grundstock_anlegen(void)
{
    /* Beim ersten Start eine brauchbare Vorlage, damit die Liste nicht leer
     * bleibt. Der Nutzer kann alles aendern; die Datei ist eine Textdatei. */
    static const char *waren[] = {
        "Brot", "Milch", "Butter", "Eier", "Käse", "Joghurt", "Kaffee", "Tee",
        "Zucker", "Mehl", "Salz", "Nudeln", "Reis", "Kartoffeln", "Zwiebeln",
        "Tomaten", "Äpfel", "Bananen", "Zitronen", "Öl", "Essig", "Senf",
        "Tomatenmark", "Bohnen (Dose)", "Thunfisch (Dose)", "Haferflocken",
        "Nüsse", "Schokolade", "Wasser", "Saft", "Spülmittel", "Waschmittel",
        "Klopapier", "Küchenrolle", "Müllbeutel", "Zahnpasta", "Seife",
        "Batterien", "Kerzen", "Streichhölzer"
    };
    int i, n = sizeof(waren) / sizeof(waren[0]);
    for (i = 0; i < n; i++) liste_anhaengen(haeufig, T(waren[i]));   /* in der Geraetesprache */
    liste_speichern(haeufig, HAEUFIG);
}

static void laden(void)
{
    liste_laden(posten, DATEI);
    if (liste_laden(haeufig, HAEUFIG) == 0) grundstock_anlegen();
}

static void speichern(void)
{
    if (!liste_speichern(posten, DATEI))
        ui_hinweis("Die Liste ließ sich nicht schreiben.");
}

static void posten_anlegen(const char *menge, const char *ware)
{
    char zeile[MAX_LAENGE];
    if (!ware || !*ware) return;
    snprintf(zeile, sizeof(zeile), "-\t%s\t%s", menge ? menge : "", ware);
    liste_anhaengen(posten, zeile);
    speichern();
}

/* ---------- Eingabe ---------- */

/* Der Nutzer gibt eine Zeile ein, etwa "2 Liter Milch". Fuehrende Zahlen und
 * Masseinheiten werden als Menge abgetrennt, der Rest ist die Ware. */
static void zerlegen(const char *text, char *menge, char *ware, int groesse)
{
    const char *p = text;
    int n = 0;
    menge[0] = 0; ware[0] = 0;
    while (*p == ' ') p++;
    while (*p >= '0' && *p <= '9' && n < groesse - 1) menge[n++] = *p++;
    if (n > 0) {
        menge[n] = 0;
        while (*p == ' ') p++;
        /* eine kurze Einheit direkt dahinter mitnehmen */
        if (strncmp(p, "kg", 2) == 0 || strncmp(p, "ml", 2) == 0) {
            strncat(menge, " ", groesse - strlen(menge) - 1);
            strncat(menge, p, 2); p += 2;
        } else if (*p == 'l' || *p == 'g') {
            strncat(menge, " ", groesse - strlen(menge) - 1);
            strncat(menge, p, 1); p += 1;
        }
        while (*p == ' ') p++;
    }
    snprintf(ware, groesse, "%s", p);
    kuerzen(menge); kuerzen(ware);
}

static void neu_fertig(char *text)
{
    char menge[64], ware[MAX_LAENGE], sauber[MAX_LAENGE];
    char *p;
    snprintf(sauber, sizeof(sauber), "%s", text ? text : "");
    kuerzen(sauber);
    while ((p = strchr(sauber, '\t'))) *p = ' ';
    if (!sauber[0]) { zeichne(); return; }
    zerlegen(sauber, menge, ware, sizeof(menge) < sizeof(ware) ? sizeof(menge) : sizeof(ware));
    posten_anlegen(menge, ware);
    /* gleich weiterfragen, damit man mehrere Posten hintereinander eintippt */
    entwurf[0] = 0;
    ui_eingabe("Nächster Posten (leer = fertig)", "", neu_fertig);
}

static void k_neu(void)
{
    entwurf[0] = 0;
    ui_eingabe("Was fehlt?", "", neu_fertig);
}

/* ---------- Knoepfe ---------- */

static void k_erledigt_weg(void)
{
    int i;
    char h[8];
    for (i = posten->anzahl - 1; i >= 0; i--) {
        feld(posten->zeile[i], 0, h, sizeof(h));
        if (h[0] == 'x') liste_loeschen(posten, i);
    }
    erste = 0;
    speichern();
    zeichne();
}

static void k_haeufig(void)  { ansicht = 1; erste = 0; zeichne(); }
static void k_liste(void)    { ansicht = 0; erste = 0; zeichne(); }

static void k_zurueck(void)
{
    int p = ui_zeilen_je_seite();
    erste -= p; if (erste < 0) erste = 0;
    zeichne();
}

static void k_weiter(void)
{
    Liste *l = ansicht ? haeufig : posten;
    int p = ui_zeilen_je_seite();
    if (erste + p < l->anzahl) erste += p;
    else erste = 0;                 /* am Ende wieder von vorn */
    zeichne();
}

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_liste[5] = {
    { "Zurück", k_ende }, { "Neu", k_neu }, { "Leeren", k_erledigt_weg }, { "Häufig", k_haeufig }, { ">", k_weiter }
};
static Knopf knoepfe_haeufig[3] = {
    { "Zurück", k_liste }, { "<", k_zurueck }, { ">", k_weiter }
};

/* ---------- Zeichnen ---------- */

static void zeile_posten(int i, int x, int y, int b, int h)
{
    char hak[8], menge[64], ware[MAX_LAENGE], text[MAX_LAENGE];
    int kasten = h / 3;
    feld(posten->zeile[i], 0, hak, sizeof(hak));
    feld(posten->zeile[i], 1, menge, sizeof(menge));
    feld(posten->zeile[i], 2, ware, sizeof(ware));

    /* Kaestchen zum Abhaken */
    DrawRect(x, y + (h - kasten) / 2, kasten, kasten, BLACK);
    if (hak[0] == 'x') {
        int m = x + kasten / 2, n = y + h / 2;
        DrawLine(x + 4, n, m, y + (h + kasten) / 2 - 5, BLACK);
        DrawLine(m, y + (h + kasten) / 2 - 5, x + kasten - 3, y + (h - kasten) / 2 + 3, BLACK);
    }
    if (menge[0]) snprintf(text, sizeof(text), "%s  %s", menge, ware);
    else snprintf(text, sizeof(text), "%s", ware);
    if (hak[0] == 'x') ui_klein(x + kasten + ui_rand(), y, b - kasten - ui_rand(), h, text, ALIGN_LEFT);
    else ui_text(x + kasten + ui_rand(), y, b - kasten - ui_rand(), h, text, ALIGN_LEFT);
}

static void zeile_haeufig(int i, int x, int y, int b, int h)
{
    ui_text(x, y, b, h, haeufig->zeile[i], ALIGN_LEFT);
}

static void zeichne(void)
{
    char titel[128];
    int offen = 0, i;
    char hak[8];
    if (ansicht == 1) {
        ui_seite("Häufige Waren antippen", haeufig->zeile, haeufig->anzahl, erste,
                 zeile_haeufig, knoepfe_haeufig, 3);
    } else {
        for (i = 0; i < posten->anzahl; i++) {
            feld(posten->zeile[i], 0, hak, sizeof(hak));
            if (hak[0] != 'x') offen++;
        }
        snprintf(titel, sizeof(titel), T("Einkauf: %d offen"), offen);
        ui_seite(titel, posten->zeile, posten->anzahl, erste, zeile_posten, knoepfe_liste, 5);
    }
    ui_zeigen();
}

/* ---------- Ereignisse ---------- */

static int tippen(int x, int y)
{
    int k, i;
    if (ansicht == 1) {
        k = ui_knopf_bei(x, y, 3);
        if (k >= 0 && k < 3) { knoepfe_haeufig[k].tun(); return 1; }
        i = ui_zeile_bei(y, erste, haeufig->anzahl);
        if (i >= 0) {
            posten_anlegen("", haeufig->zeile[i]);
            ui_hinweis("Auf die Liste gesetzt.");
            return 1;
        }
        return 0;
    }
    k = ui_knopf_bei(x, y, 5);
    if (k >= 0 && k < 5) { knoepfe_liste[k].tun(); return 1; }
    i = ui_zeile_bei(y, erste, posten->anzahl);
    if (i >= 0) {
        char zeile[MAX_LAENGE], hak[8];
        snprintf(zeile, sizeof(zeile), "%s", posten->zeile[i]);
        feld(zeile, 0, hak, sizeof(hak));
        feld_setzen(zeile, 0, hak[0] == 'x' ? "-" : "x", sizeof(zeile));
        liste_setzen(posten, i, zeile);
        speichern();
        zeichne();
        return 1;
    }
    return 0;
}


/* Englische Fassung der Beschriftungen; siehe sprache.h */
static const char *SPRACHE[][2] = {
    {"Brot", "Bread"},
    {"Milch", "Milk"},
    {"Butter", "Butter"},
    {"Eier", "Eggs"},
    {"Käse", "Cheese"},
    {"Joghurt", "Yoghurt"},
    {"Kaffee", "Coffee"},
    {"Tee", "Tea"},
    {"Zucker", "Sugar"},
    {"Mehl", "Flour"},
    {"Salz", "Salt"},
    {"Nudeln", "Pasta"},
    {"Reis", "Rice"},
    {"Kartoffeln", "Potatoes"},
    {"Zwiebeln", "Onions"},
    {"Tomaten", "Tomatoes"},
    {"Äpfel", "Apples"},
    {"Bananen", "Bananas"},
    {"Zitronen", "Lemons"},
    {"Öl", "Oil"},
    {"Essig", "Vinegar"},
    {"Senf", "Mustard"},
    {"Tomatenmark", "Tomato paste"},
    {"Bohnen (Dose)", "Beans (tin)"},
    {"Thunfisch (Dose)", "Tuna (tin)"},
    {"Haferflocken", "Oats"},
    {"Nüsse", "Nuts"},
    {"Schokolade", "Chocolate"},
    {"Wasser", "Water"},
    {"Saft", "Juice"},
    {"Spülmittel", "Dish soap"},
    {"Waschmittel", "Detergent"},
    {"Klopapier", "Toilet paper"},
    {"Küchenrolle", "Paper towels"},
    {"Müllbeutel", "Bin bags"},
    {"Zahnpasta", "Toothpaste"},
    {"Seife", "Soap"},
    {"Batterien", "Batteries"},
    {"Kerzen", "Candles"},
    {"Streichhölzer", "Matches"},
    {"Die Liste ließ sich nicht schreiben.", "The list could not be written."},
    {"Nächster Posten (leer = fertig)", "Next item (empty = done)"},
    {"Was fehlt?", "What is missing?"},
    {"Leeren", "Clear"},
    {"Häufig", "Frequent"},
    {"Zur Liste", "To list"},
    {"Häufige Waren antippen", "Tap frequent items"},
    {"Einkauf: %d offen", "Shopping: %d open"},
    {"Auf die Liste gesetzt.", "Added to the list."},
};

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        posten = liste_neu();
        haeufig = liste_neu();
        laden();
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
        liste_frei(posten);
        liste_frei(haeufig);
        return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

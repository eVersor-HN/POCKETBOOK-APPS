/* Gartenkalender - was wann zu tun ist, und die eigenen Beete.
 *
 * Eingebaut ist eine Tabelle gängiger Gemüse und Kräuter mit den Monaten
 * für Vorziehen im Haus, Aussaat im Freien, Auspflanzen und Ernte, für
 * mittleres Klima in Mitteleuropa. Frostgrenzen: Eisheilige Mitte Mai,
 * erster Frost meist Oktober. Wer weiter nördlich oder in den Bergen
 * gärtnert, rechnet zwei Wochen dazu.
 *
 * Monatsansicht:  alles, was in diesem Monat ansteht, nach Tätigkeit.
 * Pflanzenliste:  alphabetisch; antippen zeigt das ganze Jahr der Pflanze.
 * Beete:          eigene Einträge in /mnt/ext1/Daten/garten_beete.txt:
 *                 Beet  Kultur  Datum  Notiz
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "garten_beete.txt"

/* Monate als Bits: Bit 0 = Januar */
#define M(a) (1 << ((a) - 1))
typedef struct { const char *name; int vorziehen, aussaat, pflanzen, ernte; } Pflanze;

static const Pflanze P[] = {
    {"Bohnen (Busch)", 0, M(5)|M(6)|M(7), 0, M(7)|M(8)|M(9)},
    {"Bohnen (Stangen)", 0, M(5)|M(6), 0, M(7)|M(8)|M(9)},
    {"Erbsen", 0, M(3)|M(4)|M(5), 0, M(6)|M(7)},
    {"Feldsalat", 0, M(8)|M(9)|M(10), 0, M(10)|M(11)|M(3)|M(4)},
    {"Grünkohl", M(5), M(5)|M(6), M(6)|M(7), M(11)|M(12)|M(1)|M(2)},
    {"Gurken", M(4), M(5), M(5)|M(6), M(7)|M(8)|M(9)},
    {"Kartoffeln", 0, 0, M(4)|M(5), M(7)|M(8)|M(9)},
    {"Karotten", 0, M(3)|M(4)|M(5)|M(6)|M(7), 0, M(6)|M(7)|M(8)|M(9)|M(10)},
    {"Knoblauch", 0, 0, M(10)|M(11)|M(3), M(7)|M(8)},
    {"Kohlrabi", M(2)|M(3), M(4)|M(5)|M(6)|M(7), M(4)|M(5)|M(6)|M(7)|M(8), M(6)|M(7)|M(8)|M(9)|M(10)},
    {"Kopfsalat", M(2)|M(3), M(4)|M(5)|M(6)|M(7)|M(8), M(4)|M(5)|M(6)|M(7)|M(8), M(5)|M(6)|M(7)|M(8)|M(9)|M(10)},
    {"Kürbis", M(4), M(5), M(5)|M(6), M(9)|M(10)},
    {"Lauch", M(1)|M(2)|M(3), M(3)|M(4), M(5)|M(6)|M(7), M(9)|M(10)|M(11)|M(12)|M(1)|M(2)},
    {"Mangold", 0, M(4)|M(5)|M(6)|M(7), 0, M(6)|M(7)|M(8)|M(9)|M(10)},
    {"Paprika", M(2)|M(3), 0, M(5), M(8)|M(9)|M(10)},
    {"Pastinaken", 0, M(3)|M(4)|M(5), 0, M(10)|M(11)|M(12)|M(1)|M(2)},
    {"Radieschen", 0, M(3)|M(4)|M(5)|M(6)|M(7)|M(8)|M(9), 0, M(4)|M(5)|M(6)|M(7)|M(8)|M(9)|M(10)},
    {"Rote Bete", 0, M(4)|M(5)|M(6)|M(7), 0, M(7)|M(8)|M(9)|M(10)},
    {"Rotkohl, Weißkohl", M(2)|M(3), M(4), M(5)|M(6), M(8)|M(9)|M(10)|M(11)},
    {"Spinat", 0, M(3)|M(4)|M(8)|M(9), 0, M(4)|M(5)|M(6)|M(10)|M(11)},
    {"Tomaten", M(2)|M(3), 0, M(5), M(7)|M(8)|M(9)|M(10)},
    {"Zucchini", M(4), M(5), M(5)|M(6), M(7)|M(8)|M(9)|M(10)},
    {"Zwiebeln (Steckzwiebeln)", 0, 0, M(3)|M(4), M(7)|M(8)},
    {"Zwiebeln (Saat)", 0, M(3)|M(4), 0, M(8)|M(9)},
    {"Basilikum", M(3)|M(4), M(5)|M(6), M(5)|M(6), M(6)|M(7)|M(8)|M(9)},
    {"Dill", 0, M(4)|M(5)|M(6)|M(7), 0, M(6)|M(7)|M(8)|M(9)},
    {"Petersilie", M(2)|M(3), M(3)|M(4)|M(5)|M(6)|M(7), M(4)|M(5), M(5)|M(6)|M(7)|M(8)|M(9)|M(10)|M(11)},
    {"Schnittlauch", M(2)|M(3), M(3)|M(4)|M(5), M(4)|M(5), M(4)|M(5)|M(6)|M(7)|M(8)|M(9)|M(10)},
    {"Erdbeeren", 0, 0, M(7)|M(8)|M(9), M(6)|M(7)},
    {"Himbeeren", 0, 0, M(10)|M(11)|M(3), M(6)|M(7)|M(8)|M(9)},
    {"Obstbäume", 0, 0, M(10)|M(11)|M(3)|M(4), M(7)|M(8)|M(9)|M(10)},
    {"Gründüngung (Phacelia)", 0, M(4)|M(5)|M(6)|M(7)|M(8)|M(9), 0, 0},
};
#define N_P (int)(sizeof P / sizeof P[0])

static const char *SPRACHE[][2] = {
    {"Gartenkalender", "Garden calendar"}, {"Pflanzen", "Plants"}, {"Beete", "Beds"}, {"Monat", "Month"},
    {"Vorziehen im Haus", "Sow indoors"}, {"Aussaat im Freien", "Sow outdoors"}, {"Auspflanzen", "Plant out"},
    {"Ernte", "Harvest"}, {"Vorziehen: %s", "Indoors: %s"}, {"Aussaat: %s", "Sow outdoors: %s"},
    {"Auspflanzen: %s", "Plant out: %s"}, {"Ernte: %s", "Harvest: %s"}, {"-", "-"},
    {"Beet (z. B. Beet 2, Balkon)", "Bed (e.g. bed 2, balcony)"}, {"Kultur", "Crop"},
    {"Datum JJJJ-MM-TT (leer = heute)", "Date YYYY-MM-DD (empty = today)"}, {"Notiz", "Note"},
    {"Diesen Beeteintrag löschen?", "Delete this bed entry?"},
    {"Nichts angelegt. Unten »Neu« antippen.", "Nothing yet. Tap »New« below."},
    {"Bohnen (Busch)", "Beans (bush)"}, {"Bohnen (Stangen)", "Beans (pole)"}, {"Erbsen", "Peas"},
    {"Feldsalat", "Lamb's lettuce"}, {"Grünkohl", "Kale"}, {"Gurken", "Cucumbers"}, {"Kartoffeln", "Potatoes"},
    {"Karotten", "Carrots"}, {"Knoblauch", "Garlic"}, {"Kohlrabi", "Kohlrabi"}, {"Kopfsalat", "Lettuce"},
    {"Kürbis", "Pumpkin"}, {"Lauch", "Leek"}, {"Mangold", "Chard"}, {"Paprika", "Peppers"},
    {"Pastinaken", "Parsnips"}, {"Radieschen", "Radishes"}, {"Rote Bete", "Beetroot"},
    {"Rotkohl, Weißkohl", "Red and white cabbage"}, {"Spinat", "Spinach"}, {"Tomaten", "Tomatoes"},
    {"Zucchini", "Courgettes"}, {"Zwiebeln (Steckzwiebeln)", "Onions (sets)"}, {"Zwiebeln (Saat)", "Onions (seed)"},
    {"Basilikum", "Basil"}, {"Dill", "Dill"}, {"Petersilie", "Parsley"}, {"Schnittlauch", "Chives"},
    {"Erdbeeren", "Strawberries"}, {"Himbeeren", "Raspberries"}, {"Obstbäume", "Fruit trees"},
    {"Gründüngung (Phacelia)", "Green manure (phacelia)"},
    {"Jan", "Jan"}, {"Feb", "Feb"}, {"Mär", "Mar"}, {"Apr", "Apr"}, {"Mai", "May"}, {"Jun", "Jun"},
    {"Jul", "Jul"}, {"Aug", "Aug"}, {"Sep", "Sep"}, {"Okt", "Oct"}, {"Nov", "Nov"}, {"Dez", "Dec"},
};

static const char *MONATE[] = {"Januar","Februar","März","April","Mai","Juni","Juli","August","September","Oktober","November","Dezember"};
static const char *KURZ[] = {"Jan","Feb","Mär","Apr","Mai","Jun","Jul","Aug","Sep","Okt","Nov","Dez"};

static int ansicht = 0;             /* 0 Monat, 1 Pflanzen, 2 Pflanze einzeln, 3 Beete, 4 Beet einzeln */
static int monat = 1;
static int erste = 0, gewaehlt = -1;
static Liste *beete;
static char entwurf[MAX_LAENGE];
static int neu_angelegt = 0;

/* Zeilen der Monatsansicht: Überschriften und Pflanzen */
static char mzeile[N_P * 4 + 8][80];
static int mfett[N_P * 4 + 8];
static int m_n = 0;

static const char *FELDER[] = { "Beet (z. B. Beet 2, Balkon)", "Kultur", "Datum JJJJ-MM-TT (leer = heute)", "Notiz" };

static void zeichne(void);

static void monate_text(int bits, char *aus, int n)
{
    int i, k = 0;
    aus[0] = 0;
    for (i = 0; i < 12; i++) if (bits & (1 << i)) k += snprintf(aus + k, n - k, "%s%s", k ? " " : "", T(KURZ[i]));
    if (!k) snprintf(aus, n, "%s", T("-"));
}

static void monat_bauen(void)
{
    static const char *UEBER[] = { "Vorziehen im Haus", "Aussaat im Freien", "Auspflanzen", "Ernte" };
    int t, i;
    m_n = 0;
    for (t = 0; t < 4; t++) {
        int kopf = m_n, treffer = 0;
        snprintf(mzeile[m_n], 80, "%s", T(UEBER[t])); mfett[m_n++] = 1;
        for (i = 0; i < N_P; i++) {
            int bits = t == 0 ? P[i].vorziehen : t == 1 ? P[i].aussaat : t == 2 ? P[i].pflanzen : P[i].ernte;
            if (bits & M(monat)) { snprintf(mzeile[m_n], 80, "   %s", T(P[i].name)); mfett[m_n++] = 0; treffer++; }
        }
        if (!treffer) m_n = kopf;
    }
}

/* ---------- Beete ---------- */

static void speichern(void) { if (!liste_speichern(beete, DATEI)) ui_hinweis("Die Datei ließ sich nicht schreiben."); }

static void formular_fertig(void)
{
    char b[MAX_LAENGE];
    feld(entwurf, 0, b, sizeof b);
    if (!b[0]) { ui_hinweis("Ohne Namen wird nichts gespeichert."); zeichne(); return; }
    { char d[32], h[32]; feld(entwurf, 2, d, sizeof d); if (!d[0] || !datum_gueltig(d)) { heute(h, sizeof h); feld_setzen(entwurf, 2, h, sizeof entwurf); } }
    if (neu_angelegt) liste_anhaengen(beete, entwurf); else if (gewaehlt >= 0) liste_setzen(beete, gewaehlt, entwurf);
    neu_angelegt = 0;
    speichern();
    ansicht = 3; gewaehlt = -1;
    zeichne();
}

static void k_beet_neu(void)
{
    char h[32];
    heute(h, sizeof h);
    neu_angelegt = 1;
    (void)h; entwurf[0] = 0;
    ui_formular(FELDER, 4, entwurf, sizeof entwurf, formular_fertig);
}

static void k_beet_aendern(void)
{
    if (gewaehlt < 0) return;
    neu_angelegt = 0;
    snprintf(entwurf, sizeof entwurf, "%s", beete->zeile[gewaehlt]);
    ui_formular(FELDER, 4, entwurf, sizeof entwurf, formular_fertig);
}

static void loeschen_wirklich(void)
{
    if (gewaehlt < 0) return;
    liste_loeschen(beete, gewaehlt);
    speichern();
    ansicht = 3; gewaehlt = -1;
    zeichne();
}

static void k_beet_loeschen(void) { ui_frage("Diesen Beeteintrag löschen?", loeschen_wirklich); }

/* ---------- Navigation ---------- */

static void k_monat(void)    { ansicht = 0; erste = 0; zeichne(); }
static void k_pflanzen(void) { ansicht = 1; erste = 0; gewaehlt = -1; zeichne(); }
static void k_beete(void)    { ansicht = 3; erste = 0; gewaehlt = -1; zeichne(); }
static void k_rueck(void)    { if (--monat < 1) monat = 12; erste = 0; zeichne(); }
static void k_vor(void)      { if (++monat > 12) monat = 1; erste = 0; zeichne(); }
static void k_zurueck(void)  { int p = ui_zeilen_je_seite(); erste -= p; if (erste < 0) erste = 0; zeichne(); }
static void k_weiter(void)
{
    int p = ui_zeilen_je_seite(), n = ansicht == 0 ? m_n : ansicht == 1 ? N_P : beete->anzahl;
    if (erste + p < n) erste += p;
    zeichne();
}

static void k_ende(void) { CloseApp(); }
static Knopf kn_monat[5]  = { { "Zurück", k_ende }, { "Pflanzen", k_pflanzen }, { "Beete", k_beete }, { "<", k_rueck }, { ">", k_vor } };
static Knopf kn_liste[4]  = { { "Zurück", k_monat }, { "Beete", k_beete }, { "<", k_zurueck }, { ">", k_weiter } };
static Knopf kn_pflanze[1] = { { "Zurück", k_pflanzen } };
static Knopf kn_beete[4]  = { { "Zurück", k_monat }, { "Neu", k_beet_neu }, { "<", k_zurueck }, { ">", k_weiter } };
static Knopf kn_beet[3]   = { { "Zurück", k_beete }, { "Ändern", k_beet_aendern }, { "Löschen", k_beet_loeschen } };

/* ---------- Zeichnen ---------- */

static void monat_zeile(int i, int x, int y, int b, int h)
{
    if (mfett[i]) ui_fett(x, y, b, h, mzeile[i], ALIGN_LEFT); else ui_text(x, y, b, h, mzeile[i], ALIGN_LEFT);
}

static void pflanzen_zeile(int i, int x, int y, int b, int h)
{
    char e[64];
    int sp = ui_spalte_rechts();
    monate_text(P[i].ernte, e, sizeof e);
    ui_text(x, y, b - sp, h, T(P[i].name), ALIGN_LEFT);
    ui_klein(x + b - sp, y, sp, h, e, ALIGN_RIGHT);
}

static void beet_zeile(int i, int x, int y, int b, int h)
{
    char beet[64], kultur[64], d[32], links[160];
    int sp = ui_spalte_rechts();
    feld(beete->zeile[i], 0, beet, sizeof beet); feld(beete->zeile[i], 1, kultur, sizeof kultur);
    feld(beete->zeile[i], 2, d, sizeof d);
    snprintf(links, sizeof links, "%s: %s", beet, kultur);
    ui_text(x, y, b - sp, h, links, ALIGN_LEFT);
    ui_klein(x + b - sp, y, sp, h, d, ALIGN_RIGHT);
}

static void zeichne(void)
{
    int b = ui_breite(), zh = ui_zeilenhoehe(), rand = ui_rand(), y;
    char t[128], m[64];
    if (ansicht == 0) {
        monat_bauen();
        snprintf(t, sizeof t, "%s: %s", T("Gartenkalender"), T(MONATE[monat - 1]));
        ui_seite(t, NULL, m_n, erste, monat_zeile, kn_monat, 5);
        ui_zeigen();
        return;
    }
    if (ansicht == 1) {
        ui_seite("Pflanzen", NULL, N_P, erste, pflanzen_zeile, kn_liste, 4);
        ui_zeigen();
        return;
    }
    if (ansicht == 2 && gewaehlt >= 0) {
        const Pflanze *p = &P[gewaehlt];
        ui_seite(T(p->name), NULL, 0, 0, NULL, kn_pflanze, 1);
        y = zh + zh / 2;
        monate_text(p->vorziehen, m, sizeof m); snprintf(t, sizeof t, T("Vorziehen: %s"), m);
        ui_text(rand, y, b - 2 * rand, zh, t, ALIGN_LEFT); y += zh;
        monate_text(p->aussaat, m, sizeof m); snprintf(t, sizeof t, T("Aussaat: %s"), m);
        ui_text(rand, y, b - 2 * rand, zh, t, ALIGN_LEFT); y += zh;
        monate_text(p->pflanzen, m, sizeof m); snprintf(t, sizeof t, T("Auspflanzen: %s"), m);
        ui_text(rand, y, b - 2 * rand, zh, t, ALIGN_LEFT); y += zh;
        monate_text(p->ernte, m, sizeof m); snprintf(t, sizeof t, T("Ernte: %s"), m);
        ui_fett(rand, y, b - 2 * rand, zh, t, ALIGN_LEFT);
        ui_zeigen();
        return;
    }
    if (ansicht == 4 && gewaehlt >= 0) {
        char beet[64], kultur[64], d[32], notiz[MAX_LAENGE];
        feld(beete->zeile[gewaehlt], 0, beet, sizeof beet); feld(beete->zeile[gewaehlt], 1, kultur, sizeof kultur);
        feld(beete->zeile[gewaehlt], 2, d, sizeof d); feld(beete->zeile[gewaehlt], 3, notiz, sizeof notiz);
        ui_seite(beet, NULL, 0, 0, NULL, kn_beet, 3);
        y = zh + zh / 2;
        ui_fett(rand, y, b - 2 * rand, zh, kultur, ALIGN_LEFT); y += zh;
        ui_klein(rand, y, b - 2 * rand, zh, d, ALIGN_LEFT); y += zh;
        ui_text(rand, y, b - 2 * rand, zh * 4, notiz, ALIGN_LEFT);
        ui_zeigen();
        return;
    }
    ansicht = 3;
    ui_seite("Beete", NULL, beete->anzahl, erste, beet_zeile, kn_beete, 4);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k, i;
    switch (ansicht) {
    case 0: k = ui_knopf_bei(x, y, 5); if (k >= 0) { kn_monat[k].tun(); return 1; }
            i = ui_zeile_bei(y, erste, m_n);
            if (i >= 0 && !mfett[i]) { int j; for (j = 0; j < N_P; j++) if (strcmp(mzeile[i] + 3, T(P[j].name)) == 0) { gewaehlt = j; ansicht = 2; zeichne(); return 1; } }
            return 0;
    case 1: k = ui_knopf_bei(x, y, 4); if (k >= 0) { kn_liste[k].tun(); return 1; }
            i = ui_zeile_bei(y, erste, N_P); if (i >= 0) { gewaehlt = i; ansicht = 2; zeichne(); return 1; } return 0;
    case 2: k = ui_knopf_bei(x, y, 1); if (k >= 0) kn_pflanze[k].tun(); return 1;
    case 3: k = ui_knopf_bei(x, y, 4); if (k >= 0) { kn_beete[k].tun(); return 1; }
            i = ui_zeile_bei(y, erste, beete->anzahl); if (i >= 0) { gewaehlt = i; ansicht = 4; zeichne(); return 1; } return 0;
    case 4: k = ui_knopf_bei(x, y, 3); if (k >= 0) kn_beet[k].tun(); return 1;
    }
    return 0;
}

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT: {
        char h[32]; int j;
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        heute(h, sizeof h);
        if (sscanf(h, "%d-%d", &j, &monat) != 2) monat = 1;
        beete = liste_neu();
        liste_laden(beete, DATEI);
        zeichne();
        return 1; }
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (p1 == IV_KEY_PREV) { if (ansicht == 0) k_rueck(); else k_zurueck(); return 1; }
        if (p1 == IV_KEY_NEXT) { if (ansicht == 0) k_vor(); else k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) { if (ansicht == 2) { k_pflanzen(); return 1; } if (ansicht == 4) { k_beete(); return 1; } if (ansicht) { k_monat(); return 1; } CloseApp(); }
        return 0;
    case EVT_EXIT: liste_frei(beete); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

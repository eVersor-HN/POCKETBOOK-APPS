/* Umrechner - Einheiten, Kochmaße, Temperatur, Verbrauch, alte Maße.
 *
 * Eine Kategorie wählen, eine Einheit, einen Wert eintippen: Die Liste zeigt
 * den Wert in allen Einheiten der Kategorie zugleich. Kein Rechnen mit der
 * Hand, kein Blättern in Tabellen.
 *
 * Jede Einheit hat einen Faktor zur Grundeinheit; Temperatur und Verbrauch
 * rechnen anders und sind gesondert behandelt. Die Zahlen werden nach
 * Größe gerundet: Was groß ist, braucht keine Nachkommastellen.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

typedef struct { const char *name; double faktor; } Einheit;
typedef struct { const char *name; const Einheit *e; int n; } Kategorie;

static const Einheit LAENGE[] = {
    {"Millimeter", 0.001}, {"Zentimeter", 0.01}, {"Meter", 1}, {"Kilometer", 1000},
    {"Zoll (inch)", 0.0254}, {"Fuß (foot)", 0.3048}, {"Yard", 0.9144}, {"Meile", 1609.344},
    {"Seemeile", 1852}, {"Elle (alt, ca.)", 0.6}, {"Klafter (alt, ca.)", 1.8},
};
static const Einheit GEWICHT[] = {
    {"Gramm", 1}, {"Kilogramm", 1000}, {"Tonne", 1000000}, {"Unze (oz)", 28.349523},
    {"Pfund (lb)", 453.59237}, {"Pfund (deutsch, 500 g)", 500}, {"Zentner (50 kg)", 50000},
    {"Karat", 0.2},
};
static const Einheit VOLUMEN[] = {
    {"Milliliter", 1}, {"Liter", 1000}, {"Teelöffel (5 ml)", 5}, {"Esslöffel (15 ml)", 15},
    {"Tasse (250 ml)", 250}, {"Cup (US)", 236.588}, {"Pint (US)", 473.176}, {"Pint (UK)", 568.261},
    {"Gallone (US)", 3785.41}, {"Gallone (UK)", 4546.09}, {"Kubikmeter", 1000000},
};
static const Einheit FLAECHE[] = {
    {"Quadratmeter", 1}, {"Ar", 100}, {"Hektar", 10000}, {"Quadratkilometer", 1000000},
    {"Quadratfuß", 0.09290304}, {"Acre", 4046.856}, {"Morgen (alt, ca.)", 2500},
};
static const Einheit TEMPO[] = {
    {"km/h", 1}, {"m/s", 3.6}, {"mph", 1.609344}, {"Knoten", 1.852},
};
static const Einheit ZEIT[] = {
    {"Sekunden", 1}, {"Minuten", 60}, {"Stunden", 3600}, {"Tage", 86400}, {"Wochen", 604800},
};
static const Einheit ENERGIE[] = {
    {"Kilojoule", 1}, {"Kilokalorien", 4.184}, {"Wattstunden", 3.6}, {"Kilowattstunden", 3600},
};
static const Einheit DRUCK[] = {
    {"Hektopascal (mbar)", 1}, {"Bar", 1000}, {"psi", 68.9476}, {"mmHg", 1.33322}, {"atm", 1013.25},
};
/* Temperatur und Verbrauch: Namen nur zur Anzeige, gerechnet wird gesondert */
static const Einheit TEMPERATUR[] = { {"Grad Celsius", 1}, {"Grad Fahrenheit", 1}, {"Kelvin", 1} };
static const Einheit VERBRAUCH[]  = { {"Liter je 100 km", 1}, {"km je Liter", 1}, {"mpg (US)", 1}, {"mpg (UK)", 1} };

static const Kategorie KAT[] = {
    {"Länge", LAENGE, 11}, {"Gewicht", GEWICHT, 8}, {"Volumen und Kochmaße", VOLUMEN, 11},
    {"Temperatur", TEMPERATUR, 3}, {"Fläche", FLAECHE, 7}, {"Geschwindigkeit", TEMPO, 4},
    {"Verbrauch", VERBRAUCH, 4}, {"Zeit", ZEIT, 5}, {"Energie", ENERGIE, 4}, {"Druck", DRUCK, 5},
};
#define N_KAT (int)(sizeof KAT / sizeof KAT[0])
enum { K_TEMPERATUR = 3, K_VERBRAUCH = 6 };

static const char *SPRACHE[][2] = {
    {"Umrechner", "Converter"}, {"Länge", "Length"}, {"Gewicht", "Weight"},
    {"Volumen und Kochmaße", "Volume and cooking"}, {"Temperatur", "Temperature"}, {"Fläche", "Area"},
    {"Geschwindigkeit", "Speed"}, {"Verbrauch", "Fuel consumption"}, {"Zeit", "Time"},
    {"Energie", "Energy"}, {"Druck", "Pressure"},
    {"Millimeter", "Millimetres"}, {"Zentimeter", "Centimetres"}, {"Meter", "Metres"}, {"Kilometer", "Kilometres"},
    {"Zoll (inch)", "Inches"}, {"Fuß (foot)", "Feet"}, {"Meile", "Miles"}, {"Seemeile", "Nautical miles"},
    {"Elle (alt, ca.)", "Ell (old, approx.)"}, {"Klafter (alt, ca.)", "Fathom (old, approx.)"},
    {"Gramm", "Grams"}, {"Kilogramm", "Kilograms"}, {"Tonne", "Tonnes"}, {"Unze (oz)", "Ounces"},
    {"Pfund (lb)", "Pounds (lb)"}, {"Pfund (deutsch, 500 g)", "German pound (500 g)"},
    {"Zentner (50 kg)", "Zentner (50 kg)"}, {"Karat", "Carats"},
    {"Milliliter", "Millilitres"}, {"Liter", "Litres"}, {"Teelöffel (5 ml)", "Teaspoons (5 ml)"},
    {"Esslöffel (15 ml)", "Tablespoons (15 ml)"}, {"Tasse (250 ml)", "Cups (250 ml)"},
    {"Gallone (US)", "Gallons (US)"}, {"Gallone (UK)", "Gallons (UK)"}, {"Kubikmeter", "Cubic metres"},
    {"Quadratmeter", "Square metres"}, {"Ar", "Ares"}, {"Hektar", "Hectares"}, {"Quadratkilometer", "Square kilometres"},
    {"Quadratfuß", "Square feet"}, {"Acre", "Acres"}, {"Morgen (alt, ca.)", "Morgen (old, approx.)"},
    {"Knoten", "Knots"}, {"Sekunden", "Seconds"}, {"Minuten", "Minutes"}, {"Stunden", "Hours"},
    {"Tage", "Days"}, {"Wochen", "Weeks"}, {"Kilojoule", "Kilojoules"}, {"Kilokalorien", "Kilocalories"},
    {"Wattstunden", "Watt-hours"}, {"Kilowattstunden", "Kilowatt-hours"},
    {"Hektopascal (mbar)", "Hectopascal (mbar)"}, {"Grad Celsius", "Degrees Celsius"},
    {"Grad Fahrenheit", "Degrees Fahrenheit"}, {"Liter je 100 km", "Litres per 100 km"},
    {"km je Liter", "km per litre"},
    {"Kategorie", "Category"}, {"Einheit", "Unit"}, {"Wert", "Value"},
    {"Welche Einheit hat der Wert?", "Which unit is the value in?"},
    {"Wert eingeben", "Enter value"}, {"%s: %s %s", "%s: %s %s"},
    {"Oben rechts steht die Eingabe, darunter der Wert in allen anderen Einheiten.", "Top right shows the input, below it the value in every other unit."},
};

static int kat = 0, einheit = 2;
static double wert = 1;
static const char *namen[16];

static void zeichne(void);

static void zahl_text(double v, char *aus, int n)
{
    double a = fabs(v);
    if (a >= 100000) snprintf(aus, n, "%.0f", v);
    else if (a >= 100) snprintf(aus, n, "%.1f", v);
    else if (a >= 1) snprintf(aus, n, "%.3f", v);
    else if (a == 0) snprintf(aus, n, "0");
    else snprintf(aus, n, "%.5g", v);
    /* Nachkommanullen weg, deutsches Komma */
    if (strchr(aus, '.')) {
        char *e = aus + strlen(aus) - 1;
        while (*e == '0') *e-- = 0;
        if (*e == '.') *e = 0;
        if (!sprache_englisch()) { char *p = strchr(aus, '.'); if (p) *p = ','; }
    }
}

/* Wert in Einheit »von« nach Einheit »nach« derselben Kategorie */
static double rechnen(double v, int von, int nach)
{
    const Kategorie *k = &KAT[kat];
    double c;
    if (kat == K_TEMPERATUR) {
        if (von == 1) c = (v - 32) * 5 / 9; else if (von == 2) c = v - 273.15; else c = v;
        if (nach == 1) return c * 9 / 5 + 32;
        if (nach == 2) return c + 273.15;
        return c;
    }
    if (kat == K_VERBRAUCH) {
        double l100;                                /* Grundmaß: Liter je 100 km */
        if (v == 0) return 0;
        if (von == 1) l100 = 100 / v; else if (von == 2) l100 = 235.215 / v;
        else if (von == 3) l100 = 282.481 / v; else l100 = v;
        if (nach == 1) return 100 / l100;
        if (nach == 2) return 235.215 / l100;
        if (nach == 3) return 282.481 / l100;
        return l100;
    }
    return v * k->e[von].faktor / k->e[nach].faktor;
}

static void zeile_zeichnen(int i, int x, int y, int b, int h)
{
    char zahl[48];
    int sp = ui_spalte_rechts();
    zahl_text(rechnen(wert, einheit, i), zahl, sizeof zahl);
    if (i == einheit) { ui_fett(x, y, b - sp, h, T(KAT[kat].e[i].name), ALIGN_LEFT); ui_fett(x + b - sp, y, sp, h, zahl, ALIGN_RIGHT); }
    else { ui_text(x, y, b - sp, h, T(KAT[kat].e[i].name), ALIGN_LEFT); ui_text(x + b - sp, y, sp, h, zahl, ALIGN_RIGHT); }
}

static void wert_fertig(char *text)
{
    char p[32];
    int i, k = 0;
    if (text) {
        for (i = 0; text[i] && k < 30; i++) p[k++] = text[i] == ',' ? '.' : text[i];
        p[k] = 0;
        wert = atof(p);
    }
    zeichne();
}

static void k_wert(void) { ui_zahl("Wert eingeben", "", wert_fertig); }

static void einheit_gewaehlt(int i)
{
    if (i >= 0) einheit = i;
    k_wert();
}

static void k_einheit(void)
{
    int i;
    for (i = 0; i < KAT[kat].n; i++) namen[i] = KAT[kat].e[i].name;
    ui_wahl("Welche Einheit hat der Wert?", namen, KAT[kat].n, einheit_gewaehlt);
}

static void kategorie_gewaehlt(int i)
{
    if (i < 0) { zeichne(); return; }
    kat = i; einheit = 0;
    if (kat == 0) einheit = 2;              /* Meter */
    if (kat == 1) einheit = 1;              /* Kilogramm */
    if (kat == 2) einheit = 1;              /* Liter */
    k_einheit();
}

static void k_kategorie(void)
{
    int i;
    for (i = 0; i < N_KAT; i++) namen[i] = KAT[i].name;
    ui_wahl("Kategorie", namen, N_KAT, kategorie_gewaehlt);
}

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe[4] = { { "Zurück", k_ende }, { "Kategorie", k_kategorie }, { "Einheit", k_einheit }, { "Wert", k_wert } };

static void zeichne(void)
{
    char titel[128], zahl[48];
    zahl_text(wert, zahl, sizeof zahl);
    snprintf(titel, sizeof titel, T("%s: %s %s"), T(KAT[kat].name), zahl, T(KAT[kat].e[einheit].name));
    ui_seite(titel, NULL, KAT[kat].n, 0, zeile_zeichnen, knoepfe, 4);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k = ui_knopf_bei(x, y, 4), i;
    if (k >= 0) { knoepfe[k].tun(); return 1; }
    i = ui_zeile_bei(y, 0, KAT[kat].n);
    if (i >= 0) { einheit = i; k_wert(); return 1; }
    return 0;
}

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS: if (p1 == IV_KEY_BACK) CloseApp(); return 0;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

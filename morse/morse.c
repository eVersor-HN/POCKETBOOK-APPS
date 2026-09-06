/* Morse - Übersetzer, Blinkgeber, Trainer und Tabelle.
 *
 * Übersetzen: Text eintippen, darunter steht er in Morsezeichen.
 * Blinken:    Der Bildschirm gibt den Text als Lichtsignal: eine große
 *             Fläche wird für Punkt und Strich schwarz. E-Ink ist träge,
 *             deshalb ist die Grundzeit lang (400 ms je Punkt); für ein
 *             Signal über Entfernung reicht das.
 * Üben:       Ein zufälliges Zeichen wird als Morsecode gezeigt; wer es
 *             erkannt hat, tippt »Lösung«. Trefferzähler läuft mit.
 * Tabelle:    Alle Zeichen zum Nachschlagen.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

typedef struct { const char *zeichen; const char *code; } Morse;
static const Morse TABELLE[] = {
    {"A", ".-"}, {"B", "-..."}, {"C", "-.-."}, {"D", "-.."}, {"E", "."}, {"F", "..-."},
    {"G", "--."}, {"H", "...."}, {"I", ".."}, {"J", ".---"}, {"K", "-.-"}, {"L", ".-.."},
    {"M", "--"}, {"N", "-."}, {"O", "---"}, {"P", ".--."}, {"Q", "--.-"}, {"R", ".-."},
    {"S", "..."}, {"T", "-"}, {"U", "..-"}, {"V", "...-"}, {"W", ".--"}, {"X", "-..-"},
    {"Y", "-.--"}, {"Z", "--.."},
    {"Ä", ".-.-"}, {"Ö", "---."}, {"Ü", "..--"}, {"CH", "----"}, {"ß", "...--.."},
    {"1", ".----"}, {"2", "..---"}, {"3", "...--"}, {"4", "....-"}, {"5", "....."},
    {"6", "-...."}, {"7", "--..."}, {"8", "---.."}, {"9", "----."}, {"0", "-----"},
    {".", ".-.-.-"}, {",", "--..--"}, {"?", "..--.."}, {"!", "-.-.--"}, {"/", "-..-."},
    {"=", "-...-"}, {"-", "-....-"}, {"@", ".--.-."},
    {"SOS", "...---..."},
};
#define N_TAB (int)(sizeof TABELLE / sizeof TABELLE[0])
#define N_UEBEN 36                      /* Buchstaben und Ziffern zum Üben */

static const char *SPRACHE[][2] = {
    {"Morse", "Morse"}, {"Text", "Text"}, {"Blinken", "Flash"}, {"Üben", "Practice"}, {"Tabelle", "Table"},
    {"Lösung", "Answer"}, {"Nächstes", "Next"}, {"Langsamer", "Slower"}, {"Schneller", "Faster"},
    {"Text zum Morsen", "Text to send"}, {"Blinkt: %s", "Flashing: %s"},
    {"Übung: %d von %d richtig", "Practice: %d of %d correct"},
    {"Welches Zeichen ist das?", "Which character is this?"}, {"Das war:", "That was:"},
    {"Punkt = %d ms", "Dot = %d ms"}, {"Morsetabelle", "Morse table"},
    {"Unten »Text« antippen und etwas eintippen. Der Text erscheint als Morsezeichen; »Blinken« sendet ihn als Lichtsignal über den ganzen Bildschirm.",
     "Tap »Text« below and type something. It appears in Morse; »Flash« sends it as a light signal across the whole screen."},
    {"Übersetzen", "Translate"}, {"Richtig", "Right"}, {"Falsch", "Wrong"},
};

static int ansicht = 0;             /* 0 Übersetzen, 1 Blinken, 2 Üben, 3 Tabelle */
static char text[256] = "SOS";
static int einheit = 400;           /* ms je Punkt */
static char sendung[2048];          /* Folge aus . - (Zeichenpause) / (Wortpause) */
static int sende_pos = 0;
static int uebung_zeichen = 0, uebung_gezeigt = 0, uebung_richtig = 0, uebung_gesamt = 0;
static int tab_erste = 0;

static void zeichne(void);

/* Ein Zeichen (auch Umlaut in UTF-8) in Morse; liefert die Länge des
 * verbrauchten Eingabezeichens in Byte. */
static int zeichen_code(const char *s, const char **code)
{
    int i, len = 1;
    char z[4] = {0};
    unsigned char c = (unsigned char)s[0];
    if (c >= 0xC0) len = (c >= 0xE0) ? 3 : 2;
    memcpy(z, s, len);
    if (len == 1 && z[0] >= 'a' && z[0] <= 'z') z[0] -= 32;
    if (len == 2 && z[0] == (char)0xC3) {
        /* ä ö ü -> Ä Ö Ü */
        if (z[1] == (char)0xA4) z[1] = (char)0x84;
        if (z[1] == (char)0xB6) z[1] = (char)0x96;
        if (z[1] == (char)0xBC) z[1] = (char)0x9C;
    }
    *code = 0;
    for (i = 0; i < N_TAB; i++) if (strcmp(TABELLE[i].zeichen, z) == 0) { *code = TABELLE[i].code; break; }
    return len;
}

static void uebersetzen(const char *t, char *aus, int n)
{
    int k = 0;
    const char *code;
    aus[0] = 0;
    while (*t && k < n - 12) {
        if (*t == ' ') { if (k) aus[k++] = '/'; aus[k++] = ' '; t++; continue; }
        t += zeichen_code(t, &code);
        if (code) { k += snprintf(aus + k, n - k, "%s ", code); }
    }
    aus[k] = 0;
}

/* ---------- Blinken ---------- */

static void blink_schritt(void);

static void flaeche(int schwarz)
{
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe();
    FillArea(0, zh * 2, b, h - zh * 2 - zh * 5 / 4 - zh, schwarz ? BLACK : WHITE);
    PartialUpdateBW(0, zh * 2, b, h - zh * 2 - zh * 5 / 4 - zh);
}

static void blink_schritt(void)
{
    char c;
    if (ansicht != 1) return;
    if (sende_pos >= (int)strlen(sendung)) { flaeche(0); ansicht = 0; zeichne(); return; }
    c = sendung[sende_pos++];
    if (c == '.') { flaeche(1); SetHardTimer("morse", blink_schritt, einheit); return; }
    if (c == '-') { flaeche(1); SetHardTimer("morse", blink_schritt, einheit * 3); return; }
    /* Pausen: zwischen Zeichenteilen 1, zwischen Zeichen 3, zwischen Wörtern 7 Einheiten */
    flaeche(0);
    if (c == ' ') SetHardTimer("morse", blink_schritt, einheit * 2);
    else if (c == '/') SetHardTimer("morse", blink_schritt, einheit * 4);
    else SetHardTimer("morse", blink_schritt, einheit);
}

static void sendung_bauen(void)
{
    /* Aus der Anzeigeform ". - . -  / " eine Schrittfolge mit Pausen dazwischen */
    char anzeige[1024];
    int i, k = 0;
    uebersetzen(text, anzeige, sizeof anzeige);
    for (i = 0; anzeige[i] && k < (int)sizeof sendung - 3; i++) {
        char c = anzeige[i];
        if (c == '.' || c == '-') {
            sendung[k++] = c;
            if (anzeige[i + 1] == '.' || anzeige[i + 1] == '-') sendung[k++] = 'p';   /* kurze Pause */
        } else if (c == ' ' || c == '/') sendung[k++] = c;
    }
    sendung[k] = 0;
    sende_pos = 0;
}

/* ---------- Knoepfe ---------- */

static void text_fertig(char *t)
{
    if (t && t[0]) snprintf(text, sizeof text, "%s", t);
    kuerzen(text);
    ansicht = 0;
    zeichne();
}

static void k_text(void)     { ui_eingabe("Text zum Morsen", text, text_fertig); }
static void k_blinken(void)
{
    ansicht = 1;
    sendung_bauen();
    zeichne();
    SetHardTimer("morse", blink_schritt, 1500);
}
static void k_stopp(void)    { ClearTimer(blink_schritt); flaeche(0); ansicht = 0; zeichne(); }
static void k_tabelle(void)  { ansicht = 3; tab_erste = 0; zeichne(); }
static void k_uebersetzen(void) { ansicht = 0; zeichne(); }

static void naechste_uebung(void)
{
    uebung_zeichen = rand() % N_UEBEN;
    if (uebung_zeichen >= 26) uebung_zeichen += 5;          /* Umlaute und CH überspringen */
    uebung_gezeigt = 0;
}

static void k_ueben(void)    { ansicht = 2; naechste_uebung(); zeichne(); }
static void k_loesung(void)  { if (!uebung_gezeigt) { uebung_gezeigt = 1; zeichne(); } }
static void k_richtig(void)  { if (uebung_gezeigt) { uebung_richtig++; uebung_gesamt++; naechste_uebung(); zeichne(); } }
static void k_falsch(void)   { if (uebung_gezeigt) { uebung_gesamt++; naechste_uebung(); zeichne(); } }
static void k_langsamer(void){ if (einheit < 1000) einheit += 100; zeichne(); }
static void k_schneller(void){ if (einheit > 200) einheit -= 100; zeichne(); }
static void k_tab_zurueck(void) { int p = ui_zeilen_je_seite(); tab_erste -= p; if (tab_erste < 0) tab_erste = 0; zeichne(); }
static void k_tab_weiter(void)  { int p = ui_zeilen_je_seite(); if (tab_erste + p < N_TAB) tab_erste += p; zeichne(); }

static void k_ende(void) { ClearTimer(blink_schritt); CloseApp(); }

static Knopf kn_text[5] = { { "Zurück", k_ende }, { "Text", k_text }, { "Blinken", k_blinken }, { "Üben", k_ueben }, { "Tabelle", k_tabelle } };
static Knopf kn_blink[3] = { { "Zurück", k_stopp }, { "Langsamer", k_langsamer }, { "Schneller", k_schneller } };
static Knopf kn_ueben[4] = { { "Zurück", k_uebersetzen }, { "Lösung", k_loesung }, { "Richtig", k_richtig }, { "Falsch", k_falsch } };
static Knopf kn_tab[3]   = { { "Zurück", k_uebersetzen }, { "<", k_tab_zurueck }, { ">", k_tab_weiter } };

/* ---------- Zeichnen ---------- */

static ifont *f_code;

static void code_gross(int x, int y, int b, int h, const char *code)
{
    /* Punkte und Striche als Formen, nicht als Schrift: besser lesbar */
    int zh = ui_zeilenhoehe(), d = zh / 3, strich = zh, abstand = zh / 4, gesamt = 0, i, cx;
    for (i = 0; code[i]; i++) gesamt += (code[i] == '.' ? d : strich) + abstand;
    cx = x + (b - gesamt) / 2;
    if (cx < x) cx = x;
    for (i = 0; code[i]; i++) {
        int cy = y + h / 2;
        if (code[i] == '.') { int r; for (r = 0; r <= d / 2; r++) DrawCircle(cx + d / 2, cy, r, BLACK); cx += d + abstand; }
        else { FillArea(cx, cy - d / 2, strich, d, BLACK); cx += strich + abstand; }
    }
}

static void tab_zeile(int i, int x, int y, int b, int h)
{
    ui_fett(x, y, b / 4, h, TABELLE[i].zeichen, ALIGN_LEFT);
    code_gross(x + b / 4, y, b * 3 / 4, h, TABELLE[i].code);
}

static void zeichne(void)
{
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), rand = ui_rand();
    char anzeige[1024], t[128];

    if (ansicht == 3) {
        ui_seite("Morsetabelle", NULL, N_TAB, tab_erste, tab_zeile, kn_tab, 3);
        ui_zeigen();
        return;
    }
    if (ansicht == 1) {
        snprintf(t, sizeof t, T("Blinkt: %s"), text);
        ui_seite(t, NULL, 0, 0, NULL, kn_blink, 3);
        snprintf(t, sizeof t, T("Punkt = %d ms"), einheit);
        ui_klein(rand, h - zh * 5 / 4 - zh, b - 2 * rand, zh, t, ALIGN_CENTER);
        ui_zeigen();
        return;
    }
    if (ansicht == 2) {
        snprintf(t, sizeof t, T("Übung: %d von %d richtig"), uebung_richtig, uebung_gesamt);
        ui_seite(t, NULL, 0, 0, NULL, kn_ueben, 4);
        ui_text(rand, zh * 2, b - 2 * rand, zh, T("Welches Zeichen ist das?"), ALIGN_CENTER);
        code_gross(rand, zh * 3, b - 2 * rand, zh * 2, TABELLE[uebung_zeichen].code);
        if (uebung_gezeigt) {
            ui_klein(rand, zh * 6, b - 2 * rand, zh, T("Das war:"), ALIGN_CENTER);
            SetFont(f_code, BLACK);
            DrawTextRect(0, zh * 7, b, zh * 3, TABELLE[uebung_zeichen].zeichen, ALIGN_CENTER | VALIGN_MIDDLE);
        }
        ui_zeigen();
        return;
    }
    ansicht = 0;
    ui_seite("Morse", NULL, 0, 0, NULL, kn_text, 5);
    ui_fett(rand, zh + zh / 3, b - 2 * rand, zh * 2, text, ALIGN_LEFT);
    uebersetzen(text, anzeige, sizeof anzeige);
    SetFont(f_code, BLACK);
    DrawTextRect(rand, zh * 3 + zh / 2, b - 2 * rand, h - zh * 6, anzeige, ALIGN_LEFT);
    ui_klein(rand, h - zh * 5 / 4 - zh * 2, b - 2 * rand, zh * 2,
             T("Unten »Text« antippen und etwas eintippen. Der Text erscheint als Morsezeichen; »Blinken« sendet ihn als Lichtsignal über den ganzen Bildschirm."),
             ALIGN_LEFT);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k;
    if (ansicht == 1) { k = ui_knopf_bei(x, y, 3); if (k >= 0) kn_blink[k].tun(); return 1; }
    if (ansicht == 2) { k = ui_knopf_bei(x, y, 4); if (k >= 0) kn_ueben[k].tun(); return 1; }
    if (ansicht == 3) { k = ui_knopf_bei(x, y, 3); if (k >= 0) kn_tab[k].tun(); return 1; }
    k = ui_knopf_bei(x, y, 5);
    if (k >= 0) { kn_text[k].tun(); return 1; }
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
        f_code = OpenFont(DEFAULTFONTB, ui_zeilenhoehe() * 4 / 5, 1);
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (p1 == IV_KEY_BACK) { if (ansicht == 1) { k_stopp(); return 1; } if (ansicht) { k_uebersetzen(); return 1; } CloseApp(); }
        return 0;
    case EVT_EXIT: ClearTimer(blink_schritt); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

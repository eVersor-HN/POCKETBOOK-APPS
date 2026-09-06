/* Takt - Taktgeber fuer die Herzdruckmassage.
 *
 * Der Bildschirm blinkt im eingestellten Takt und zaehlt mit. Empfohlen sind
 * 100 bis 120 Druecke je Minute; voreingestellt sind 110. Nach 30 Druecken
 * erscheint der Hinweis auf zwei Beatmungen, danach zaehlt es weiter.
 *
 * E-Ink kann nicht schnell blinken. Deshalb wird nur ein kleiner Balken
 * schwarz und wieder weiss geschaltet, mit der schnellen Teilauffrischung.
 * Das reicht, um den Takt zu halten, ohne das Geraet zu ueberfordern.
 */
#include <stdio.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/ui.h"

static int takt = 110;       /* Druecke je Minute */
static int laeuft = 0;
static int zaehler = 0;      /* Druecke seit Beginn */
static ifont *f_riesig;

static void zeichne(void);
static void schlag(void);

static void takt_starten(void)
{
    laeuft = 1;
    SetHardTimer("takt", schlag, 60000 / takt);
}

static void takt_anhalten(void)
{
    laeuft = 0;
    ClearTimer(schlag);
}

/* ---------- Zeichnen ---------- */

static int balken_y, balken_h;

static void balken(int schwarz)
{
    int b = ui_breite();
    FillArea(0, balken_y, b, balken_h, schwarz ? BLACK : WHITE);
    PartialUpdateBW(0, balken_y, b, balken_h);
}

/* Lage der Teile unter dem Balken, alles in Zeilenhoehen */
static int zahl_y(void)    { return balken_y + balken_h + ui_zeilenhoehe() / 3; }
static int zahl_h(void)    { return ui_zeilenhoehe() * 5 / 2; }
static int hinweis_y(void) { return zahl_y() + zahl_h() + ui_zeilenhoehe() / 3; }
static int text_y(void)    { return hinweis_y() + ui_zeilenhoehe() * 3 / 2; }

static void zahl_zeigen(void)
{
    int b = ui_breite();
    char text[32];
    int y = zahl_y(), h = zahl_h();
    FillArea(0, y, b, h, WHITE);
    snprintf(text, sizeof(text), "%d", zaehler % 30 == 0 && zaehler > 0 ? 30 : zaehler % 30);
    SetFont(f_riesig, BLACK);
    DrawTextRect(0, y, b, h, text, ALIGN_CENTER | VALIGN_MIDDLE);
    PartialUpdate(0, y, b, h);
}

static void schlag(void)
{
    if (!laeuft) return;
    zaehler++;
    balken(1);
    zahl_zeigen();
    balken(0);
    if (zaehler % 30 == 0) {
        int b = ui_breite(), y = hinweis_y(), h = ui_zeilenhoehe();
        FillArea(0, y, b, h, WHITE);
        ui_fett(0, y, b, h, T("jetzt zweimal beatmen"), ALIGN_CENTER);
        PartialUpdate(0, y, b, h);
    } else if (zaehler % 30 == 2) {
        int b = ui_breite(), y = hinweis_y(), h = ui_zeilenhoehe();
        FillArea(0, y, b, h, WHITE);
        PartialUpdate(0, y, b, h);
    }
    SetHardTimer("takt", schlag, 60000 / takt);
}

static void k_start(void)
{
    if (laeuft) { takt_anhalten(); }
    else { zaehler = 0; takt_starten(); }
    zeichne();
}

static void k_langsamer(void)
{
    if (takt > 100) takt -= 5;
    zeichne();
}

static void k_schneller(void)
{
    if (takt < 120) takt += 5;
    zeichne();
}

static void k_null(void)
{
    zaehler = 0;
    zeichne();
}

static void k_ende(void) { takt_anhalten(); CloseApp(); }

static Knopf knoepfe[5] = {
    { "Zurück", k_ende }, { "Start", k_start }, { "-5", k_langsamer }, { "+5", k_schneller }, { "Null", k_null }
};

static void zeichne(void)
{
    int b = ui_breite(), h = ui_hoehe(), z = ui_zeilenhoehe();
    char titel[64];
    snprintf(titel, sizeof(titel), T("Herzdruckmassage: %d je Minute"), takt);
    knoepfe[1].beschriftung = laeuft ? "Stopp" : "Start";
    ui_seite(titel, NULL, 0, 0, NULL, knoepfe, 5);

    balken_y = z + z / 3;
    balken_h = h / 8;

    ui_text(ui_rand(), text_y(), b - 2 * ui_rand(), h - text_y() - z * 3 / 2,
                 laeuft
                 ? "Mittig auf das Brustbein drücken, 5 bis 6 Zentimeter tief, "
                   "den Brustkorb dazwischen ganz zurückkommen lassen.\n\n"
                   "Nach 30 Drücken zweimal beatmen. Wer nicht beatmen will: "
                   "ohne Pause weiterdrücken.\n\n"
                   "Notruf 112 nicht vergessen; jemanden nach einem "
                   "Defibrillator schicken."
                 : "Dieser Taktgeber hält den Rhythmus für die Herzdruckmassage.\n\n"
                   "Start drücken, dann im Takt des Balkens drücken. "
                   "Der Zähler läuft bis 30, danach kommt der Hinweis auf "
                   "die zwei Beatmungen.\n\n"
                   "Zuerst immer: laut ansprechen, Atmung prüfen, 112 rufen.",
                 ALIGN_LEFT);
    ui_zeigen();
    if (laeuft) zahl_zeigen();
}

static int tippen(int x, int y)
{
    int k = ui_knopf_bei(x, y, 5);
    if (k >= 0) { knoepfe[k].tun(); return 1; }
    return 0;
}


/* Englische Fassung der Beschriftungen; siehe sprache.h */
static const char *SPRACHE[][2] = {
    {"jetzt zweimal beatmen", "now give two breaths"},
    {"zurück auf 0", "reset to 0"},
    {"Herzdruckmassage: %d je Minute", "Chest compressions: %d per minute"},
    {"Mittig auf das Brustbein drücken, 5 bis 6 Zentimeter tief, ", "Push on the centre of the breastbone, 5 to 6 centimetres deep, "},
    {"den Brustkorb dazwischen ganz zurückkommen lassen.\n\n", "let the chest come all the way back up between pushes.\n\n"},
    {"Nach 30 Drücken zweimal beatmen. Wer nicht beatmen will: ", "After 30 pushes give two breaths. If you do not want to: "},
    {"ohne Pause weiterdrücken.\n\n", "keep pushing without a break.\n\n"},
    {"Notruf 112 nicht vergessen; jemanden nach einem ", "Call the emergency number; send someone for a "},
    {"Defibrillator schicken.", "defibrillator."},
    {"Dieser Taktgeber hält den Rhythmus für die Herzdruckmassage.\n\n", "This metronome keeps the rhythm for chest compressions.\n\n"},
    {"Start drücken, dann im Takt des Balkens drücken. ", "Press Start, then push in time with the bar. "},
    {"Der Zähler läuft bis 30, danach kommt der Hinweis auf ", "The counter runs to 30, then comes the reminder for "},
    {"die zwei Beatmungen.\n\n", "the two breaths.\n\n"},
    {"Zuerst immer: laut ansprechen, Atmung prüfen, 112 rufen.", "Always first: shout, check breathing, call for help."},
};

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        f_riesig = OpenFont(DEFAULTFONTB, ui_zeilenhoehe() * 2, 1);
        zeichne();
        return 1;
    case EVT_SHOW:
        zeichne();
        return 1;
    case EVT_POINTERUP:
        return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (p1 == IV_KEY_BACK) { takt_anhalten(); CloseApp(); }
        return 0;
    case EVT_EXIT:
        takt_anhalten();
        return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

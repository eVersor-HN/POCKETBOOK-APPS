/* Timer - drei Küchentimer und eine Stoppuhr auf einem Bildschirm.
 *
 * Vier Felder untereinander, jedes so hoch, dass es sich mit dem Finger
 * treffen lässt. Ein Tipp wählt das Feld, die Knöpfe unten wirken auf das
 * gewählte: Minuten dazu, Start oder Stopp, auf Null.
 *
 * Gerechnet wird mit der Uhr des Geräts, nicht mit gezählten Ticks: Selbst
 * wenn die Anzeige einmal hängt, bleibt die Restzeit richtig. Die Anzeige
 * wird jede Sekunde nur in dem Feld erneuert, das sich ändert - mehr
 * verträgt E-Ink nicht, und mehr braucht es auch nicht.
 *
 * Ist ein Timer abgelaufen, blinkt der Bildschirm dreimal und das Feld
 * bleibt schwarz, bis es angetippt wird.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

static const char *SPRACHE[][2] = {
    {"Timer und Stoppuhr", "Timers and stopwatch"}, {"Timer %d", "Timer %d"}, {"Stoppuhr", "Stopwatch"},
    {"+1 min", "+1 min"}, {"+10 min", "+10 min"}, {"Runde", "Lap"}, {"läuft", "running"}, {"abgelaufen", "finished"},
    {"Runde %d: %s", "Lap %d: %s"}, {"bereit", "ready"}, {"angehalten", "paused"},
    {"Antippen zum Auswählen, dann unten Minuten dazugeben und Start.", "Tap to select, then add minutes below and press Start."},
};

#define FELDER 4
#define UHR 3                   /* Feld 3 ist die Stoppuhr */

typedef struct {
    int laeuft;
    time_t ende;                /* Timer: Zeitpunkt, an dem er abläuft */
    int rest;                   /* Timer: Restsekunden, wenn er nicht läuft */
    time_t start;               /* Stoppuhr: Startzeitpunkt */
    int vorher;                 /* Stoppuhr: aufgelaufene Sekunden vor dem letzten Start */
    int abgelaufen;
    int runde_n;
    int runde[8];
} Feld;

static Feld feld_[FELDER];
static int gewaehlt = 0;
static int oben, feldh;         /* Lage der Felder */

static void zeichne(void);
static void tick(void);

static int sekunden(int i)
{
    Feld *f = &feld_[i];
    if (i == UHR) return f->vorher + (f->laeuft ? (int)(time(NULL) - f->start) : 0);
    if (!f->laeuft) return f->rest;
    { int r = (int)(f->ende - time(NULL)); return r < 0 ? 0 : r; }
}

static void zeit_text(int s, char *aus, int n)
{
    if (s >= 3600) snprintf(aus, n, "%d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
    else snprintf(aus, n, "%d:%02d", s / 60, s % 60);
}

static int einer_laeuft(void)
{
    int i;
    for (i = 0; i < FELDER; i++) if (feld_[i].laeuft) return 1;
    return 0;
}

static void timer_sichern(void)
{
    if (einer_laeuft()) SetHardTimer("timer", tick, 1000);
    else ClearTimer(tick);
}

/* ---------- Zeichnen ---------- */

static ifont *f_riesig;

static void feld_zeichnen(int i, int nur_teil)
{
    Feld *f = &feld_[i];
    int b = ui_breite(), rand = ui_rand(), y = oben + i * feldh, zh = ui_zeilenhoehe();
    char name[64], zeit[32], status[96];
    int s = sekunden(i);

    FillArea(0, y, b, feldh, f->abgelaufen ? BLACK : WHITE);
    if (i == gewaehlt) {
        DrawRect(rand / 2, y + 4, b - rand, feldh - 8, BLACK);
        DrawRect(rand / 2 + 1, y + 5, b - rand - 2, feldh - 10, BLACK);
        DrawRect(rand / 2 + 2, y + 6, b - rand - 4, feldh - 12, BLACK);
    }
    if (i == UHR) snprintf(name, sizeof name, "%s", T("Stoppuhr"));
    else snprintf(name, sizeof name, T("Timer %d"), i + 1);
    zeit_text(s, zeit, sizeof zeit);
    if (f->abgelaufen) snprintf(status, sizeof status, "%s", T("abgelaufen"));
    else if (f->laeuft) snprintf(status, sizeof status, "%s", T("läuft"));
    else if (s > 0) snprintf(status, sizeof status, "%s", T("angehalten"));
    else snprintf(status, sizeof status, "%s", T("bereit"));
    if (i == UHR && f->runde_n > 0) {
        char r[32];
        zeit_text(f->runde[f->runde_n - 1], r, sizeof r);
        snprintf(status, sizeof status, T("Runde %d: %s"), f->runde_n, r);
    }
    if (f->abgelaufen) {
        SetFont(f_riesig, WHITE);
        DrawTextRect(0, y, b, feldh, zeit, ALIGN_CENTER | VALIGN_MIDDLE);
    } else {
        ui_fett(rand * 2, y, b / 3, zh, name, ALIGN_LEFT);
        ui_klein(b * 2 / 3 - rand, y, b / 3 - rand, zh, status, ALIGN_RIGHT);
        SetFont(f_riesig, BLACK);
        DrawTextRect(0, y + zh / 2, b, feldh - zh / 2, zeit, ALIGN_CENTER | VALIGN_MIDDLE);
    }
    DrawLine(0, y + feldh - 1, b, y + feldh - 1, LGRAY);
    if (nur_teil) PartialUpdate(0, y, b, feldh);
}

static void blinken(void)
{
    int i, b = ui_breite(), h = ui_hoehe();
    for (i = 0; i < 3; i++) {
        InvertArea(0, 0, b, h); PartialUpdateBW(0, 0, b, h);
        InvertArea(0, 0, b, h); PartialUpdateBW(0, 0, b, h);
    }
}

static void tick(void)
{
    int i, fertig = 0;
    for (i = 0; i < FELDER; i++) {
        Feld *f = &feld_[i];
        if (!f->laeuft) continue;
        if (i != UHR && sekunden(i) == 0) { f->laeuft = 0; f->rest = 0; f->abgelaufen = 1; fertig = 1; }
        feld_zeichnen(i, 1);
    }
    if (fertig) blinken();
    timer_sichern();
}

/* ---------- Knoepfe ---------- */

static void minuten(int m)
{
    Feld *f = &feld_[gewaehlt];
    if (gewaehlt == UHR) {
        /* Bei der Stoppuhr merkt sich der Knopf eine Runde */
        if (m == 1 && f->laeuft && f->runde_n < 8) f->runde[f->runde_n++] = sekunden(UHR);
        feld_zeichnen(UHR, 1);
        return;
    }
    f->abgelaufen = 0;
    if (f->laeuft) f->ende += m * 60;
    else f->rest += m * 60;
    feld_zeichnen(gewaehlt, 1);
}

static void k_plus1(void)  { minuten(1); }
static void k_plus10(void) { minuten(10); }

static void k_start(void)
{
    Feld *f = &feld_[gewaehlt];
    f->abgelaufen = 0;
    if (gewaehlt == UHR) {
        if (f->laeuft) { f->vorher += (int)(time(NULL) - f->start); f->laeuft = 0; }
        else { f->start = time(NULL); f->laeuft = 1; }
    } else {
        if (f->laeuft) { f->rest = sekunden(gewaehlt); f->laeuft = 0; }
        else if (f->rest > 0) { f->ende = time(NULL) + f->rest; f->laeuft = 1; }
    }
    timer_sichern();
    zeichne();
}

static void k_null(void)
{
    Feld *f = &feld_[gewaehlt];
    memset(f, 0, sizeof *f);
    timer_sichern();
    zeichne();
}

static void k_ende(void) { ClearTimer(tick); CloseApp(); }

static Knopf knoepfe[5] = { { "Zurück", k_ende }, { "+1 min", k_plus1 }, { "+10 min", k_plus10 }, { "Start", k_start }, { "Null", k_null } };

static void zeichne(void)
{
    int i, h = ui_hoehe(), zh = ui_zeilenhoehe();
    knoepfe[3].beschriftung = feld_[gewaehlt].laeuft ? "Stopp" : "Start";
    /* Bei der Stoppuhr heissen die Minutenknoepfe anders: Runde merken */
    knoepfe[1].beschriftung = gewaehlt == UHR ? "Runde" : "+1 min";
    knoepfe[2].beschriftung = gewaehlt == UHR ? "-" : "+10 min";
    ui_seite("Timer und Stoppuhr", NULL, 0, 0, NULL, knoepfe, 5);
    oben = zh;
    feldh = (h - zh - zh * 5 / 4) / FELDER;
    for (i = 0; i < FELDER; i++) feld_zeichnen(i, 0);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k = ui_knopf_bei(x, y, 5), i;
    if (k >= 0) { knoepfe[k].tun(); return 1; }
    if (y >= oben && y < oben + FELDER * feldh) {
        i = (y - oben) / feldh;
        if (feld_[i].abgelaufen) { feld_[i].abgelaufen = 0; }
        gewaehlt = i;
        zeichne();
        return 1;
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
        f_riesig = OpenFont(DEFAULTFONTB, ui_zeilenhoehe() * 3 / 2, 1);
        memset(feld_, 0, sizeof feld_);
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (p1 == IV_KEY_BACK) { ClearTimer(tick); CloseApp(); }
        return 0;
    case EVT_EXIT: ClearTimer(tick); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

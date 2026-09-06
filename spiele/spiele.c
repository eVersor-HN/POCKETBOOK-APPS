/* Spieleabend - Würfel, Münze, Punktezähler.
 *
 * Für Brett- und Kartenspiele ohne Strom: ein Würfelsatz aus beliebig
 * vielen Würfeln jeder gängigen Art (W4, W6, W8, W10, W12, W20, W100),
 * etwa 2 x W6 und 4 x W12 zugleich; eine Münze; und ein Punktezähler für
 * vier Spieler, der auch als Strichliste taugt. Spielernamen lassen sich
 * durch Antippen ändern. Der Würfelsatz wird in spiele_wuerfel.txt gemerkt.
 *
 * Jeder Würfel wird als Bild gezeigt: W6 mit Augen, die anderen Arten als
 * Dreieck, Raute, Drachen, Fünfeck, Sechseck oder Kreis mit der Zahl darin.
 * Die Größe richtet sich nach der Anzahl: wenige Würfel groß, viele klein,
 * so dass die Seite gefüllt ist; die Reihen sind zentriert, der ganze Block
 * sitzt mittig im freien Bereich. Je Art steht die Summe in der Kopfzeile
 * des Blocks, das Gesamt und die Münze stehen fest über den Knöpfen. Passen
 * die Würfel selbst in der kleinsten Größe nicht auf eine Seite, blättert
 * ein Tipp auf die Würfel weiter (oder die Blättertasten).
 *
 * Der Punktestand wird in /mnt/ext1/Daten/spiele_punkte.txt gehalten, damit
 * er ein Ausschalten übersteht: Name  Punkte, eine Zeile je Spieler.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "spiele_punkte.txt"
#define SPIELER 4

static const char *SPRACHE[][2] = {
    {"Würfel", "Dice"}, {"Würfeln", "Roll"}, {"W-Satz", "Dice set"}, {"Würfelsatz", "Dice set"}, {"Münze", "Coin"},
    {"Fertig", "Done"}, {"%d x W%d", "%d x d%d"}, {"Gesamt: %d", "Total: %d"}, {"Summe %d", "sum %d"},
    {"Münze: %s", "Coin: %s"}, {"Seite %d/%d  ·  Würfel antippen blättert", "Page %d/%d  ·  tap the dice to turn"},
    {"Kein Würfel im Satz. »W-Satz« antippen.", "No dice in the set. Tap »Dice set«."},
    {"Links antippen: einer weniger, rechts: einer mehr.", "Tap left: one fewer, right: one more."},
    {"Punkte", "Scores"}, {"Kopf", "Heads"}, {"Zahl", "Tails"}, {"Summe: %d", "Total: %d"},
    {"Spieler %d", "Player %d"}, {"Name des Spielers", "Player's name"},
    {"Alle Punkte auf Null?", "Reset all scores?"}, {"Punkte: %s gewählt", "Scores: %s selected"},
    {"Antippen wählt den Spieler; unten Punkte geben oder nehmen. Auf den Namen tippen, um ihn zu ändern.",
     "Tap to select a player; add or take points below. Tap the name to change it."},
    {"Würfeln antippen.", "Tap Roll."},
};

#define SATZ "spiele_wuerfel.txt"
static const int ARTEN[] = {4, 6, 8, 10, 12, 20, 100};
#define N_ARTEN 7
#define MAX_WUERFEL 20
#define MAX_REIHEN (N_ARTEN * (1 + MAX_WUERFEL))   /* Kopfzeile plus schlimmstenfalls ein Würfel je Reihe */

static int ansicht = 0;             /* 0 Würfel, 1 Punkte, 2 Würfelsatz */
static int anzahl[N_ARTEN] = {0, 2, 0, 0, 0, 0, 0};   /* je Art */
static int augen[N_ARTEN][MAX_WUERFEL];
static int satz_oben, satz_zeilenh;
static int w_seite = 0, w_seiten = 1;   /* Blättern in der Würfelansicht */
static int w_oben, w_unten;             /* Bereich der Würfel auf dem Bildschirm */
static int muenze = -1;             /* -1 keine, 0 Kopf, 1 Zahl */
static int gewuerfelt = 0;
static Liste *punkte;
static int gewaehlt = 0;
static int oben, zeilenh;

static void zeichne(void);

static void speichern(void) { liste_speichern(punkte, DATEI); }

static void laden(void)
{
    int i;
    char z[96];
    liste_laden(punkte, DATEI);
    while (punkte->anzahl < SPIELER) {
        snprintf(z, sizeof z, T("Spieler %d"), punkte->anzahl + 1);
        strcat(z, "\t0");
        liste_anhaengen(punkte, z);
    }
    for (i = 0; i < SPIELER; i++) if (feld_anzahl(punkte->zeile[i]) < 2) {
        snprintf(z, sizeof z, "%s\t0", punkte->zeile[i]); liste_setzen(punkte, i, z);
    }
}

/* ---------- Würfel ---------- */

/* gefuellter Kreis: Zeile fuer Zeile, damit keine Luecken bleiben */
static void auge(int cx, int cy, int r)
{
    int dy;
    for (dy = -r; dy <= r; dy++) {
        int dx = 0;
        while ((dx + 1) * (dx + 1) + dy * dy <= r * r) dx++;
        DrawLine(cx - dx, cy + dy, cx + dx, cy + dy, BLACK);
    }
}

/* Linie in dreifacher Stärke */
static void strich(int x0, int y0, int x1, int y1)
{
    DrawLine(x0, y0, x1, y1, BLACK);
    DrawLine(x0 + 1, y0, x1 + 1, y1, BLACK);
    DrawLine(x0, y0 + 1, x1, y1 + 1, BLACK);
}

/* Regelmäßiges Vieleck mit n Ecken um (cx, cy), Radius r; die erste Ecke
 * zeigt nach oben. Ohne Winkelfunktionen, damit libm nicht nötig ist:
 * Sinus und Kosinus der nötigen Winkel als Tausendstel. */
static void vieleck(int cx, int cy, int r, int n)
{
    static const int C3[] = {1000, -500, -500}, S3[] = {0, 866, -866};
    static const int C4[] = {1000, 0, -1000, 0}, S4[] = {0, 1000, 0, -1000};
    static const int C5[] = {1000, 309, -809, -809, 309}, S5[] = {0, 951, 588, -588, -951};
    static const int C6[] = {1000, 500, -500, -1000, -500, 500}, S6[] = {0, 866, 866, 0, -866, -866};
    const int *c = n == 3 ? C3 : n == 4 ? C4 : n == 5 ? C5 : C6;
    const int *sn = n == 3 ? S3 : n == 4 ? S4 : n == 5 ? S5 : S6;
    int i, x[6], y[6];
    for (i = 0; i < n; i++) { x[i] = cx + r * sn[i] / 1000; y[i] = cy - r * c[i] / 1000; }
    for (i = 0; i < n; i++) strich(x[i], y[i], x[(i + 1) % n], y[(i + 1) % n]);
}

/* Ein Würfel der Art art (Index in ARTEN) mit Augenzahl n, Kantenlänge k */
static void wuerfel_zeichnen(int x, int y, int k, int art, int n)
{
    int seiten = ARTEN[art], m = k / 2, cx = x + m, cy = y + m;
    char z[8];
    if (seiten == 6) {
        int r = k / 12, a = k / 4;
        DrawRectRound(x, y, k, k, k / 8, BLACK);
        DrawRectRound(x + 1, y + 1, k - 2, k - 2, k / 8, BLACK);
        DrawRectRound(x + 2, y + 2, k - 4, k - 4, k / 8, BLACK);
        if (n % 2 == 1) auge(cx, cy, r);
        if (n >= 2) { auge(x + a, y + a, r); auge(x + k - a, y + k - a, r); }
        if (n >= 4) { auge(x + k - a, y + a, r); auge(x + a, y + k - a, r); }
        if (n == 6) { auge(x + a, cy, r); auge(x + k - a, cy, r); }
        return;
    }
    snprintf(z, sizeof z, "%d", n);
    if (seiten == 4) { vieleck(cx, cy + k / 10, m, 3); cy += k / 5; }          /* Dreieck, Zahl tiefer */
    else if (seiten == 8) vieleck(cx, cy, m, 4);                               /* Raute */
    else if (seiten == 10) { strich(cx, y, x + k, cy - k / 8); strich(x + k, cy - k / 8, cx, y + k);
                             strich(cx, y + k, x, cy - k / 8); strich(x, cy - k / 8, cx, y); }  /* Drachen */
    else if (seiten == 12) vieleck(cx, cy, m, 5);                              /* Fünfeck */
    else if (seiten == 20) vieleck(cx, cy, m, 6);                              /* Sechseck */
    else { DrawCircle(cx, cy, m - 1, BLACK); DrawCircle(cx, cy, m - 2, BLACK); DrawCircle(cx, cy, m - 3, BLACK); }
    if (n >= 100) ui_text(x, cy - k / 2, k, k, z, ALIGN_CENTER);
    else ui_fett(x, cy - k / 2, k, k, z, ALIGN_CENTER);
}

/* Reihenaufbau der Würfelansicht: Je Art eine Kopfzeile und dann Reihen
 * mit bis zu JE_REIHE Würfeln. Die Reihen werden seitenweise gezeigt; eine
 * Kopfzeile bleibt bei ihrer ersten Würfelreihe. */
typedef struct { int art, von, bis, hoehe; } Reihe;   /* von < 0: Kopfzeile */
static Reihe reihen[MAX_REIHEN];
static int n_reihen;
static int seite_reihe[MAX_REIHEN + 1];   /* erste Reihe jeder Seite */
static int w_k, w_zelle, w_je;            /* gewählte Würfelgröße, Zellenbreite, Würfel je Reihe */

/* Reihen für Würfelgröße k aufbauen; liefert die Gesamthöhe der ersten Seite */
static int reihen_bauen(int k, int kopf_h, int platz, int breite)
{
    int i, j, y = 0, hoehe_gesamt = 0;
    w_k = k; w_zelle = k + k / 6; w_je = breite / w_zelle; if (w_je < 1) w_je = 1;
    n_reihen = 0;
    for (i = 0; i < N_ARTEN; i++) {
        if (!anzahl[i]) continue;
        reihen[n_reihen].art = i; reihen[n_reihen].von = -1; reihen[n_reihen].hoehe = kopf_h; n_reihen++;
        {
            /* gleichmäßig auf die Reihen verteilen: 8 Würfel bei 7 je Reihe als 4 + 4, nicht 7 + 1 */
            int zeilen = (anzahl[i] + w_je - 1) / w_je;
            int je = (anzahl[i] + zeilen - 1) / zeilen;
            for (j = 0; j < anzahl[i]; j += je) {
                reihen[n_reihen].art = i; reihen[n_reihen].von = j;
                reihen[n_reihen].bis = j + je < anzahl[i] ? j + je : anzahl[i];
                reihen[n_reihen].hoehe = k + k / 6; n_reihen++;
            }
        }
    }
    for (i = 0; i < n_reihen; i++) hoehe_gesamt += reihen[i].hoehe;
    /* Seiten füllen */
    seite_reihe[0] = 0; w_seiten = 1;
    for (i = 0; i < n_reihen; i++) {
        int brauche = reihen[i].hoehe;
        if (reihen[i].von < 0 && i + 1 < n_reihen) brauche += reihen[i + 1].hoehe;   /* Kopf mit erster Reihe */
        if (y + brauche > platz && y > 0) { seite_reihe[w_seiten++] = i; y = 0; }
        y += reihen[i].hoehe;
    }
    seite_reihe[w_seiten] = n_reihen;
    if (w_seite >= w_seiten) w_seite = 0;
    return hoehe_gesamt;
}

static void wuerfel_ansicht(void)
{
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), rand = ui_rand();
    int i, j, y, summe = 0, n_ges = 0;
    static const int GROESSEN[] = { 300, 250, 210, 175, 150, 125, 104 };   /* Kantenlängen, groß nach klein */
    int kopf_h = zh * 2 / 3, leiste = zh * 3 / 2;
    char t[96];
    static Knopf kn[5] = { { "Zurück", 0 }, { "Würfeln", 0 }, { "W-Satz", 0 }, { "Münze", 0 }, { "Punkte", 0 } };
    ui_seite("Würfel", NULL, 0, 0, NULL, kn, 5);
    for (i = 0; i < N_ARTEN; i++) n_ges += anzahl[i];
    w_oben = zh + zh / 4;
    w_unten = h - zh * 5 / 4 - leiste;
    if (!gewuerfelt) {
        ui_klein(rand, w_oben, b - 2 * rand, zh, T(n_ges ? "Würfeln antippen." : "Kein Würfel im Satz. »W-Satz« antippen."), ALIGN_CENTER);
        w_seiten = 1;
    } else {
        /* die größte Würfelgröße, bei der alles auf eine Seite passt; sonst die kleinste mit Blättern */
        int platz = w_unten - w_oben, hoehe = 0;
        for (i = 0; i < (int)(sizeof GROESSEN / sizeof GROESSEN[0]); i++) {
            hoehe = reihen_bauen(GROESSEN[i], kopf_h, platz, b - 2 * rand);
            if (w_seiten == 1) break;
        }
        y = w_oben + (w_seiten == 1 && hoehe < platz ? (platz - hoehe) / 2 : 0);   /* Block mittig */
        for (i = seite_reihe[w_seite]; i < seite_reihe[w_seite + 1]; i++) {
            Reihe *r = &reihen[i];
            if (r->von < 0) {
                int teils = 0;
                for (j = 0; j < anzahl[r->art]; j++) teils += augen[r->art][j];
                snprintf(t, sizeof t, T("%d x W%d"), anzahl[r->art], ARTEN[r->art]);
                ui_fett(rand, y, b / 2, kopf_h, t, ALIGN_LEFT);
                if (anzahl[r->art] > 1) { snprintf(t, sizeof t, T("Summe %d"), teils); ui_klein(b / 2, y, b / 2 - rand, kopf_h, t, ALIGN_RIGHT); }
                DrawLine(rand, y + kopf_h - 2, b - rand, y + kopf_h - 2, LGRAY);
            } else {
                int n = r->bis - r->von;
                int x0 = rand + (b - 2 * rand - n * w_zelle) / 2 + (w_zelle - w_k) / 2;   /* Reihe zentriert */
                for (j = r->von; j < r->bis; j++)
                    wuerfel_zeichnen(x0 + (j - r->von) * w_zelle, y + w_k / 12, w_k, r->art, augen[r->art][j]);
            }
            y += r->hoehe;
        }
        for (i = 0; i < N_ARTEN; i++) for (j = 0; j < anzahl[i]; j++) summe += augen[i][j];
    }
    /* Feste Leiste über den Knöpfen: Gesamt links, Münze rechts, Seitenzahl klein */
    DrawLine(0, w_unten, b, w_unten, LGRAY);
    if (gewuerfelt && n_ges > 1) { snprintf(t, sizeof t, T("Gesamt: %d"), summe); ui_fett(rand, w_unten, b / 2, zh, t, ALIGN_LEFT); }
    if (muenze >= 0) {
        int r = zh * 2 / 5, cx = b - rand - r, cy = w_unten + zh / 2;
        DrawCircle(cx, cy, r, BLACK); DrawCircle(cx, cy, r - 1, BLACK); DrawCircle(cx, cy, r - 2, BLACK);
        ui_klein(cx - r + 2, cy - r, 2 * r - 4, 2 * r, muenze ? "Z" : "K", ALIGN_CENTER);
        snprintf(t, sizeof t, T("Münze: %s"), T(muenze ? "Zahl" : "Kopf"));
        ui_fett(b / 2, w_unten, b / 2 - rand - 2 * r - rand / 2, zh, t, ALIGN_RIGHT);
    }
    if (w_seiten > 1) {
        snprintf(t, sizeof t, T("Seite %d/%d  ·  Würfel antippen blättert"), w_seite + 1, w_seiten);
        ui_klein(rand, w_unten + zh, b - 2 * rand, leiste - zh, t, ALIGN_LEFT);
    }
    ui_zeigen();
}

static void satz_speichern(void)
{
    Liste *l = liste_neu();
    char z[8];
    int i;
    for (i = 0; i < N_ARTEN; i++) { snprintf(z, sizeof z, "%d", anzahl[i]); liste_anhaengen(l, z); }
    liste_speichern(l, SATZ);
    liste_frei(l);
}

static void satz_laden(void)
{
    Liste *l = liste_neu();
    int i;
    if (liste_laden(l, SATZ) == N_ARTEN)
        for (i = 0; i < N_ARTEN; i++) anzahl[i] = atoi(l->zeile[i]);
    liste_frei(l);
}

static void satz_ansicht(void)
{
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), rand = ui_rand(), i;
    char t[64];
    static Knopf kn[1] = { { "Zurück", 0 } };
    ui_seite("Würfelsatz", NULL, 0, 0, NULL, kn, 1);
    satz_oben = zh + zh / 3;
    satz_zeilenh = (h - satz_oben - zh * 5 / 4 - zh * 3 / 2) / N_ARTEN;
    for (i = 0; i < N_ARTEN; i++) {
        int y = satz_oben + i * satz_zeilenh;
        snprintf(t, sizeof t, "W%d", ARTEN[i]);
        ui_fett(rand * 2, y, b / 3, satz_zeilenh, t, ALIGN_LEFT);
        ui_fett(b / 3, y, b / 3, satz_zeilenh, "-", ALIGN_LEFT);
        snprintf(t, sizeof t, "%d", anzahl[i]);
        ui_fett(b / 3, y, b / 3, satz_zeilenh, t, ALIGN_CENTER);
        ui_fett(b / 3, y, b / 3, satz_zeilenh, "+", ALIGN_RIGHT);
        DrawLine(rand, y + satz_zeilenh - 1, b - rand, y + satz_zeilenh - 1, LGRAY);
    }
    ui_klein(rand, satz_oben + N_ARTEN * satz_zeilenh + zh / 4, b - 2 * rand, zh,
             T("Links antippen: einer weniger, rechts: einer mehr."), ALIGN_LEFT);
    ui_zeigen();
}

static void k_wuerfeln(void)
{
    int i, j;
    for (i = 0; i < N_ARTEN; i++)
        for (j = 0; j < anzahl[i]; j++) augen[i][j] = rand() % ARTEN[i] + 1;
    gewuerfelt = 1;
    w_seite = 0;
    zeichne();
}
static void k_satz(void)   { ansicht = 2; zeichne(); }
static void k_muenze(void) { muenze = rand() % 2; zeichne(); }
static void k_punkte(void) { ansicht = 1; zeichne(); }
static void k_wuerfel(void) { ansicht = 0; zeichne(); }

/* ---------- Punkte ---------- */

static void punkte_aendern(int delta)
{
    char z[96], name[64], p[16];
    feld(punkte->zeile[gewaehlt], 0, name, sizeof name);
    feld(punkte->zeile[gewaehlt], 1, p, sizeof p);
    snprintf(z, sizeof z, "%s\t%d", name, atoi(p) + delta);
    liste_setzen(punkte, gewaehlt, z);
    speichern();
    zeichne();
}

static void k_plus1(void)  { punkte_aendern(1); }
static void k_plus5(void)  { punkte_aendern(5); }
static void k_minus1(void) { punkte_aendern(-1); }

static void null_wirklich(void)
{
    int i;
    char z[96], name[64];
    for (i = 0; i < SPIELER; i++) {
        feld(punkte->zeile[i], 0, name, sizeof name);
        snprintf(z, sizeof z, "%s\t0", name);
        liste_setzen(punkte, i, z);
    }
    speichern();
    zeichne();
}

static void name_fertig(char *text)
{
    char z[96], p[16], sauber[64];
    char *t;
    snprintf(sauber, sizeof sauber, "%s", text ? text : "");
    kuerzen(sauber);
    while ((t = strchr(sauber, '\t'))) *t = ' ';
    if (sauber[0]) {
        feld(punkte->zeile[gewaehlt], 1, p, sizeof p);
        snprintf(z, sizeof z, "%s\t%s", sauber, p);
        liste_setzen(punkte, gewaehlt, z);
        speichern();
    }
    zeichne();
}

static void punkte_ansicht(void)
{
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), i, rand = ui_rand();
    char name[64], p[16], titel[96];
    static Knopf kn[4] = { { "Zurück", k_wuerfel }, { "+1", k_plus1 }, { "+5", k_plus5 }, { "-1", k_minus1 } };
    feld(punkte->zeile[gewaehlt], 0, name, sizeof name);
    snprintf(titel, sizeof titel, T("Punkte: %s gewählt"), name);
    ui_seite(titel, NULL, 0, 0, NULL, kn, 4);
    oben = zh + zh / 2;
    zeilenh = (h - oben - zh * 5 / 4 - zh * 2) / SPIELER;
    for (i = 0; i < SPIELER; i++) {
        int y = oben + i * zeilenh;
        feld(punkte->zeile[i], 0, name, sizeof name);
        feld(punkte->zeile[i], 1, p, sizeof p);
        if (i == gewaehlt) { DrawRect(rand / 2, y + 4, b - rand, zeilenh - 8, BLACK); DrawRect(rand / 2 + 1, y + 5, b - rand - 2, zeilenh - 10, BLACK); }
        ui_fett(rand * 2, y, b / 2, zeilenh, name, ALIGN_LEFT);
        ui_fett(b / 2, y, b / 2 - rand * 2, zeilenh, p, ALIGN_RIGHT);
        DrawLine(0, y + zeilenh - 1, b, y + zeilenh - 1, LGRAY);
    }
    ui_klein(rand, oben + SPIELER * zeilenh + zh / 4, b - 2 * rand, zh * 2,
             T("Antippen wählt den Spieler; unten Punkte geben oder nehmen. Auf den Namen tippen, um ihn zu ändern."), ALIGN_LEFT);
    ui_zeigen();
}

static void zeichne(void)
{
    if (ansicht == 1) punkte_ansicht(); else if (ansicht == 2) satz_ansicht(); else wuerfel_ansicht();
}

static int tippen(int x, int y)
{
    int k;
    if (ansicht == 2) {
        k = ui_knopf_bei(x, y, 1);
        if (k >= 0) { satz_speichern(); gewuerfelt = 0; ansicht = 0; zeichne(); return 1; }
        if (y >= satz_oben && y < satz_oben + N_ARTEN * satz_zeilenh) {
            int i = (y - satz_oben) / satz_zeilenh;
            if (x < ui_breite() / 2) { if (anzahl[i] > 0) anzahl[i]--; }
            else if (anzahl[i] < MAX_WUERFEL) anzahl[i]++;
            zeichne();
            return 1;
        }
        return 0;
    }
    if (ansicht == 0) {
        static void (*tun[5])(void) = { CloseApp, k_wuerfeln, k_satz, k_muenze, k_punkte };
        k = ui_knopf_bei(x, y, 5);
        if (k >= 0) { tun[k](); return 1; }
        if (gewuerfelt && w_seiten > 1 && y >= w_oben && y < w_unten) {
            w_seite = (w_seite + 1) % w_seiten;
            zeichne();
            return 1;
        }
        return 0;
    }
    k = ui_knopf_bei(x, y, 4);
    if (k >= 0) {
        static void (*tun[4])(void) = { k_wuerfel, k_plus1, k_plus5, k_minus1 };
        tun[k]();
        return 1;
    }
    if (y >= oben && y < oben + SPIELER * zeilenh) {
        int i = (y - oben) / zeilenh;
        if (i == gewaehlt && x < ui_breite() / 2) {
            char name[64];
            feld(punkte->zeile[i], 0, name, sizeof name);
            ui_eingabe("Name des Spielers", name, name_fertig);
            return 1;
        }
        gewaehlt = i;
        zeichne();
        return 1;
    }
    /* Tipp auf den Hinweis unten: alles auf Null, nach Rückfrage */
    if (y >= oben + SPIELER * zeilenh) { ui_frage("Alle Punkte auf Null?", null_wirklich); return 1; }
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
        punkte = liste_neu();
        laden();
        satz_laden();
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (p1 == IV_KEY_BACK) { if (ansicht == 2) satz_speichern(); if (ansicht) { k_wuerfel(); return 1; } CloseApp(); }
        if (ansicht == 0 && gewuerfelt && w_seiten > 1) {
            if (p1 == IV_KEY_NEXT) { w_seite = (w_seite + 1) % w_seiten; zeichne(); return 1; }
            if (p1 == IV_KEY_PREV) { w_seite = (w_seite + w_seiten - 1) % w_seiten; zeichne(); return 1; }
        }
        return 0;
    case EVT_EXIT: liste_frei(punkte); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

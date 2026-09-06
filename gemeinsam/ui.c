/* Umsetzung der gemeinsamen Oberflaeche. Siehe ui.h. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "inkview.h"
#include "ui.h"
#include "daten.h"

static ifont *f_gross, *f_normal, *f_klein, *f_fett;
static ifont *f_knopf[3];          /* Knopfschrift in drei Groessen, siehe Fusszeile */
static int KOPF = 60, FUSS = 70, ZEILE = 62, RAND = 16;

void ui_start(void)
{
    int h;
    /* Die Statusleiste der Firmware abschalten. Sobald mehrere Programme
     * laufen, blendet sie sich unten ein und verschiebt dabei den ganzen
     * Bildzwischenspeicher nach oben (PANEL_NO_FB_OFFSET im SDK): Die
     * Knoepfe erschienen 100 Punkte hoeher, als die Tipper ankamen. */
    protokoll("Leiste vorher: Art %d, Hoehe %d", GetPanelType(), PanelHeight());
    SetPanelType(PANEL_DISABLED);
    h = ScreenHeight();
    /* Alle Masse haengen an der Zeilenhoehe, die an der Bildschirmhoehe
     * haengt. Der Verse Pro hat 1072 x 1448 Punkte bei 300 dpi: Eine Zeile
     * von 90 Punkten ist dort 7,6 mm hoch, gut fuer einen Finger. */
    ZEILE  = h / 16;
    if (ZEILE < 44) ZEILE = 44;
    KOPF   = ZEILE;
    FUSS   = ZEILE * 5 / 4;          /* Knoepfe etwas hoeher als Zeilen */
    RAND   = ZEILE / 4;
    /* Die Standardschrift der Firmware, nicht ein fester Schriftname: Was
     * es auf dem Geraet nicht gibt, liefert sonst einen Nullzeiger.
     * Groessen bei 300 dpi: normal 44 Punkte entsprechen etwa 11 Punkt Druck. */
    f_gross  = OpenFont(DEFAULTFONTB, ZEILE * 53 / 100, 1);
    f_normal = OpenFont(DEFAULTFONT,  ZEILE * 49 / 100, 1);
    f_fett   = OpenFont(DEFAULTFONTB, ZEILE * 49 / 100, 1);
    f_klein  = OpenFont(DEFAULTFONT,  ZEILE * 38 / 100, 1);
    /* Fuer die Fusszeile: Passt eine Beschriftung nicht in ihren Knopf,
     * wird die ganze Fusszeile eine Stufe kleiner gesetzt. Umbrechen darf
     * ein Knopf nie. */
    f_knopf[0] = f_fett;
    f_knopf[1] = OpenFont(DEFAULTFONTB, ZEILE * 42 / 100, 1);
    f_knopf[2] = OpenFont(DEFAULTFONTB, ZEILE * 35 / 100, 1);
    protokoll("init: Bildschirm %d x %d, Zeile %d, Schrift %s, Leiste nachher %d",
              ScreenWidth(), h, ZEILE, f_normal ? "da" : "FEHLT", PanelHeight());
}

int ui_breite(void) { return ScreenWidth(); }
int ui_hoehe(void)  { return ScreenHeight(); }
int ui_zeilenhoehe(void) { return ZEILE; }
int ui_rand(void)        { return RAND; }
int ui_spalte_rechts(void) { return ScreenWidth() * 3 / 10; }

int ui_zeilen_je_seite(void)
{
    int n = (ScreenHeight() - KOPF - FUSS) / ZEILE;
    return n > 0 ? n : 1;
}

void ui_text(int x, int y, int b, int h, const char *t, int a)
{
    SetFont(f_normal, BLACK);
    DrawTextRect(x, y, b, h, t ? t : "", a | VALIGN_MIDDLE);
}

void ui_absatz(int x, int y, int b, int h, const char *t)
{
    /* Anders als ui_text nicht mittig, sondern oben beginnend: fuer lange
     * Erklaerungen und Gebete, die sonst mit einer Luecke darueber staenden */
    SetFont(f_normal, BLACK);
    DrawTextRect(x, y, b, h, t ? t : "", ALIGN_LEFT | VALIGN_TOP);
}

void ui_fett(int x, int y, int b, int h, const char *t, int a)
{
    SetFont(f_fett, BLACK);
    DrawTextRect(x, y, b, h, t ? t : "", a | VALIGN_MIDDLE);
}

void ui_klein(int x, int y, int b, int h, const char *t, int a)
{
    SetFont(f_klein, DGRAY);
    DrawTextRect(x, y, b, h, t ? t : "", a | VALIGN_MIDDLE);
}

int ui_texthoehe(int breite, const char *text)
{
    SetFont(f_normal, BLACK);
    return TextRectHeight(breite, text ? text : "", ALIGN_LEFT);
}

void ui_linie(int y)
{
    DrawLine(0, y, ScreenWidth(), y, LGRAY);
}

void ui_zeigen(void)
{
    static int erstes = 1;
    FullUpdate();
    if (erstes) { protokoll("erste Anzeige"); erstes = 0; }
}
void ui_zeigen_schnell(void) { PartialUpdate(0, 0, ScreenWidth(), ScreenHeight()); }

static Knopf *letzte_knopf = 0;
static int letzte_anzahl = 0;

static int schmal(const char *b)
{
    return b && (strcmp(b, "<") == 0 || strcmp(b, ">") == 0);
}

/* Linke und rechte Kante des Knopfs i, nach Gewicht: 2 fuer normale, 1 fuer Pfeile */
static void knopf_grenzen(int i, int *x0, int *x1)
{
    int b = ScreenWidth(), gesamt = 0, k, links = 0;
    for (k = 0; k < letzte_anzahl; k++) gesamt += schmal(letzte_knopf[k].beschriftung) ? 1 : 2;
    for (k = 0; k < i; k++) links += schmal(letzte_knopf[k].beschriftung) ? 1 : 2;
    *x0 = b * links / gesamt;
    *x1 = b * (links + (schmal(letzte_knopf[i].beschriftung) ? 1 : 2)) / gesamt;
}

void ui_seite(const char *titel, char **eintrag, int anzahl, int erste,
              void (*zeichne_zeile)(int, int, int, int, int),
              Knopf *knopf, int knoepfe)
{
    int b = ScreenWidth(), h = ScreenHeight();
    int proseite = ui_zeilen_je_seite();
    int i, y, seiten, seite;
    char zaehler[64];

    ClearScreen();

    /* Kopfzeile */
    FillArea(0, 0, b, KOPF, WHITE);
    SetFont(f_gross, BLACK);
    DrawTextRect(RAND, 0, b - RAND - ui_spalte_rechts(), KOPF, titel ? T(titel) : "",
                 ALIGN_LEFT | VALIGN_MIDDLE);
    /* Seitenzaehler nur, wenn es eine Liste gibt und sie mehr als eine Seite hat */
    seiten = anzahl > 0 ? (anzahl + proseite - 1) / proseite : 1;
    seite  = anzahl > 0 ? erste / proseite + 1 : 1;
    if (anzahl > 0) {
        if (seiten > 1) snprintf(zaehler, sizeof(zaehler), "%d/%d  (%d)", seite, seiten, anzahl);
        else snprintf(zaehler, sizeof(zaehler), "(%d)", anzahl);
        ui_klein(b - ui_spalte_rechts(), 0, ui_spalte_rechts() - RAND, KOPF, zaehler, ALIGN_RIGHT);
    }
    DrawLine(0, KOPF - 1, b, KOPF - 1, BLACK);

    /* Eintraege */
    for (i = 0; i < proseite; i++) {
        int idx = erste + i;
        y = KOPF + i * ZEILE;
        if (idx >= anzahl) break;
        if (zeichne_zeile) zeichne_zeile(idx, RAND, y, b - 2 * RAND, ZEILE);
        else ui_text(RAND, y, b - 2 * RAND, ZEILE, eintrag[idx], ALIGN_LEFT);
        DrawLine(RAND, y + ZEILE - 1, b - RAND, y + ZEILE - 1, LGRAY);
    }

    /* Fusszeile: Blaetterpfeile halb so breit wie die uebrigen Knoepfe */
    DrawLine(0, h - FUSS, b, h - FUSS, BLACK);
    letzte_knopf = knopf; letzte_anzahl = knoepfe > UI_MAX_KNOEPFE ? UI_MAX_KNOEPFE : knoepfe;
    if (knoepfe > 0) {
        int x0, x1, stufe = 0, luft = RAND;
        /* Kleinste Stufe, in der jede Beschriftung einzeilig in ihren Knopf
         * passt; eine Stufe fuer alle Knoepfe, damit die Zeile einheitlich
         * aussieht. Gemessen wird die uebersetzte Beschriftung. */
        for (stufe = 0; stufe < 2; stufe++) {
            int passt = 1;
            SetFont(f_knopf[stufe], BLACK);
            for (i = 0; i < letzte_anzahl && passt; i++) {
                knopf_grenzen(i, &x0, &x1);
                if (StringWidth(T(knopf[i].beschriftung)) > x1 - x0 - luft) passt = 0;
            }
            if (passt) break;
        }
        if (stufe > 0) {
            static char gemeldet[128] = "";
            if (strcmp(gemeldet, titel ? titel : "") != 0) {
                snprintf(gemeldet, sizeof gemeldet, "%s", titel ? titel : "");
                protokoll("Fusszeile »%s«: Knopfschrift Stufe %d, eine Beschriftung ist zu lang", gemeldet, stufe);
            }
        }
        for (i = 0; i < letzte_anzahl; i++) {
            knopf_grenzen(i, &x0, &x1);
            if (i) DrawLine(x0, h - FUSS, x0, h, LGRAY);
            SetFont(f_knopf[stufe], BLACK);
            DrawTextRect(x0, h - FUSS, x1 - x0, FUSS, T(knopf[i].beschriftung), ALIGN_CENTER | VALIGN_MIDDLE);
        }
    }
}

int ui_zeile_bei(int y, int erste, int anzahl)
{
    int i, idx;
    if (y < KOPF || y > ScreenHeight() - FUSS) return -1;
    i = (y - KOPF) / ZEILE;
    idx = erste + i;
    return (idx >= 0 && idx < anzahl) ? idx : -1;
}

int ui_knopf_bei(int x, int y, int knoepfe)
{
    int k, x0, x1;
    if (y < ScreenHeight() - FUSS) return -1;
    if (letzte_knopf && letzte_anzahl > 0) {
        for (k = 0; k < letzte_anzahl; k++) {
            knopf_grenzen(k, &x0, &x1);
            if (x >= x0 && x < x1) return k;
        }
        return letzte_anzahl - 1;
    }
    if (knoepfe <= 0) return -1;
    k = x / (ScreenWidth() / knoepfe);
    return k >= knoepfe ? knoepfe - 1 : k;
}

void ui_hinweis(const char *text)
{
    Message(ICON_INFORMATION, T("Hinweis"), T(text), 2500);
}

static void (*frage_ja)(void);

void ui_frage_antwort(int knopf)
{
    if (knopf == 1 && frage_ja) frage_ja();
}

void ui_frage(const char *text, void (*wenn_ja)(void))
{
    frage_ja = wenn_ja;
    Dialog(ICON_QUESTION, T("Frage"), T(text), T("Ja"), T("Nein"), ui_frage_antwort);
}

static void (*eingabe_fertig)(char *);
static char eingabe_puffer[512];
static char eingabe_titel[128];
static int  im_rueckruf = 0;       /* laeuft gerade der Rueckruf einer Tastatur? */
static int  eingabe_wartet = 0;    /* eine Tastatur ist bestellt, aber noch nicht offen */

static void eingabe_zurueck(char *text);

static int  eingabe_flags = 0;

static void tastatur_oeffnen(void)
{
    eingabe_wartet = 0;
    OpenKeyboard(eingabe_titel, eingabe_puffer, sizeof(eingabe_puffer) - 1, eingabe_flags,
                 eingabe_zurueck);
}

static void eingabe_zurueck(char *text)
{
    void (*fertig)(char *) = eingabe_fertig;
    if (!text || !fertig) return;
    im_rueckruf = 1;
    fertig(text);
    im_rueckruf = 0;
    /* Hat der Rueckruf die naechste Tastatur bestellt, kommt sie erst jetzt,
     * nachdem die alte wirklich zu ist. Sofort geoeffnet ging sie verloren. */
    if (eingabe_wartet) SetHardTimer("ui_tastatur", tastatur_oeffnen, 150);
}

static void eingabe_starten(const char *titel, const char *vorgabe, void (*fertig)(char *), int flags)
{
    eingabe_fertig = fertig;
    eingabe_flags = flags;
    snprintf(eingabe_titel, sizeof(eingabe_titel), "%s", titel ? T(titel) : "");
    snprintf(eingabe_puffer, sizeof(eingabe_puffer), "%s", vorgabe ? vorgabe : "");
    if (im_rueckruf) { eingabe_wartet = 1; return; }
    tastatur_oeffnen();
}

void ui_eingabe(const char *titel, const char *vorgabe, void (*fertig)(char *))
{
    eingabe_starten(titel, vorgabe, fertig, 0);
}

void ui_zahl(const char *titel, const char *vorgabe, void (*fertig)(char *))
{
    eingabe_starten(titel, vorgabe, fertig, KBD_NUMERIC);
}

/* ---------- Formular ---------- */

static const char **form_name;
static int   form_anzahl, form_schritt;
static char *form_entwurf;
static int   form_groesse;
static void (*form_fertig)(void);

static void form_naechstes(void);

static void form_antwort(char *text)
{
    char sauber[MAX_LAENGE];
    char *p;
    snprintf(sauber, sizeof(sauber), "%s", text ? text : "");
    kuerzen(sauber);
    while ((p = strchr(sauber, '\t'))) *p = ' ';    /* Tabulator ist Feldtrenner */
    feld_setzen(form_entwurf, form_schritt, sauber, form_groesse);
    form_schritt++;
    form_naechstes();
}

static void form_naechstes(void)
{
    char wert[MAX_LAENGE];
    const char *name;
    if (form_schritt >= form_anzahl) {
        if (form_fertig) form_fertig();
        return;
    }
    name = form_name[form_schritt];
    feld(form_entwurf, form_schritt, wert, sizeof(wert));
    /* Auch Zahlenfelder mit der normalen Tastatur: Nur sie zeigt den
     * Feldnamen als grauen Hinweis im leeren Feld, und der Hinweis soll in
     * jedem Feld gleich aussehen. */
    eingabe_starten(name[0] == '#' ? name + 1 : name, wert, form_antwort, 0);
}

void ui_formular(const char **feldname, int anzahl, char *entwurf, int groesse,
                 void (*fertig)(void))
{
    form_name = feldname; form_anzahl = anzahl; form_schritt = 0;
    form_entwurf = entwurf; form_groesse = groesse; form_fertig = fertig;
    form_naechstes();
}

/* ---------- Auswahlliste ---------- */

static const char **wahl_eintrag;
static int wahl_anzahl, wahl_erste, wahl_offen = 0;
static char wahl_titel[128];
static void (*wahl_fertig)(int);

static void wahl_zeile(int i, int x, int y, int b, int h)
{
    ui_text(x, y, b, h, T(wahl_eintrag[i]), ALIGN_LEFT);
}

static Knopf wahl_knoepfe[3] = { { "Zurück", 0 }, { "<", 0 }, { ">", 0 } };

static void wahl_zeichnen(void)
{
    ui_seite(wahl_titel, NULL, wahl_anzahl, wahl_erste, wahl_zeile, wahl_knoepfe, 3);
    ui_zeigen();
}

void ui_wahl(const char *titel, const char **eintrag, int anzahl, void (*fertig)(int))
{
    wahl_eintrag = eintrag; wahl_anzahl = anzahl; wahl_erste = 0;
    wahl_fertig = fertig; wahl_offen = 1;
    snprintf(wahl_titel, sizeof(wahl_titel), "%s", titel ? T(titel) : "");
    wahl_zeichnen();
}

static void wahl_schliessen(int ergebnis)
{
    void (*f)(int) = wahl_fertig;
    wahl_offen = 0;
    if (f) f(ergebnis);
}

int ui_modal(int typ, int p1, int p2)
{
    int p = ui_zeilen_je_seite(), k, i;
    if (!wahl_offen) return 0;
    if (typ == EVT_SHOW) { wahl_zeichnen(); return 1; }
    if (typ == EVT_KEYPRESS) {
        if (p1 == IV_KEY_PREV) { wahl_erste -= p; if (wahl_erste < 0) wahl_erste = 0; wahl_zeichnen(); }
        else if (p1 == IV_KEY_NEXT) { if (wahl_erste + p < wahl_anzahl) wahl_erste += p; wahl_zeichnen(); }
        else if (p1 == IV_KEY_BACK) wahl_schliessen(-1);
        return 1;
    }
    if (typ != EVT_POINTERUP) return 1;
    k = ui_knopf_bei(p1, p2, 3);
    if (k == 0) { wahl_schliessen(-1); return 1; }
    if (k == 1) { wahl_erste -= p; if (wahl_erste < 0) wahl_erste = 0; wahl_zeichnen(); return 1; }
    if (k == 2) { if (wahl_erste + p < wahl_anzahl) wahl_erste += p; wahl_zeichnen(); return 1; }
    i = ui_zeile_bei(p2, wahl_erste, wahl_anzahl);
    if (i >= 0) wahl_schliessen(i);
    return 1;
}


/* Notfallkarte - die eigenen Notfalldaten auf einem Bildschirm.
 *
 * Für Helfer gedacht, die das Gerät in die Hand bekommen: Name, Geburtsdatum,
 * Blutgruppe, Allergien, Medikamente, Vorerkrankungen, zwei Notfallkontakte,
 * Hausarzt und Hinweise. Groß, ohne Menü, ohne Umwege.
 *
 * Datei /mnt/ext1/Daten/notfall.txt: eine Zeile, Felder durch Tabulator.
 *
 * Dazu eine zweite Seite mit Notrufnummern.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

#define DATEI "notfall.txt"

static const char *FELDER[] = {
    "Name", "Geburtsdatum", "Blutgruppe", "Allergien", "Medikamente",
    "Vorerkrankungen", "Notfallkontakt 1 (Name, Telefon)", "Notfallkontakt 2 (Name, Telefon)",
    "Hausarzt (Name, Telefon)", "Hinweise (Organspende, Patientenverfügung, Sprache)"
};
#define N_FELDER (int)(sizeof FELDER / sizeof FELDER[0])

static const char *SPRACHE[][2] = {
    {"NOTFALL", "EMERGENCY"}, {"Notfallkarte", "Emergency card"},
    {"Geburtsdatum", "Date of birth"}, {"Blutgruppe", "Blood type"}, {"Allergien", "Allergies"},
    {"Medikamente", "Medicines"}, {"Vorerkrankungen", "Medical conditions"},
    {"Notfallkontakt 1 (Name, Telefon)", "Emergency contact 1 (name, phone)"},
    {"Notfallkontakt 2 (Name, Telefon)", "Emergency contact 2 (name, phone)"},
    {"Hausarzt (Name, Telefon)", "Family doctor (name, phone)"},
    {"Hinweise (Organspende, Patientenverfügung, Sprache)", "Notes (organ donor, living will, language)"},
    {"Notrufe", "Emergency"}, {"Karte", "Card"},
    {"Noch keine Angaben. Unten auf »Ändern« tippen.", "No details yet. Tap »Edit« below."},
    {"keine Angabe", "not specified"},
    {"Europaweit: Rettung, Feuerwehr", "Europe-wide: ambulance, fire"},
    {"Polizei (Deutschland)", "Police (Germany)"}, {"Polizei (Österreich)", "Police (Austria)"},
    {"Rettung (Österreich)", "Ambulance (Austria)"}, {"Polizei (Schweiz)", "Police (Switzerland)"},
    {"Rettung (Schweiz)", "Ambulance (Switzerland)"}, {"Giftnotruf (Berlin)", "Poison control (Berlin)"},
    {"Ärztlicher Bereitschaftsdienst (DE)", "Medical on-call service (DE)"},
    {"Telefonseelsorge (DE)", "Crisis helpline (DE)"}, {"Notruf USA, Kanada", "Emergency USA, Canada"},
    {"Notruf Großbritannien", "Emergency United Kingdom"}, {"Sperr-Notruf Karten (DE)", "Card blocking (DE)"},
    {"Wenn jemand zusammenbricht: laut ansprechen, Atmung prüfen, 112 wählen, Herzdruckmassage - die App »Takt« gibt den Rhythmus vor.",
     "If someone collapses: shout, check breathing, call emergency services, start chest compressions - the »Takt« app gives the rhythm."},
};

static const char *NOTRUFE[][2] = {
    {"112", "Europaweit: Rettung, Feuerwehr"},
    {"110", "Polizei (Deutschland)"},
    {"133", "Polizei (Österreich)"},
    {"144", "Rettung (Österreich)"},
    {"117", "Polizei (Schweiz)"},
    {"144", "Rettung (Schweiz)"},
    {"030 19240", "Giftnotruf (Berlin)"},
    {"116 117", "Ärztlicher Bereitschaftsdienst (DE)"},
    {"0800 111 0 111", "Telefonseelsorge (DE)"},
    {"911", "Notruf USA, Kanada"},
    {"999", "Notruf Großbritannien"},
    {"116 116", "Sperr-Notruf Karten (DE)"},
};
#define N_NOTRUFE (int)(sizeof NOTRUFE / sizeof NOTRUFE[0])

static Liste *daten;
static char entwurf[MAX_LAENGE * 2];
static int ansicht = 0;   /* 0 Karte, 1 Notrufe */

static void zeichne(void);

static void formular_fertig(void)
{
    if (daten->anzahl == 0) liste_anhaengen(daten, entwurf);
    else liste_setzen(daten, 0, entwurf);
    if (!liste_speichern(daten, DATEI)) ui_hinweis("Die Datei ließ sich nicht schreiben.");
    zeichne();
}

static void k_aendern(void)
{
    int i;
    if (daten->anzahl) snprintf(entwurf, sizeof entwurf, "%s", daten->zeile[0]);
    else { entwurf[0] = 0; for (i = 1; i < N_FELDER; i++) strcat(entwurf, "\t"); }
    ui_formular(FELDER, N_FELDER, entwurf, sizeof entwurf, formular_fertig);
}

static void k_notrufe(void) { ansicht = 1; zeichne(); }
static void k_karte(void)   { ansicht = 0; zeichne(); }

static void k_ende(void) { CloseApp(); }
static Knopf knoepfe_karte[3] = { { "Zurück", k_ende }, { "Ändern", k_aendern }, { "Notrufe", k_notrufe } };
static Knopf knoepfe_notrufe[1] = { { "Zurück", k_karte } };

static void notruf_zeile(int i, int x, int y, int b, int h)
{
    int sp = b * 35 / 100;
    ui_fett(x, y, sp, h, NOTRUFE[i][0], ALIGN_LEFT);
    ui_text(x + sp, y, b - sp, h, T(NOTRUFE[i][1]), ALIGN_LEFT);
}

static void zeichne(void)
{
    int b = ui_breite(), zh = ui_zeilenhoehe(), rand = ui_rand(), y, i;
    char wert[MAX_LAENGE], name[MAX_LAENGE];

    if (ansicht == 1) {
        ui_seite("Notrufe", NULL, N_NOTRUFE, 0, notruf_zeile, knoepfe_notrufe, 1);
        y = zh + N_NOTRUFE * zh + zh / 2;
        ui_klein(rand, y, b - 2 * rand, zh * 3,
                 T("Wenn jemand zusammenbricht: laut ansprechen, Atmung prüfen, 112 wählen, Herzdruckmassage - die App »Takt« gibt den Rhythmus vor."),
                 ALIGN_LEFT);
        ui_zeigen();
        return;
    }
    ui_seite("NOTFALL", NULL, 0, 0, NULL, knoepfe_karte, 3);
    y = zh + zh / 4;
    if (daten->anzahl == 0) {
        ui_text(rand, y, b - 2 * rand, zh * 2, T("Noch keine Angaben. Unten auf »Ändern« tippen."), ALIGN_LEFT);
        ui_zeigen();
        return;
    }
    feld(daten->zeile[0], 0, name, sizeof name);
    ui_fett(rand, y, b - 2 * rand, zh, name[0] ? name : T("keine Angabe"), ALIGN_LEFT);
    y += zh + zh / 4;
    /* Geburtsdatum und Blutgruppe nebeneinander, der Rest untereinander */
    {
        int halb = (b - 2 * rand) / 2;
        char w2[MAX_LAENGE];
        feld(daten->zeile[0], 1, wert, sizeof wert);
        feld(daten->zeile[0], 2, w2, sizeof w2);
        ui_klein(rand, y, halb, zh / 2, T(FELDER[1]), ALIGN_LEFT);
        ui_klein(rand + halb, y, halb, zh / 2, T(FELDER[2]), ALIGN_LEFT);
        y += zh / 2;
        ui_text(rand, y, halb, zh * 3 / 4, wert[0] ? wert : "-", ALIGN_LEFT);
        ui_fett(rand + halb, y, halb, zh * 3 / 4, w2[0] ? w2 : "-", ALIGN_LEFT);
        y += zh * 3 / 4 + zh / 4;
    }
    for (i = 3; i < N_FELDER; i++) {
        char beschriftung[96];
        int hoehe = (i <= 5 || i == 9) ? zh * 5 / 4 : zh * 3 / 4;
        char *k;
        feld(daten->zeile[0], i, wert, sizeof wert);
        snprintf(beschriftung, sizeof beschriftung, "%s", T(FELDER[i]));
        if ((k = strstr(beschriftung, " ("))) *k = 0;     /* nur das Stichwort */
        ui_klein(rand, y, b - 2 * rand, zh / 2, beschriftung, ALIGN_LEFT);
        y += zh / 2;
        if (i <= 5 && wert[0]) ui_fett(rand, y, b - 2 * rand, hoehe, wert, ALIGN_LEFT);
        else ui_text(rand, y, b - 2 * rand, hoehe, wert[0] ? wert : "-", ALIGN_LEFT);
        y += hoehe + zh / 4;
    }
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k;
    if (ansicht == 1) { k = ui_knopf_bei(x, y, 1); if (k >= 0) knoepfe_notrufe[k].tun(); return 1; }
    k = ui_knopf_bei(x, y, 3);
    if (k >= 0) { knoepfe_karte[k].tun(); return 1; }
    return 0;
}

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        daten = liste_neu();
        liste_laden(daten, DATEI);
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (p1 == IV_KEY_BACK) { if (ansicht) { k_karte(); return 1; } CloseApp(); }
        return 0;
    case EVT_EXIT: liste_frei(daten); return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}

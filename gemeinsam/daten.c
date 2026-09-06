/* Umsetzung des gemeinsamen Unterbaus. Siehe daten.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <sys/stat.h>
#include <stdarg.h>
#include "daten.h"

void protokoll(const char *format, ...)
{
    char zeit[32];
    va_list args;
    FILE *f = fopen(DATEN_ORDNER "/programm.log", "a");
    if (!f) return;
    jetzt(zeit, sizeof zeit);
    fprintf(f, "%s  ", zeit);
    va_start(args, format);
    vfprintf(f, format, args);
    va_end(args);
    fputc('\n', f);
    fclose(f);
}

Liste *liste_neu(void)
{
    Liste *l = calloc(1, sizeof(Liste));
    l->platz = 64;
    l->zeile = calloc(l->platz, sizeof(char *));
    l->anzahl = 0;
    return l;
}

void liste_frei(Liste *l)
{
    int i;
    if (!l) return;
    for (i = 0; i < l->anzahl; i++) free(l->zeile[i]);
    free(l->zeile);
    free(l);
}

static void platz_schaffen(Liste *l)
{
    if (l->anzahl < l->platz) return;
    l->platz *= 2;
    l->zeile = realloc(l->zeile, l->platz * sizeof(char *));
}

void liste_anhaengen(Liste *l, const char *text)
{
    if (l->anzahl >= MAX_ZEILEN) return;
    platz_schaffen(l);
    l->zeile[l->anzahl++] = strdup(text ? text : "");
}

void liste_setzen(Liste *l, int i, const char *text)
{
    if (i < 0 || i >= l->anzahl) return;
    free(l->zeile[i]);
    l->zeile[i] = strdup(text ? text : "");
}

void liste_loeschen(Liste *l, int i)
{
    int k;
    if (i < 0 || i >= l->anzahl) return;
    free(l->zeile[i]);
    for (k = i; k < l->anzahl - 1; k++) l->zeile[k] = l->zeile[k + 1];
    l->anzahl--;
}

void liste_tauschen(Liste *l, int a, int b)
{
    char *h;
    if (a < 0 || b < 0 || a >= l->anzahl || b >= l->anzahl) return;
    h = l->zeile[a]; l->zeile[a] = l->zeile[b]; l->zeile[b] = h;
}

/* Sortiert nach dem ersten Feld. Umlaute werden dabei wie ihr Grundbuchstabe
 * einsortiert, damit "Ärzte" bei A steht und nicht hinter Z. */
static int schluessel(unsigned char c)
{
    switch (c) {
    case 0xC4: case 0xE4: return 'a';   /* Ae, ae in Latin-1 */
    case 0xD6: case 0xF6: return 'o';
    case 0xDC: case 0xFC: return 'u';
    case 0xDF: return 's';
    default: return tolower(c);
    }
}

static int vergleiche(const void *x, const void *y)
{
    const unsigned char *a = *(const unsigned char **)x;
    const unsigned char *b = *(const unsigned char **)y;
    while (*a && *b) {
        int ka = schluessel(*a), kb = schluessel(*b);
        if (ka != kb) return ka - kb;
        a++; b++;
    }
    return (int)*a - (int)*b;
}

void liste_sortieren(Liste *l)
{
    if (l->anzahl > 1) qsort(l->zeile, l->anzahl, sizeof(char *), vergleiche);
}

static void pfad_bauen(const char *datei, char *ziel, int groesse)
{
    snprintf(ziel, groesse, "%s/%s", DATEN_ORDNER, datei);
}

int liste_laden(Liste *l, const char *datei)
{
    /* Der Lesepuffer ist bewusst viel groesser als MAX_LAENGE: Eine Zeile,
     * die nicht in den Puffer passt, wuerde sonst in mehrere Eintraege
     * zerhackt - lange Gebete und Karteikarten erschienen als Unsinn. */
    static char zeile[16384];
    char pfad[MAX_LAENGE];
    FILE *f;
    int i;
    for (i = 0; i < l->anzahl; i++) free(l->zeile[i]);
    l->anzahl = 0;
    pfad_bauen(datei, pfad, sizeof(pfad));
    f = fopen(pfad, "r");
    if (!f) return 0;
    while (fgets(zeile, sizeof(zeile), f)) {
        int n = strlen(zeile);
        while (n > 0 && (zeile[n - 1] == '\n' || zeile[n - 1] == '\r')) zeile[--n] = 0;
        if (n > 0) liste_anhaengen(l, zeile);
    }
    fclose(f);
    return l->anzahl;
}

int liste_speichern(Liste *l, const char *datei)
{
    char pfad[MAX_LAENGE], sicher[MAX_LAENGE];
    FILE *f;
    int i;
    mkdir(DATEN_ORDNER, 0777);
    pfad_bauen(datei, pfad, sizeof(pfad));
    snprintf(sicher, sizeof(sicher), "%s.neu", pfad);
    /* Erst vollstaendig schreiben, dann umbenennen: Ein Abbruch mitten im
     * Schreiben darf die vorhandenen Daten nicht zerstoeren. */
    f = fopen(sicher, "w");
    if (!f) return 0;
    for (i = 0; i < l->anzahl; i++) fprintf(f, "%s\n", l->zeile[i]);
    fflush(f);
    fclose(f);
    remove(pfad);
    rename(sicher, pfad);
    return 1;
}

char *feld(const char *zeile, int nr, char *puffer, int groesse)
{
    const char *p = zeile;
    int i = 0, n = 0;
    puffer[0] = 0;
    if (!zeile) return puffer;
    while (i < nr && *p) { if (*p == '\t') i++; p++; }
    if (i < nr) return puffer;
    while (*p && *p != '\t' && n < groesse - 1) puffer[n++] = *p++;
    puffer[n] = 0;
    return puffer;
}

int feld_anzahl(const char *zeile)
{
    int n = 1;
    const char *p = zeile;
    if (!zeile || !*zeile) return 0;
    while (*p) { if (*p == '\t') n++; p++; }
    return n;
}

void feld_setzen(char *zeile, int nr, const char *wert, int groesse)
{
    char neu[MAX_LAENGE * 2] = "", puffer[MAX_LAENGE];
    int anzahl = feld_anzahl(zeile), i, max;
    max = (nr + 1 > anzahl) ? nr + 1 : anzahl;
    for (i = 0; i < max; i++) {
        if (i) strncat(neu, "\t", sizeof(neu) - strlen(neu) - 1);
        if (i == nr) strncat(neu, wert ? wert : "", sizeof(neu) - strlen(neu) - 1);
        else strncat(neu, feld(zeile, i, puffer, sizeof(puffer)), sizeof(neu) - strlen(neu) - 1);
    }
    snprintf(zeile, groesse, "%s", neu);
}

void kuerzen(char *s)
{
    int n, a = 0;
    if (!s) return;
    n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = 0;
    while (s[a] && isspace((unsigned char)s[a])) a++;
    if (a) memmove(s, s + a, strlen(s + a) + 1);
}

/* Suche ohne Ruecksicht auf Gross- und Kleinschreibung. Fuer Umlaute in UTF-8
 * werden die beiden Bytes zusammen behandelt, damit "Mueller" auch "MUELLER"
 * findet und die Suche nach "ae" den Namen "Bäcker" nicht zerreisst. */
static int gleich_ohne_fall(unsigned char a, unsigned char b)
{
    return tolower(a) == tolower(b);
}

int enthaelt(const char *heu, const char *nadel)
{
    int nh, nn, i, k;
    if (!heu || !nadel || !*nadel) return 1;
    nh = strlen(heu); nn = strlen(nadel);
    for (i = 0; i + nn <= nh; i++) {
        for (k = 0; k < nn; k++)
            if (!gleich_ohne_fall((unsigned char)heu[i + k], (unsigned char)nadel[k])) break;
        if (k == nn) return 1;
    }
    return 0;
}

static int datum_lesen(const char *datum, struct tm *t)
{
    int j, m, d;
    if (!datum || sscanf(datum, "%d-%d-%d", &j, &m, &d) != 3) return 0;
    if (j < 1900 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    memset(t, 0, sizeof(*t));
    t->tm_year = j - 1900; t->tm_mon = m - 1; t->tm_mday = d; t->tm_hour = 12;
    t->tm_isdst = -1;
    return 1;
}

int datum_gueltig(const char *datum)
{
    struct tm t;
    return datum_lesen(datum, &t) && mktime(&t) != (time_t)-1;
}

/* Tage von heute bis zu einem Datum. Grosse Zahl, wenn kein Datum da ist,
 * damit Posten ohne Datum in Listen ganz unten stehen. Gerechnet wird mit
 * Mittag, damit die Sommerzeit keinen Tag verschluckt. */
int tage_bis(const char *datum)
{
    struct tm t, h;
    time_t ziel, heute_s, jetzt_s = time(NULL);
    if (!datum_lesen(datum, &t)) return 99999;
    ziel = mktime(&t);
    if (ziel == (time_t)-1) return 99999;
    h = *localtime(&jetzt_s);
    h.tm_hour = 12; h.tm_min = 0; h.tm_sec = 0; h.tm_isdst = -1;
    heute_s = mktime(&h);
    {
        /* Beide Zeitpunkte liegen auf Mittag; Rest bleibt hoechstens die
         * Sommerzeitstunde. Kaufmaennisch runden, auch bei negativen Tagen. */
        long d = (long)(ziel - heute_s);
        return (int)((d >= 0 ? d + 43200 : d - 43200) / 86400);
    }
}

void datum_plus(const char *datum, int tage, char *puffer, int groesse)
{
    struct tm t;
    time_t s;
    if (!datum_lesen(datum, &t)) { snprintf(puffer, groesse, "%s", datum ? datum : ""); return; }
    s = mktime(&t) + (time_t)tage * 86400;
    strftime(puffer, groesse, "%Y-%m-%d", localtime(&s));
}

int wochentag(const char *datum)
{
    struct tm t;
    time_t s;
    if (!datum_lesen(datum, &t)) return -1;
    s = mktime(&t);
    if (s == (time_t)-1) return -1;
    t = *localtime(&s);
    return (t.tm_wday + 6) % 7;
}

void heute(char *puffer, int groesse)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(puffer, groesse, "%Y-%m-%d", tm);
}

void jetzt(char *puffer, int groesse)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(puffer, groesse, "%Y-%m-%d %H:%M", tm);
}

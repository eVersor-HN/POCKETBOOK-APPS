/* Umsetzung der Zweisprachigkeit. Siehe sprache.h. */
#include <string.h>
#include <stdlib.h>
#include "inkview.h"
#include "sprache.h"

/* Woerter, die in mehreren Apps vorkommen */
static const char *GEMEINSAM[][2] = {
    {"Zurück", "Back"}, {"Weiter", "Next"}, {"Neu", "New"}, {"Ändern", "Edit"},
    {"Löschen", "Delete"}, {"Liste", "List"}, {"Suchen", "Search"}, {"Heute", "Today"},
    {"Ja", "Yes"}, {"Nein", "No"}, {"Abbrechen", "Cancel"}, {"Fertig", "Done"},
    {"Hinweis", "Note"}, {"Frage", "Question"}, {"Alle", "All"}, {"Start", "Start"},
    {"Stopp", "Stop"}, {"Null", "Reset"}, {"Kategorie", "Category"},
    {"Noch nichts eingetragen.", "Nothing entered yet."},
    {"Die Datei ließ sich nicht schreiben.", "The file could not be written."},
    {"Ohne Namen wird nichts gespeichert.", "Nothing is saved without a name."},
    {"Wirklich löschen?", "Really delete?"},
    {"Diesen Eintrag löschen?", "Delete this entry?"},
    {"Name", "Name"}, {"Text", "Text"}, {"Datum", "Date"}, {"Notiz", "Note"},
    {"Tage", "days"}, {"Tag", "day"}, {"heute", "today"}, {"morgen", "tomorrow"},
    {"gestern", "yesterday"}, {"abgelaufen", "overdue"}, {"fällig", "due"},
    {"noch %d Tage", "%d days left"}, {"seit %d Tagen", "%d days ago"},
    {"Montag", "Monday"}, {"Dienstag", "Tuesday"}, {"Mittwoch", "Wednesday"},
    {"Donnerstag", "Thursday"}, {"Freitag", "Friday"}, {"Samstag", "Saturday"},
    {"Sonntag", "Sunday"},
    {"Mo", "Mo"}, {"Di", "Tu"}, {"Mi", "We"}, {"Do", "Th"}, {"Fr", "Fr"}, {"Sa", "Sa"}, {"So", "Su"},
    {"Januar", "January"}, {"Februar", "February"}, {"März", "March"}, {"April", "April"},
    {"Mai", "May"}, {"Juni", "June"}, {"Juli", "July"}, {"August", "August"},
    {"September", "September"}, {"Oktober", "October"}, {"November", "November"},
    {"Dezember", "December"},
};

static const char *(*app_tabelle)[2] = 0;
static int app_anzahl = 0;
static int englisch = -1;

int sprache_englisch(void)
{
    if (englisch < 0) {
        /* Jedes Programm gibt es als deutsche und als englische Ausgabe: Das
         * Startskript (Kontakte.app bzw. Contacts.app) setzt APP_SPRACHE.
         * Fehlt die Variable, entscheidet die Sprache des Geraets. */
        const char *l = getenv("APP_SPRACHE");
        if (!l || !*l) l = currentLang();
        englisch = !(l && (l[0] == 'd' || l[0] == 'D') && (l[1] == 'e' || l[1] == 'E'));
    }
    return englisch;
}

void sprache_tabelle(const char *(*tabelle)[2], int anzahl)
{
    app_tabelle = tabelle;
    app_anzahl = anzahl;
}

const char *T(const char *deutsch)
{
    int i;
    if (!deutsch || !sprache_englisch()) return deutsch;
    for (i = 0; i < app_anzahl; i++)
        if (strcmp(app_tabelle[i][0], deutsch) == 0) return app_tabelle[i][1];
    for (i = 0; i < (int)(sizeof GEMEINSAM / sizeof GEMEINSAM[0]); i++)
        if (strcmp(GEMEINSAM[i][0], deutsch) == 0) return GEMEINSAM[i][1];
    return deutsch;
}

/* Hilfe - was die Programme tun und wie man sie bedient.
 *
 * Ein Programm für alles: Zuerst die wichtigen Hinweise (Haftung, Medizin,
 * Notruf, Daten, Quellen), dann jedes Programm mit dem, was es tut und wie
 * es bedient wird. Mit einem Gruppennamen als Argument (alltag, vorsorge,
 * lernen) zeigt es nur diese Gruppe; die Startskripte rufen es ohne auf.
 *
 * Die Texte stehen hier im Quelltext, deutsch und englisch, damit die Hilfe
 * ohne Datendateien auskommt.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inkview.h"
#include "../gemeinsam/daten.h"
#include "../gemeinsam/ui.h"

typedef struct { const char *gruppe, *name, *was, *wie; } Eintrag;

static const Eintrag E[] = {
 {"hinweise", "Wichtiger Hinweis",
  "Diese Programme sind ein privates Hilfsmittel für den Alltag und für Zeiten ohne Strom und Netz. Sie ersetzen keinen Arzt, keinen Apotheker, keinen Rettungsdienst und keine amtliche Auskunft.",
  "Alle Inhalte wurden mit Sorgfalt zusammengestellt, können aber Fehler enthalten oder veraltet sein. Die Nutzung geschieht auf eigene Verantwortung; eine Haftung für Schäden, die aus der Nutzung oder aus fehlerhaften Angaben entstehen, ist ausgeschlossen. Prüfe wichtige Angaben immer an einer zweiten, verlässlichen Quelle."},
 {"hinweise", "Medizinische Hinweise",
  "Medikamente, Takt, Notfallkarte und die Gesundheitsangaben sind Gedächtnisstützen, keine medizinische Beratung.",
  "Dosis, Einnahmezeiten und Bestände trägst du selbst ein; die Programme rechnen nur damit. Sie können Wechselwirkungen, Allergien oder Vorerkrankungen nicht beurteilen. Der Taktgeber gibt ein Tempo vor, ersetzt aber keine Ausbildung in Erster Hilfe. Bei Unsicherheit, bei schweren Beschwerden oder in einem Notfall gilt immer: Fachleute fragen, Notruf wählen."},
 {"hinweise", "Notruf und Notfall",
  "In einem echten Notfall zuerst den Notruf wählen: 112 in Europa, 911 in Nordamerika.",
  "Die Notrufnummern in der Notfallkarte sind allgemeine Angaben und können sich ändern; prüfe sie für deinen Aufenthaltsort. Ein Lesegerät ist kein Telefon und kein Funkgerät. Verlasse dich in Gefahr nicht auf ein Gerät, dessen Akku leer sein kann."},
 {"hinweise", "Daten und Sicherheit",
  "Alles, was du eingibst, liegt unverschlüsselt als Textdatei im Ordner Daten auf dem Gerät.",
  "Wer das Gerät in die Hand bekommt, kann diese Dateien lesen: Kontakte, Notizen, Medikamente, Notfallkarte, Haushaltsbuch. Trage nichts ein, was in fremden Händen Schaden anrichten könnte, und sichere den Ordner Daten gelegentlich auf einen Rechner. Ein Werksreset des Geräts löscht die Daten nicht, ein Formatieren schon."},
 {"hinweise", "Quellen und Rechte",
  "Bibelworte auf Deutsch nach der Luther-Übersetzung von 1912, auf Englisch nach der King James Version; welche Übersetzung geladen ist, steht in Glaube unter jedem Bibelwort. Gebete aus der Überlieferung, aus gemeinfreien Liedern oder selbst formuliert.",
  "Luther 1912 und King James Version sind gemeinfrei. Wer eine andere Übersetzung in Daten/glaube einträgt, ist für deren Rechte selbst verantwortlich. Sonnen- und Mondzeiten, Umrechnungen und Gartenzeiten sind Näherungen. Die Programme selbst stehen unter der MIT-Lizenz; SDK und InkView gehören PocketBook."},
 {"alltag", "Suche",
  "Findet Bücher im ganzen Bestand nach Autor, Titel oder Stichwort und öffnet sie unmittelbar.",
  "Unten »Suchen« antippen, ein oder mehrere Wörter eingeben - die Reihenfolge ist egal. Einen Treffer antippen, dann »Buch öffnen«."},
 {"alltag", "Kontakte",
  "Adressbuch mit Name, Telefon, E-Mail und Notiz.",
  "»Neu« fragt die Felder nacheinander ab; leere Felder sind erlaubt, nur der Name muss sein. Einen Eintrag antippen für Ändern und Löschen. »Suchen« filtert über alle Felder."},
 {"alltag", "Einkauf",
  "Einkaufsliste zum Abhaken.",
  "»Neu« fragt so lange nach Posten, bis du ein leeres Feld bestätigst. Ein Posten wird durch Antippen abgehakt, »Leeren« räumt die abgehakten fort. »Häufig« zeigt vierzig gängige Waren zum Antippen."},
 {"alltag", "Notizen",
  "Aufzeichnungen mit Datum und Uhrzeit, geordnet nach eigenen Kategorien.",
  "»Neu« fragt erst nach der Kategorie, dann nach dem Text. »Kategorie« filtert die Liste und legt neue Kategorien an. Eine Notiz antippen zum Lesen, Ändern, Umhängen oder Löschen."},
 {"alltag", "Kalender",
  "Monatsblatt mit Punkt an belegten Tagen, Tagesansicht, jährliche Einträge, Vorschau.",
  "Einen Tag antippen, dann »Neu« für einen Termin oder »Jährlich« für Geburtstage. »Termine« zeigt die nächsten sechzig Tage. Die Pfeile blättern die Monate."},
 {"alltag", "Aufgaben",
  "Erledigungsliste mit Fälligkeit, Wichtigkeit und Wiederholung.",
  "»Neu« fragt Text, Datum, Wichtigkeit (1 bis 3, leer = 2) und Wiederholung in Tagen (leer = keine). Überfälliges steht fett und oben. Eine Aufgabe antippen, dann »Erledigt«: Mit Wiederholung rückt sie vor, sonst wandert sie zu den Erledigten."},
 {"alltag", "Timer",
  "Drei Küchentimer und eine Stoppuhr.",
  "Ein Feld antippen, dann »+1 min« oder »+10 min« und »Start«. Ein abgelaufener Timer lässt den Bildschirm blinken und bleibt schwarz, bis er angetippt wird. Bei der Stoppuhr merkt »Runde« Zwischenzeiten."},
 {"alltag", "Umrechner",
  "Ein Wert, alle Einheiten der Kategorie auf einmal.",
  "»Kategorie« wählen, »Einheit« wählen, »Wert« eingeben. Oder eine Zeile antippen: Dann gilt diese Einheit als Eingabe. Temperatur und Verbrauch werden richtig, nicht nur proportional gerechnet."},
 {"alltag", "Haushaltsbuch",
  "Ausgaben und Einnahmen nach Kategorie mit Monatsübersicht.",
  "»Neu« fragt Kategorie, Betrag und Zweck. Einnahmen kommen in die Kategorie »Einnahme«. »Monat« zeigt die Summen je Kategorie und den Saldo; die Pfeile blättern die Monate."},
 {"vorsorge", "Vorrat",
  "Vorratsverwaltung nach Ablaufdatum.",
  "»Neu« fragt Ware, Menge, Einheit, Haltbarkeitsdatum und Ort. Abgelaufenes steht fett oben, »Bald« zeigt nur, was in dreißig Tagen abläuft, und noch einmal angetippt wieder alles. »Verbraucht« nimmt einen Posten heraus und bietet an, ihn auf die Einkaufsliste zu setzen."},
 {"vorsorge", "Rezepte",
  "Rezeptkasten mit der Frage, was sich aus dem Vorrat kochen lässt.",
  "»Kochbar« zeigt nur Rezepte, deren Zutaten alle im Vorrat stehen; fehlende Zutaten tragen einen Stern. »Einkaufen« setzt das Fehlende auf die Einkaufsliste. Achtzehn Vorratsrezepte liegen bei, eigene kommen mit »Neu« dazu."},
 {"vorsorge", "Medikamente",
  "Einnahmeplan für den Tag, Bestand und Reichweite.",
  "»Neu« fragt Name, Dosis, Uhrzeiten (als Stunden, etwa 8 13 20), Bestand und Dosen je Tag. Der Tagesplan zeigt jede Einnahme mit Kästchen; Antippen hakt ab und zählt den Bestand herunter. »+10« erhöht den Bestand nach dem Einkauf; »Liste« zeigt alle Mittel."},
 {"vorsorge", "Notfallkarte",
  "Die eigenen Notfalldaten für Helfer auf einem Bildschirm.",
  "»Ändern« fragt Name, Geburtsdatum, Blutgruppe, Allergien, Medikamente, Vorerkrankungen, Notfallkontakte, Hausarzt und Hinweise ab. »Notrufe« zeigt die wichtigen Nummern."},
 {"vorsorge", "Prüfplan",
  "Ausrüstung mit Prüfintervall: was fällig ist, steht oben.",
  "Zwölf Posten sind vorbereitet, von Batterien bis Fahrzeug. Einen Posten antippen, dann »Geprüft«: Das Datum springt auf heute, der nächste Termin rückt um das Intervall vor. »Neu« legt eigene Posten an."},
 {"vorsorge", "Logbuch",
  "Tagesprotokoll mit Wetter, Temperatur und Vorkommnissen.",
  "»Neu« fragt das Wetter aus einer Liste, die Temperatur und den Text. Neueste Einträge oben; antippen zum Lesen und Ändern."},
 {"vorsorge", "Takt",
  "Taktgeber für die Herzdruckmassage.",
  "»Start« antippen und im Takt des Balkens drücken, 100 bis 120 Mal je Minute. Der Zähler läuft bis 30, dann kommt der Hinweis auf die zwei Beatmungen. Zuerst immer: laut ansprechen, Atmung prüfen, 112 rufen."},
 {"vorsorge", "Sonne und Mond",
  "Auf- und Untergang, Dämmerung, Tageslänge, Mondphase.",
  "»Ort« fragt Breite und Länge in Grad (Nord und Ost positiv). Die Liste zeigt vierzehn Tage; eine Zeile antippen zeigt die Dämmerung und den Mond. Die Pfeile blättern je zwei Wochen."},
 {"vorsorge", "Gartenkalender",
  "Was in diesem Monat zu säen, zu pflanzen und zu ernten ist.",
  "Die Monatsansicht listet nach Tätigkeit; eine Pflanze antippen zeigt ihr ganzes Jahr. »Pflanzen« ist die alphabetische Liste. »Beete« sind eigene Einträge: Beet, Kultur, Datum, Notiz."},
 {"lernen", "Karteikarten",
  "Lernen mit wachsenden Abständen.",
  "Einen Kartensatz wählen. Die Frage lesen, »Antwort« antippen (oder die Karte), dann ehrlich »Gewusst« oder »Nochmal«. Gewusste Karten kommen nach 1, 2, 4, 8, 16, 32 Tagen wieder; nicht gewusste noch in derselben Runde. Eigene Sätze: Textdateien in Daten/karten."},
 {"lernen", "Morse",
  "Übersetzer, Blinkgeber, Trainer und Tabelle.",
  "»Text« eingeben, der Morsecode erscheint darunter. »Blinken« sendet ihn als Lichtsignal über den ganzen Bildschirm. »Üben« zeigt ein Zeichen als Code; »Lösung« deckt es auf."},
 {"lernen", "Wörter raten",
  "Galgenmännchen und Buchstabensalat.",
  "Unten die Buchstaben antippen; acht Fehler sind erlaubt. »Salat« zeigt die Buchstaben eines Worts durcheinander, »Lösung« deckt es auf. Die Wortliste richtet sich nach der Gerätesprache."},
 {"lernen", "Spieleabend",
  "Würfelsatz, Münze und Punktezähler.",
  "»W-Satz« legt fest, wie viele Würfel welcher Art fallen sollen, etwa 2 x W6 und 4 x W12. »Würfeln« zeigt jeden Würfel als Bild, je Art die Summe und unten das Gesamt; bei vielen Würfeln blättert ein Tipp auf die Würfel weiter. »Münze« wirft eine Münze. »Punkte« zählt für vier Spieler; den Namen antippen, um ihn zu ändern."},
 {"lernen", "Glaube",
  "Bibelwort zum Anliegen, Wort für heute, Gebete.",
  "»Bibelwort« fragt, was dich beschäftigt, dann genauer, und zeigt eine Stelle dazu; »Nächstes« die nächste. »Wort für heute« ist jeden Tag ein anderes. »Gebete« nach Gruppen, vom Vater unser bis zum Rosenkranz."},
};
#define N (int)(sizeof E / sizeof E[0])

static const char *SPRACHE[][2] = {
    {"Hinweise", "Notices"},
    {"Wichtiger Hinweis", "Important notice"}, {"Diese Programme sind ein privates Hilfsmittel für den Alltag und für Zeiten ohne Strom und Netz. Sie ersetzen keinen Arzt, keinen Apotheker, keinen Rettungsdienst und keine amtliche Auskunft.", "These apps are a private aid for everyday life and for times without power and network. They do not replace a doctor, a pharmacist, emergency services or official information."},
    {"Alle Inhalte wurden mit Sorgfalt zusammengestellt, können aber Fehler enthalten oder veraltet sein. Die Nutzung geschieht auf eigene Verantwortung; eine Haftung für Schäden, die aus der Nutzung oder aus fehlerhaften Angaben entstehen, ist ausgeschlossen. Prüfe wichtige Angaben immer an einer zweiten, verlässlichen Quelle.", "All content was compiled with care but may contain errors or be out of date. Use is at your own risk; liability for damage arising from use or from incorrect information is excluded. Always check important details against a second, reliable source."},
    {"Medizinische Hinweise", "Medical notice"}, {"Medikamente, Takt, Notfallkarte und die Gesundheitsangaben sind Gedächtnisstützen, keine medizinische Beratung.", "Medicines, Beat, Emergency card and the health entries are memory aids, not medical advice."},
    {"Dosis, Einnahmezeiten und Bestände trägst du selbst ein; die Programme rechnen nur damit. Sie können Wechselwirkungen, Allergien oder Vorerkrankungen nicht beurteilen. Der Taktgeber gibt ein Tempo vor, ersetzt aber keine Ausbildung in Erster Hilfe. Bei Unsicherheit, bei schweren Beschwerden oder in einem Notfall gilt immer: Fachleute fragen, Notruf wählen.", "You enter dose, times and stock yourself; the apps only calculate with them. They cannot judge interactions, allergies or pre-existing conditions. The beat app sets a tempo but does not replace first-aid training. When in doubt, with serious symptoms or in an emergency, always ask professionals and call the emergency number."},
    {"Notruf und Notfall", "Emergency"}, {"In einem echten Notfall zuerst den Notruf wählen: 112 in Europa, 911 in Nordamerika.", "In a real emergency, call the emergency number first: 112 in Europe, 911 in North America."},
    {"Die Notrufnummern in der Notfallkarte sind allgemeine Angaben und können sich ändern; prüfe sie für deinen Aufenthaltsort. Ein Lesegerät ist kein Telefon und kein Funkgerät. Verlasse dich in Gefahr nicht auf ein Gerät, dessen Akku leer sein kann.", "The emergency numbers in the Emergency card are general information and may change; check them for your location. An e-reader is neither a phone nor a radio. In danger, do not rely on a device whose battery may be empty."},
    {"Daten und Sicherheit", "Data and safety"}, {"Alles, was du eingibst, liegt unverschlüsselt als Textdatei im Ordner Daten auf dem Gerät.", "Everything you enter is stored unencrypted as plain text in the Daten folder on the device."},
    {"Wer das Gerät in die Hand bekommt, kann diese Dateien lesen: Kontakte, Notizen, Medikamente, Notfallkarte, Haushaltsbuch. Trage nichts ein, was in fremden Händen Schaden anrichten könnte, und sichere den Ordner Daten gelegentlich auf einen Rechner. Ein Werksreset des Geräts löscht die Daten nicht, ein Formatieren schon.", "Whoever gets hold of the device can read these files: contacts, notes, medicines, emergency card, budget. Do not enter anything that could cause harm in the wrong hands, and back up the Daten folder to a computer now and then. A factory reset of the device does not delete the data; formatting does."},
    {"Quellen und Rechte", "Sources and rights"}, {"Bibelworte auf Deutsch nach der Luther-Übersetzung von 1912, auf Englisch nach der King James Version; welche Übersetzung geladen ist, steht in Glaube unter jedem Bibelwort. Gebete aus der Überlieferung, aus gemeinfreien Liedern oder selbst formuliert.", "Bible words in German follow the Luther translation of 1912, in English the King James Version; Faith shows the loaded translation under each Bible word. Prayers are traditional, from public-domain hymns, or written for this app."},
    {"Luther 1912 und King James Version sind gemeinfrei. Wer eine andere Übersetzung in Daten/glaube einträgt, ist für deren Rechte selbst verantwortlich. Sonnen- und Mondzeiten, Umrechnungen und Gartenzeiten sind Näherungen. Die Programme selbst stehen unter der MIT-Lizenz; SDK und InkView gehören PocketBook.", "Luther 1912 and the King James Version are in the public domain. Whoever loads another translation into Daten/glaube is responsible for its rights. Sun and moon times, unit conversions and garden dates are approximations. The programs themselves are under the MIT licence; SDK and InkView belong to PocketBook."},
    {"Hilfe", "Help"}, {"Alltag", "Everyday"}, {"Vorsorge", "Preparedness"}, {"Lernen und Spiele", "Learning and games"},
    {"Alle", "All"}, {"Was es tut", "What it does"}, {"So geht es", "How to use it"},
    {"Bitte zuerst die Hinweise lesen. Alle Programme speichern in Textdateien im Ordner Daten, lesbar mit jedem Editor. »Zurück« links unten führt eine Ebene höher und ganz oben aus dem Programm hinaus; Geschriebenes ist dann längst gespeichert.",
     "Please read the notices first. All apps store plain text files in the Daten folder, readable with any editor. »Back« at the bottom left goes up one level and, at the top level, out of the app; anything written is long since saved."},
    {"Suche", "Search"}, {"Kontakte", "Contacts"}, {"Einkauf", "Shopping"}, {"Notizen", "Notes"}, {"Kalender", "Calendar"},
    {"Aufgaben", "Tasks"}, {"Umrechner", "Converter"}, {"Haushaltsbuch", "Household book"}, {"Vorrat", "Stock"},
    {"Rezepte", "Recipes"}, {"Medikamente", "Medicines"}, {"Notfallkarte", "Emergency card"}, {"Prüfplan", "Inspection plan"},
    {"Logbuch", "Logbook"}, {"Takt", "Beat"}, {"Sonne und Mond", "Sun and moon"}, {"Gartenkalender", "Garden calendar"},
    {"Karteikarten", "Flashcards"}, {"Wörter raten", "Word games"}, {"Spieleabend", "Game night"}, {"Glaube", "Faith"},
    /* Beschreibungen */
    {"Findet Bücher im ganzen Bestand nach Autor, Titel oder Stichwort und öffnet sie unmittelbar.", "Finds books in the whole collection by author, title or keyword and opens them directly."},
    {"Unten »Suchen« antippen, ein oder mehrere Wörter eingeben - die Reihenfolge ist egal. Einen Treffer antippen, dann »Buch öffnen«.", "Tap »Search« below and enter one or more words in any order. Tap a hit, then »Open book«."},
    {"Adressbuch mit Name, Telefon, E-Mail und Notiz.", "Address book with name, phone, e-mail and note."},
    {"»Neu« fragt die Felder nacheinander ab; leere Felder sind erlaubt, nur der Name muss sein. Einen Eintrag antippen für Ändern und Löschen. »Suchen« filtert über alle Felder.", "»New« asks for the fields one after another; empty fields are fine, only the name is required. Tap an entry to edit or delete it. »Search« filters across all fields."},
    {"Einkaufsliste zum Abhaken.", "Shopping list with checkboxes."},
    {"»Neu« fragt so lange nach Posten, bis du ein leeres Feld bestätigst. Ein Posten wird durch Antippen abgehakt, »Leeren« räumt die abgehakten fort. »Häufig« zeigt vierzig gängige Waren zum Antippen.", "»New« keeps asking for items until you confirm an empty field. Tap an item to tick it off; »Clear« removes the ticked ones. »Frequent« shows forty common items to tap."},
    {"Aufzeichnungen mit Datum und Uhrzeit, geordnet nach eigenen Kategorien.", "Notes with date and time, sorted into your own categories."},
    {"»Neu« fragt erst nach der Kategorie, dann nach dem Text. »Kategorie« filtert die Liste und legt neue Kategorien an. Eine Notiz antippen zum Lesen, Ändern, Umhängen oder Löschen.", "»New« asks for the category first, then the text. »Category« filters the list and creates new categories. Tap a note to read, edit, move or delete it."},
    {"Monatsblatt mit Punkt an belegten Tagen, Tagesansicht, jährliche Einträge, Vorschau.", "Month view with dots on busy days, day view, yearly entries, preview."},
    {"Einen Tag antippen, dann »Neu« für einen Termin oder »Jährlich« für Geburtstage. »Termine« zeigt die nächsten sechzig Tage. Die Pfeile blättern die Monate.", "Tap a day, then »New« for an event or »Yearly« for birthdays. »Events« shows the next sixty days. The arrows turn the months."},
    {"Erledigungsliste mit Fälligkeit, Wichtigkeit und Wiederholung.", "To-do list with due date, importance and repetition."},
    {"»Neu« fragt Text, Datum, Wichtigkeit (1 bis 3, leer = 2) und Wiederholung in Tagen (leer = keine). Überfälliges steht fett und oben. Eine Aufgabe antippen, dann »Erledigt«: Mit Wiederholung rückt sie vor, sonst wandert sie zu den Erledigten.", "»New« asks for text, date, importance (1 to 3, empty = 2) and repetition in days (empty = none). Overdue tasks are bold and on top. Tap a task, then »Done«: with repetition it moves forward, otherwise it goes to the done list."},
    {"Drei Küchentimer und eine Stoppuhr.", "Three kitchen timers and a stopwatch."},
    {"Ein Feld antippen, dann »+1 min« oder »+10 min« und »Start«. Ein abgelaufener Timer lässt den Bildschirm blinken und bleibt schwarz, bis er angetippt wird. Bei der Stoppuhr merkt »Runde« Zwischenzeiten.", "Tap a field, then »+1 min« or »+10 min« and »Start«. A finished timer flashes the screen and stays black until tapped. For the stopwatch, »Lap« records split times."},
    {"Ein Wert, alle Einheiten der Kategorie auf einmal.", "One value, all units of the category at once."},
    {"»Kategorie« wählen, »Einheit« wählen, »Wert« eingeben. Oder eine Zeile antippen: Dann gilt diese Einheit als Eingabe. Temperatur und Verbrauch werden richtig, nicht nur proportional gerechnet.", "Choose »Category«, choose »Unit«, enter »Value«. Or tap a row: that unit becomes the input. Temperature and fuel consumption are converted properly, not just proportionally."},
    {"Ausgaben und Einnahmen nach Kategorie mit Monatsübersicht.", "Expenses and income by category with a monthly summary."},
    {"»Neu« fragt Kategorie, Betrag und Zweck. Einnahmen kommen in die Kategorie »Einnahme«. »Monat« zeigt die Summen je Kategorie und den Saldo; die Pfeile blättern die Monate.", "»New« asks for category, amount and purpose. Income goes into the »Income« category. »Month« shows the sums per category and the balance; the arrows turn the months."},
    {"Vorratsverwaltung nach Ablaufdatum.", "Stock management by expiry date."},
    {"»Neu« fragt Ware, Menge, Einheit, Haltbarkeitsdatum und Ort. Abgelaufenes steht fett oben, »Bald« zeigt nur, was in dreißig Tagen abläuft, und noch einmal angetippt wieder alles. »Verbraucht« nimmt einen Posten heraus und bietet an, ihn auf die Einkaufsliste zu setzen.", "»New« asks for item, amount, unit, best-before date and place. Expired items are bold and on top; »Soon« shows only what expires within thirty days. »Used up« removes an item and offers to put it on the shopping list."},
    {"Rezeptkasten mit der Frage, was sich aus dem Vorrat kochen lässt.", "Recipe box that tells you what you can cook from stock."},
    {"»Kochbar« zeigt nur Rezepte, deren Zutaten alle im Vorrat stehen; fehlende Zutaten tragen einen Stern. »Einkaufen« setzt das Fehlende auf die Einkaufsliste. Achtzehn Vorratsrezepte liegen bei, eigene kommen mit »Neu« dazu.", "»Cookable« shows only recipes whose ingredients are all in stock; missing ones carry a star. »Shop« puts the missing ones on the shopping list. Eighteen pantry recipes are included; add your own with »New«."},
    {"Einnahmeplan für den Tag, Bestand und Reichweite.", "Daily dose plan, stock and days remaining."},
    {"»Neu« fragt Name, Dosis, Uhrzeiten (als Stunden, etwa 8 13 20), Bestand und Dosen je Tag. Der Tagesplan zeigt jede Einnahme mit Kästchen; Antippen hakt ab und zählt den Bestand herunter. »+10« erhöht den Bestand nach dem Einkauf; »Liste« zeigt alle Mittel.", "»New« asks for name, dose, times (as hours, e.g. 8 13 20), stock and doses per day. The daily plan shows every dose with a checkbox; tapping ticks it off and counts the stock down. »Stock +10« after shopping."},
    {"Die eigenen Notfalldaten für Helfer auf einem Bildschirm.", "Your own emergency details for helpers on one screen."},
    {"»Ändern« fragt Name, Geburtsdatum, Blutgruppe, Allergien, Medikamente, Vorerkrankungen, Notfallkontakte, Hausarzt und Hinweise ab. »Notrufe« zeigt die wichtigen Nummern.", "»Edit« asks for name, date of birth, blood type, allergies, medicines, conditions, emergency contacts, doctor and notes. »Emergency« shows the important numbers."},
    {"Ausrüstung mit Prüfintervall: was fällig ist, steht oben.", "Equipment with inspection intervals: what is due is on top."},
    {"Zwölf Posten sind vorbereitet, von Batterien bis Fahrzeug. Einen Posten antippen, dann »Geprüft«: Das Datum springt auf heute, der nächste Termin rückt um das Intervall vor. »Neu« legt eigene Posten an.", "Twelve items are prepared, from batteries to vehicle. Tap an item, then »Checked«: the date jumps to today and the next date moves forward by the interval. »New« adds your own items."},
    {"Tagesprotokoll mit Wetter, Temperatur und Vorkommnissen.", "Daily record with weather, temperature and events."},
    {"»Neu« fragt das Wetter aus einer Liste, die Temperatur und den Text. Neueste Einträge oben; antippen zum Lesen und Ändern.", "»New« asks for the weather from a list, the temperature and the text. Newest entries on top; tap to read and edit."},
    {"Taktgeber für die Herzdruckmassage.", "Metronome for chest compressions."},
    {"»Start« antippen und im Takt des Balkens drücken, 100 bis 120 Mal je Minute. Der Zähler läuft bis 30, dann kommt der Hinweis auf die zwei Beatmungen. Zuerst immer: laut ansprechen, Atmung prüfen, 112 rufen.", "Tap »Start« and push in time with the bar, 100 to 120 per minute. The counter runs to 30, then comes the reminder for the two breaths. Always first: shout, check breathing, call for help."},
    {"Auf- und Untergang, Dämmerung, Tageslänge, Mondphase.", "Sunrise and sunset, twilight, day length, moon phase."},
    {"»Ort« fragt Breite und Länge in Grad (Nord und Ost positiv). Die Liste zeigt vierzehn Tage; eine Zeile antippen zeigt die Dämmerung und den Mond. Die Pfeile blättern je zwei Wochen.", "»Place« asks for latitude and longitude in degrees (north and east positive). The list shows fourteen days; tap a row for twilight and moon. The arrows turn two weeks at a time."},
    {"Was in diesem Monat zu säen, zu pflanzen und zu ernten ist.", "What to sow, plant and harvest this month."},
    {"Die Monatsansicht listet nach Tätigkeit; eine Pflanze antippen zeigt ihr ganzes Jahr. »Pflanzen« ist die alphabetische Liste. »Beete« sind eigene Einträge: Beet, Kultur, Datum, Notiz.", "The month view lists by task; tap a plant to see its whole year. »Plants« is the alphabetical list. »Beds« are your own entries: bed, crop, date, note."},
    {"Lernen mit wachsenden Abständen.", "Spaced repetition."},
    {"Einen Kartensatz wählen. Die Frage lesen, »Antwort« antippen (oder die Karte), dann ehrlich »Gewusst« oder »Nochmal«. Gewusste Karten kommen nach 1, 2, 4, 8, 16, 32 Tagen wieder; nicht gewusste noch in derselben Runde. Eigene Sätze: Textdateien in Daten/karten.", "Choose a card set. Read the question, tap »Answer« (or the card), then honestly »Knew it« or »Again«. Known cards return after 1, 2, 4, 8, 16, 32 days; unknown ones in the same round. Your own sets: text files in Daten/karten."},
    {"Übersetzer, Blinkgeber, Trainer und Tabelle.", "Translator, flasher, trainer and table."},
    {"»Text« eingeben, der Morsecode erscheint darunter. »Blinken« sendet ihn als Lichtsignal über den ganzen Bildschirm. »Üben« zeigt ein Zeichen als Code; »Lösung« deckt es auf.", "Enter »Text«; the Morse code appears below. »Flash« sends it as a light signal across the whole screen. »Practice« shows a character as code; »Answer« reveals it."},
    {"Galgenmännchen und Buchstabensalat.", "Hangman and scramble."},
    {"Unten die Buchstaben antippen; acht Fehler sind erlaubt. »Salat« zeigt die Buchstaben eines Worts durcheinander, »Lösung« deckt es auf. Die Wortliste richtet sich nach der Gerätesprache.", "Tap the letters below; eight mistakes are allowed. »Scramble« shows a word's letters shuffled, »Answer« reveals it. The word list follows the device language."},
    {"Würfelsatz, Münze und Punktezähler.", "Dice, coin and score keeper."},
    {"»W-Satz« legt fest, wie viele Würfel welcher Art fallen sollen, etwa 2 x W6 und 4 x W12. »Würfeln« zeigt jeden Würfel als Bild, je Art die Summe und unten das Gesamt; bei vielen Würfeln blättert ein Tipp auf die Würfel weiter. »Münze« wirft eine Münze. »Punkte« zählt für vier Spieler; den Namen antippen, um ihn zu ändern.", "»Dice set« defines how many dice of which kind to roll, e.g. 2 x d6 and 4 x d12. »Roll« shows every die as a picture, a sum per kind and the grand total at the bottom; with many dice, a tap on the dice turns the page. »Coin« flips a coin. »Scores« counts for four players; tap a name to change it."},
    {"Bibelwort zum Anliegen, Wort für heute, Gebete.", "A Bible word for a concern, word for today, prayers."},
    {"»Bibelwort« fragt, was dich beschäftigt, dann genauer, und zeigt eine Stelle dazu; »Nächstes« die nächste. »Wort für heute« ist jeden Tag ein anderes. »Gebete« nach Gruppen, vom Vater unser bis zum Rosenkranz.", "»Bible word« asks what is on your mind, then more precisely, and shows a passage; »Next« the next one. »Word for today« changes daily. »Prayers« by group, from the Our Father to the Rosary."},
};

static char gruppe[16] = "";
static int sicht[N], sicht_n = 0, erste = 0, gewaehlt = -1;

static void zeichne(void);

static void sicht_bauen(void)
{
    int i;
    sicht_n = 0;
    for (i = 0; i < N; i++) if (!gruppe[0] || strcmp(E[i].gruppe, gruppe) == 0) sicht[sicht_n++] = i;
}

static const char *gruppenname(const char *g)
{
    if (strcmp(g, "hinweise") == 0) return "Hinweise";
    if (strcmp(g, "alltag") == 0) return "Alltag";
    if (strcmp(g, "vorsorge") == 0) return "Vorsorge";
    return "Lernen und Spiele";
}

static void k_alle(void)    { gruppe[0] = 0; sicht_bauen(); erste = 0; gewaehlt = -1; zeichne(); }
static void k_liste(void)   { gewaehlt = -1; zeichne(); }
static void k_zurueck(void) { int p = ui_zeilen_je_seite(); erste -= p; if (erste < 0) erste = 0; zeichne(); }
static void k_weiter(void)  { int p = ui_zeilen_je_seite(); if (erste + p < sicht_n) erste += p; zeichne(); }

static void k_ende(void) { CloseApp(); }
static Knopf kn_liste[4] = { { "Zurück", k_ende }, { "Alle", k_alle }, { "<", k_zurueck }, { ">", k_weiter } };
static Knopf kn_einzeln[1] = { { "Zurück", k_liste } };

static void zeile(int i, int x, int y, int b, int h)
{
    const Eintrag *e = &E[sicht[i]];
    int sp = ui_spalte_rechts();
    ui_fett(x, y, b - sp, h, T(e->name), ALIGN_LEFT);
    if (!gruppe[0]) ui_klein(x + b - sp, y, sp, h, T(gruppenname(e->gruppe)), ALIGN_RIGHT);
}

static void zeichne(void)
{
    int b = ui_breite(), h = ui_hoehe(), zh = ui_zeilenhoehe(), rand = ui_rand(), y;
    char t[96];
    if (gewaehlt >= 0) {
        const Eintrag *e = &E[gewaehlt];
        ui_seite(T(e->name), NULL, 0, 0, NULL, kn_einzeln, 1);
        y = zh + zh / 3;
        ui_klein(rand, y, b - 2 * rand, zh * 2 / 3, T("Was es tut"), ALIGN_LEFT); y += zh * 2 / 3;
        ui_fett(rand, y, b - 2 * rand, zh * 2, T(e->was), ALIGN_LEFT); y += zh * 2 + zh / 3;
        ui_klein(rand, y, b - 2 * rand, zh * 2 / 3, T("So geht es"), ALIGN_LEFT); y += zh * 2 / 3;
        ui_absatz(rand, y, b - 2 * rand, h - y - zh * 5 / 4 - zh / 4, T(e->wie));
        ui_zeigen();
        return;
    }
    snprintf(t, sizeof t, "%s: %s", T("Hilfe"), T(gruppe[0] ? gruppenname(gruppe) : "Alle"));
    ui_seite(t, NULL, sicht_n, erste, zeile, kn_liste, 4);
    if (erste == 0 && sicht_n <= ui_zeilen_je_seite() - 3)
        ui_klein(rand, zh + sicht_n * zh + zh / 3, b - 2 * rand, zh * 3, T("Bitte zuerst die Hinweise lesen. Alle Programme speichern in Textdateien im Ordner Daten, lesbar mit jedem Editor. »Zurück« links unten führt eine Ebene höher und ganz oben aus dem Programm hinaus; Geschriebenes ist dann längst gespeichert."), ALIGN_LEFT);
    ui_zeigen();
}

static int tippen(int x, int y)
{
    int k, i;
    if (gewaehlt >= 0) { k = ui_knopf_bei(x, y, 1); if (k >= 0) k_liste(); return 1; }
    k = ui_knopf_bei(x, y, 4);
    if (k >= 0) { kn_liste[k].tun(); return 1; }
    i = ui_zeile_bei(y, erste, sicht_n);
    if (i >= 0) { gewaehlt = sicht[i]; zeichne(); return 1; }
    return 0;
}

static int handler(int typ, int p1, int p2)
{
    if (ui_modal(typ, p1, p2)) return 1;
    switch (typ) {
    case EVT_INIT:
        ui_start();
        sprache_tabelle(SPRACHE, sizeof SPRACHE / sizeof SPRACHE[0]);
        sicht_bauen();
        zeichne();
        return 1;
    case EVT_SHOW: zeichne(); return 1;
    case EVT_POINTERUP: return tippen(p1, p2);
    case EVT_KEYPRESS:
        if (gewaehlt < 0 && p1 == IV_KEY_PREV) { k_zurueck(); return 1; }
        if (gewaehlt < 0 && p1 == IV_KEY_NEXT) { k_weiter(); return 1; }
        if (p1 == IV_KEY_BACK) { if (gewaehlt >= 0) { k_liste(); return 1; } CloseApp(); }
        return 0;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1) snprintf(gruppe, sizeof gruppe, "%s", argv[1]);
    InkViewMain(handler);
    return 0;
}

# PocketBook-Alltagsprogramme

*English version: [README.md](README.md)*

Vierundzwanzig kleine Programme für PocketBook-Lesegeräte, geschrieben in C
gegen die InkView-Bibliothek des offiziellen SDK. Gedacht für den Alltag und
für Zeiten, in denen Strom und Netz fehlen: Alles läuft offline, alles
speichert in schlichten Textdateien, die sich am Rechner mit jedem Editor
öffnen lassen.

Jedes Programm gibt es als **deutsche und als englische Ausgabe** (etwa
`Kontakte.app` und `Contacts.app`). Beide starten dieselbe Programmdatei; das
Startskript setzt die Sprache. Im Menü des Geräts stehen zuerst die deutschen
Gruppen, dann die englischen, jeweils mit einer *Hilfe* am Ende.

Entwickelt und geprüft auf dem PocketBook Verse Pro (PB634, 1072 × 1448
Punkte, Firmware 6.8). Das Layout hängt nur an der Bildschirmhöhe und sollte
auf anderen Modellen derselben Firmware-Generation ebenso passen.

## Haftungsausschluss

**Bitte vor dem Gebrauch lesen. Dieselben Hinweise stehen auf dem Gerät als
erste Einträge der Hilfe-App.**

* Diese Programme sind ein privates Hilfsmittel. Sie ersetzen keinen Arzt,
  keinen Apotheker, keinen Rettungsdienst und keine amtliche Auskunft.
* Alle Inhalte wurden mit Sorgfalt zusammengestellt, können aber Fehler
  enthalten oder veraltet sein. Die Nutzung geschieht auf eigene
  Verantwortung. Eine Haftung für Schäden aus der Nutzung oder aus
  fehlerhaften Angaben ist, soweit gesetzlich zulässig, ausgeschlossen.
* **Medizin:** *Medikamente*, *Takt* (Herzdruckmassage), *Notfallkarte* und
  alle Gesundheitsangaben sind Gedächtnisstützen, keine medizinische
  Beratung. Dosis, Zeiten und Bestände trägst du selbst ein; die Programme
  rechnen nur damit. Sie können Wechselwirkungen, Allergien oder
  Vorerkrankungen nicht beurteilen. Der Taktgeber gibt ein Tempo vor und
  ersetzt keine Ausbildung in Erster Hilfe. Im Notfall zuerst den Notruf
  wählen (112 in Europa, 911 in Nordamerika).
* **Daten:** Alles, was du eingibst, liegt unverschlüsselt als Textdatei im
  Ordner `Daten` auf dem Gerät. Wer das Gerät in der Hand hat, kann es
  lesen. Trage nichts ein, was in fremden Händen Schaden anrichten könnte,
  und sichere den Ordner gelegentlich.
* **Quellen:** Bibelworte auf Deutsch nach der Luther-Übersetzung von 1912,
  auf Englisch nach der King James Version (beide gemeinfrei). Gebete sind
  überlieferte Texte, Strophen gemeinfreier Lieder oder für dieses Programm
  formuliert. Sonnen- und Mondzeiten, Umrechnungen und
  Gartenzeiten sind Näherungen.
* Die Programme stehen unter der MIT-Lizenz (siehe [LICENSE](LICENSE)). SDK
  und InkView gehören PocketBook. Dieses Projekt steht in keiner Verbindung
  zu PocketBook.

## Die Programme

**Alltag**

| Programm (DE / EN) | Was es tut |
|---|---|
| Suche / Search | Durchsucht ein Buchverzeichnis nach Autor, Titel oder Stichwort und öffnet den Treffer direkt |
| Kontakte / Contacts | Adressbuch mit Name, Telefon, E-Mail, Notiz |
| Einkauf / Shopping | Einkaufsliste zum Abhaken, vierzig häufige Waren zum Antippen |
| Notizen / Notes | Aufzeichnungen mit Datum und Uhrzeit, nach eigenen Kategorien |
| Kalender / Calendar | Monatsblatt, Tagesansicht, jährliche Einträge, Vorschau der nächsten sechzig Tage |
| Aufgaben / Tasks | Erledigungsliste mit Fälligkeit, Wichtigkeit und Wiederholung |
| Timer | Drei Küchentimer und eine Stoppuhr |
| Umrechner / Converter | Länge, Gewicht, Kochmaße, Temperatur, Fläche, Geschwindigkeit, Verbrauch, Zeit, Energie, Druck |
| Haushaltsbuch / Budget | Ausgaben und Einnahmen nach Kategorie, Monatsübersicht |
| Glaube / Faith | 592 Bibelworte zu 65 Anliegen, Wort für den Tag, 81 Gebete |
| Hilfe / Help | Hinweise und Haftungsausschluss, dann jedes Programm mit Bedienung |

**Vorsorge**

| Programm (DE / EN) | Was es tut |
|---|---|
| Vorrat / Pantry | Vorratsverwaltung nach Ablaufdatum |
| Rezepte / Recipes | Rezeptkasten; zeigt, was sich aus dem Vorrat kochen lässt, setzt Fehlendes auf die Einkaufsliste |
| Medikamente / Medicines | Einnahmeplan mit Kästchen, Bestand, Reichweite |
| Notfallkarte / Emergency card | Blutgruppe, Allergien, Medikamente, Notfallkontakte auf einem Bildschirm; Notrufnummern |
| Prüfplan / Check plan | Ausrüstung mit Prüfintervall: was fällig ist, steht oben |
| Logbuch / Logbook | Tagesprotokoll mit Wetter, Temperatur, Vorkommnissen |
| Takt / CPR beat | Taktgeber für die Herzdruckmassage |
| Sonne und Mond / Sun and moon | Auf- und Untergang, Dämmerung, Tageslänge, Mondphase aus Koordinaten |
| Gartenkalender / Garden calendar | Aussaat, Pflanzung, Ernte je Monat für dreißig Kulturen; eigene Beete |

**Lernen und Spiele**

| Programm (DE / EN) | Was es tut |
|---|---|
| Karteikarten / Flashcards | Lernen mit wachsenden Abständen; Kartensätze sind Textdateien |
| Morse | Übersetzer, Blinkgeber über den ganzen Bildschirm, Trainer, Tabelle |
| Wörter raten / Word games | Galgenmännchen und Buchstabensalat |
| Spieleabend / Game night | Würfelsatz von W4 bis W100 als Bilder, Münze, Punktezähler |

## Bedienung

Jede Ansicht hat links unten **Zurück**: eine Ebene höher, auf der obersten
Ebene hinaus zur App-Seite. Geblättert wird rechts unten mit `<` und `>`
oder mit den Blättertasten des Geräts. Neue Einträge fragen ihre Felder
nacheinander ab; der graue Hinweis im leeren Feld sagt, was hinein soll und
was ein leeres Feld bedeutet. Knopfbeschriftungen brechen nie um: Passt eine
Beschriftung nicht, wird die ganze Fußzeile eine Stufe kleiner gesetzt.

## Installation

Voraussetzung: ein PocketBook mit der Firmware-Generation 6, per USB verbunden.

1. Den Ordner `fertig/` auf das Gerät kopieren, und zwar so:

       applications/<Name>.app        die Startskripte (deutsche und englische Namen)
       applications/eigene/<name>     die Programme
       applications/icons/*.bmp       die Symbole
       Daten/                         Startdaten (Rezepte, Wortlisten, Kartensätze, Bibelworte)

   Wer Python hat, lässt das `aufs_geraet.py --apply` erledigen; das Skript
   prüft jede Datei nach dem Kopieren über die Prüfsumme und überschreibt
   keine vorhandenen Daten.

2. Die Programme ins Menü eintragen. Die Firmware liest dafür die Datei
   `system/config/desktop/view.json` auf dem Gerät. Ohne Eintrag erscheint
   ein Programm nur mit Platzhaltersymbol und einem `@` vor dem Namen.
   `desktop_eintrag.py --apply` trägt alle Programme in acht Gruppen ein
   (deutsch und englisch), sichert vorher das Original und schreibt die Datei
   neu. Von Hand: Für jedes Programm einen Eintrag nach diesem Muster
   ergänzen, mit absolutem Pfad - ein relativer Pfad wird nicht gefunden:

       "U_Notizen": {
           "path": "/mnt/ext1/applications/Notizen.app",
           "title": "Notizen",
           "icon": { "path": "applications/icons/Notizen.bmp" },
           "focused_icon": { "path": "applications/icons/Notizen_aus.bmp" }
       }

   und den Schlüssel `U_Notizen` in eine Gruppe unter `view.groups` setzen.

3. Gerät sicher entfernen, abstecken. Die Programme stehen unter
   *Anwendungen*.

Die App *Suche* braucht ein Buchverzeichnis `Daten/buchindex.txt` mit je
einer Zeile `Autor<Tab>Titel<Tab>Thema<Tab>Pfad`; `buchindex.py` erzeugt es
aus einem Bücherordner.

## Selbst bauen

Gebraucht wird das PocketBook-SDK für die Firmware 6 (`SDK-B300-6.8`),
unter Linux oder in WSL. Übersetzt wird mit dem clang aus dem SDK und den
Flags aus dessen `config.cmake`; wichtig darunter `-fsigned-char`, denn auf
ARM ist `char` sonst vorzeichenlos.

    # einmalig
    wget https://github.com/pocketbook/SDK_6.3.0/releases/download/6.8/SDK-B300-6.8.7z
    7z x SDK-B300-6.8.7z -o$HOME/pb/sdk68
    # der clang des SDK braucht libtinfo.so.5; auf neuen Ubuntu aus dem Archiv:
    wget http://archive.ubuntu.com/ubuntu/pool/universe/n/ncurses/libtinfo5_6.3-2ubuntu0.3_amd64.deb
    sudo dpkg -i libtinfo5_*.deb

    # bauen
    bash bauen.sh                 # Programme und Startskripte nach fertig/
    python symbole.py             # Symbole (braucht Pillow)
    python daten_bauen.py         # Startdaten
    python glaube_daten.py        # Bibelworte und Gebete für Glaube

Jedes Programm ist ein Ordner mit einer C-Datei. Gemeinsames liegt in
`gemeinsam/`: Listen und Textdateien (`daten.c`), die Oberfläche mit
Listen, Knöpfen, Formularen und Auswahlseiten (`ui.c`), die Sprachtabelle
(`sprache.c`).

### Warum Startskripte?

Die `.app` im Ordner `applications` ist ein Shell-Skript, nicht das
Programm selbst. Es ruft das Programm auf und schreibt Start, Ende,
Rückgabewert und jede Meldung nach `Daten/programm.log`. Auf einem Gerät
ohne Terminal ist das die einzige Möglichkeit zu sehen, woran es hakt.

### Zwei Ausgaben je Programm

Beschriftungen stehen im Quelltext auf Deutsch und laufen durch `T()`.
Jedes Programm bringt eine Tabelle `SPRACHE[][2]` mit den englischen
Fassungen mit; Gemeinsames steht in `sprache.c`. Das Startskript setzt
`APP_SPRACHE=de` oder `en`; ohne die Variable entscheidet die Gerätesprache.
Eine dritte Sprache wäre eine dritte Spalte.

## Dateiformate

Alles liegt in `/mnt/ext1/Daten` (am Rechner: `Daten/`), UTF-8, eine Zeile je
Eintrag, Felder durch Tabulator getrennt. Beispiele:

    notizen.txt        Zeitpunkt  Kategorie  Text  [Geändert]
    aufgaben.txt       Text  Fällig  Wichtig  Wiederholung  Erledigt
    vorrat.txt         Ware  Menge  Einheit  Haltbar-bis  Ort
    rezepte.txt        Name  Zutaten (mit Komma)  Zubereitung  Personen
    medikamente.txt    Name  Dosis  Zeiten  Bestand  Verbrauch-je-Tag
    karten/<Satz>.txt  Frage  Antwort
    glaube/bibel_de.txt   Kategorie  Thema  Stelle  Text   (bibel_en.txt ebenso)
    glaube/gebete_de.txt  Gruppe  Titel  Text (\n als Umbruch)

Geschrieben wird immer erst in eine Nebendatei, die anschließend umbenannt
wird: Ein Abbruch mitten im Schreiben zerstört nichts.

## Bibeltexte

Die deutschen Bibelworte in *Glaube* sind wörtlich der Luther-Übersetzung
von 1912 entnommen (gemeinfrei), die englischen der King James Version
(Project Gutenberg Nr. 10). Die Auswahl der Stellen und ihre Zuordnung zu
Anliegen ist eigene Arbeit; jede Stelle wurde von Hand durchgesehen.
Psalmverse zählen nach der deutschen Zählung; die englische Stellenangabe ist
entsprechend umgerechnet.

Die Texte liegen als einfache Dateien unter `Daten/glaube/` und lassen sich
austauschen: Wer eine andere Übersetzung besitzt, erzeugt daraus eine neue
`bibel_de.txt` und trägt ihren Namen in `quelle_de.txt` ein; *Glaube* zeigt
diesen Namen unter jedem Bibelwort. Für die Rechte an selbst geladenen Texten
ist man selbst verantwortlich. Zu einem Titel kann es mehrere Gebete geben;
*Glaube* öffnet dann zufällig eines davon, der Knopf *Anderes* blättert weiter.

## Lizenz

MIT, siehe [LICENSE](LICENSE). Das SDK und InkView gehören PocketBook.

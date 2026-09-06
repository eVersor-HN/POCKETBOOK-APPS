# PocketBook everyday apps

*Deutsche Fassung: [README.de.md](README.de.md)*

Twenty-four small programs for PocketBook e-readers, written in C against
the InkView library of the official SDK. Made for everyday life and for
times without power or network: everything works offline, everything is
stored in plain text files you can open on any computer with any editor.

Every program comes in a **German and an English edition** (for example
`Kontakte.app` and `Contacts.app`). Both start the same binary; the launcher
script sets the language. The device menu shows German groups first, then
English groups, each followed by a *Help* entry.

Developed and tested on the PocketBook Verse Pro (PB634, 1072 × 1448 pixels,
firmware 6.8). The layout depends only on the screen height and should fit
other models of the same firmware generation.

## Disclaimer

**Please read this before using the apps. The same notices are the first
entries of the Help app on the device.**

* These programs are a private aid. They do not replace a doctor, a
  pharmacist, emergency services or official information.
* All content was compiled with care but may contain errors or be out of
  date. Use is at your own risk. Liability for damage arising from use or
  from incorrect information is excluded to the extent permitted by law.
* **Medical:** *Medicines*, *Beat* (CPR tempo), *Emergency card* and any
  health entries are memory aids, not medical advice. You enter dose, times
  and stock yourself; the apps only calculate with them. They cannot judge
  interactions, allergies or conditions. The CPR beat sets a tempo; it does
  not replace first-aid training. In an emergency call the emergency number
  (112 in Europe, 911 in North America) before anything else.
* **Data:** everything you enter is stored unencrypted as plain text in the
  `Daten` folder on the device. Anyone holding the device can read it. Do
  not enter anything that could cause harm in the wrong hands, and back up
  the folder now and then.
* **Sources:** Bible words in German follow the Luther translation of 1912,
  in English the King James Version (both public domain). Prayers are
  traditional texts, verses from public-domain hymns, or written for this
  app. Sun and moon times, unit conversions and garden dates are
  approximations.
* The programs are released under the MIT licence (see [LICENSE](LICENSE)).
  The SDK and InkView belong to PocketBook. This project is not affiliated
  with PocketBook.

## The programs

**Everyday**

| Program (DE / EN) | What it does |
|---|---|
| Suche / Search | Searches a book index by author, title or keyword and opens the hit directly |
| Kontakte / Contacts | Address book with name, phone, e-mail, note |
| Einkauf / Shopping | Shopping list with checkboxes and forty common items to tap |
| Notizen / Notes | Notes with date and time, in your own categories |
| Kalender / Calendar | Month view, day view, yearly entries, preview of the next sixty days |
| Aufgaben / Tasks | To-do list with due date, priority and repetition |
| Timer | Three kitchen timers and a stopwatch |
| Umrechner / Converter | Length, weight, cooking measures, temperature, area, speed, consumption, time, energy, pressure |
| Haushaltsbuch / Budget | Expenses and income by category, monthly overview |
| Glaube / Faith | 592 Bible words for 65 concerns, a word for the day, 81 prayers |
| Hilfe / Help | Notices and disclaimer, then what every program does and how to use it |

**Preparedness**

| Program (DE / EN) | What it does |
|---|---|
| Vorrat / Pantry | Stock keeping by best-before date |
| Rezepte / Recipes | Recipe box; shows what can be cooked from stock, puts missing items on the shopping list |
| Medikamente / Medicines | Intake plan with checkboxes, stock and range |
| Notfallkarte / Emergency card | Blood group, allergies, medicines, emergency contacts on one screen; emergency numbers |
| Prüfplan / Check plan | Equipment with check intervals: what is due comes first |
| Logbuch / Logbook | Daily log with weather, temperature, events |
| Takt / CPR beat | Tempo for chest compressions |
| Sonne und Mond / Sun and moon | Sunrise, sunset, twilight, day length, moon phase from coordinates |
| Gartenkalender / Garden calendar | Sowing, planting, harvest per month for thirty crops; own beds |

**Learning and games**

| Program (DE / EN) | What it does |
|---|---|
| Karteikarten / Flashcards | Spaced repetition; card sets are text files |
| Morse | Translator, flasher across the whole screen, trainer, table |
| Wörter raten / Word games | Hangman and anagram |
| Spieleabend / Game night | Dice set from d4 to d100 shown as pictures, coin, score keeper |

## Operation

Every view has **Back** at the bottom left: one level up, at the top level
out to the app page. Paging is done at the bottom right with `<` and `>` or
with the device's page buttons. New entries ask for their fields one after
the other; the grey hint in the empty field says what belongs there and what
an empty field means. Button labels never wrap: if a label does not fit, the
whole footer uses a smaller font.

## Installation

Requirement: a PocketBook with firmware generation 6, connected by USB.

1. Copy the `fertig/` folder to the device like this:

       applications/<Name>.app        launcher scripts (German and English names)
       applications/eigene/<name>     the programs
       applications/icons/*.bmp       the icons
       Daten/                         starting data (recipes, word lists, card sets, Bible words)

   With Python, `aufs_geraet.py --apply` does it and verifies every file by
   checksum afterwards without overwriting existing data.

2. Register the programs in the menu. The firmware reads
   `system/config/desktop/view.json` on the device. Without an entry a
   program only shows a placeholder icon and an `@` before its name.
   `desktop_eintrag.py --apply` registers all programs in eight groups
   (German and English), backs up the original and rewrites the file. By
   hand: add an entry per program like this, with an absolute path (a
   relative path is not found):

       "U_Notes": {
           "path": "/mnt/ext1/applications/Notes.app",
           "title": "Notes",
           "icon": { "path": "applications/icons/Notizen.bmp" },
           "focused_icon": { "path": "applications/icons/Notizen_aus.bmp" }
       }

   and put the key `U_Notes` into a group under `view.groups`.

3. Safely remove the device and unplug it. The programs appear under
   *Applications*.

*Search* needs a book index `Daten/buchindex.txt` with one line per book:
`Author<Tab>Title<Tab>Topic<Tab>Path`; `buchindex.py` creates it from a
folder of books.

## Building

You need the PocketBook SDK for firmware 6 (`SDK-B300-6.8`) on Linux or in
WSL. Compilation uses the clang from the SDK and the flags from its
`config.cmake`; `-fsigned-char` matters, because `char` is unsigned on ARM
otherwise.

    # once
    wget https://github.com/pocketbook/SDK_6.3.0/releases/download/6.8/SDK-B300-6.8.7z
    7z x SDK-B300-6.8.7z -o$HOME/pb/sdk68
    # the SDK's clang needs libtinfo.so.5; on recent Ubuntu from the archive:
    wget http://archive.ubuntu.com/ubuntu/pool/universe/n/ncurses/libtinfo5_6.3-2ubuntu0.3_amd64.deb
    sudo dpkg -i libtinfo5_*.deb

    # build
    bash bauen.sh                 # programs and launcher scripts into fertig/
    python symbole.py             # icons (needs Pillow)
    python daten_bauen.py         # starting data
    python glaube_daten.py        # Bible words and prayers for Faith

Every program is a folder with one C file. Shared code lives in
`gemeinsam/`: lists and text files (`daten.c`), the user interface with
lists, buttons, forms and selection pages (`ui.c`), the language table
(`sprache.c`).

### Why launcher scripts?

The `.app` in `applications` is a shell script, not the program itself. It
calls the program and writes start, end, return value and every message to
`Daten/programm.log`. On a device without a terminal this is the only way to
see what went wrong.

### Two editions per program

Labels are written in German in the source and pass through `T()`. Each
program carries a table `SPRACHE[][2]` with the English versions; shared
words are in `sprache.c`. The launcher script sets `APP_SPRACHE=de` or `en`;
without the variable the device language decides. A third language would be
a third column.

## File formats

Everything lives in `/mnt/ext1/Daten` (on the computer: `Daten/`), UTF-8,
one line per entry, fields separated by tabs. Examples:

    notizen.txt        Timestamp  Category  Text  [Changed]
    aufgaben.txt       Text  Due  Priority  Repeat  Done
    vorrat.txt         Item  Amount  Unit  Best-before  Place
    rezepte.txt        Name  Ingredients (comma separated)  Preparation  Servings
    medikamente.txt    Name  Dose  Times  Stock  Doses-per-day
    karten/<Set>.txt   Question  Answer
    glaube/bibel_de.txt   Category  Topic  Reference  Text   (bibel_en.txt likewise)
    glaube/gebete_de.txt  Group  Title  Text (\n as line break)

Files are always written to a temporary file first and then renamed: an
interruption while writing destroys nothing.

## Bible texts

The German Bible words in *Faith* are taken word for word from the Luther
translation of 1912 (public domain), the English ones from the King James
Version (Project Gutenberg #10). The selection of passages and their
assignment to concerns is our own; every passage was checked by hand. Psalm
verse numbers follow the German counting; the English reference is converted
accordingly.

The texts live in plain files under `Daten/glaube/` and can be replaced: if
you own another translation, regenerate `bibel_de.txt` from it and put its
name into `quelle_de.txt`; *Faith* shows that name under every Bible word.
You are responsible for the rights of any text you load yourself. Several
prayers can share one title; *Faith* then opens one of them at random and
the *Another* button cycles through the rest.

## Licence

MIT, see [LICENSE](LICENSE). The SDK and InkView belong to PocketBook.

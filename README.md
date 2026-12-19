# POCKETBOOK-APPS

Apps for PocketBook e-readers (InkView). 24 programs in German and English: tasks, recipes, emergency card, medicines, sun and moon, games. Offline, no account, no telemetry. MIT.

Version 1.0.0 · PocketBook (firmware 6) · MIT · active

## Download

https://github.com/eVersor-HN/POCKETBOOK-APPS/releases/latest/download/POCKETBOOK-APPS-1.0.0-en.zip

German edition: `POCKETBOOK-APPS-1.0.0-de.zip`. Optional Python scripts: `POCKETBOOK-APPS-1.0.0-scripts.zip`.

1. Connect the reader by USB.
2. Copy the contents of the zip into the `applications` folder on the device.
3. Optional, with Python: `python skripte/menue_eintragen.py --apply` registers the programs in the menu with names and icons.
4. Eject the device. The programs appear under Applications.

## Verify

```
POCKETBOOK-APPS-1.0.0-en.zip
8c19d281e6c3ee3bc227e6062a7697aa8ac9ca08d3842fb5bedf4e517bbe09fc
```

```
Windows: Get-FileHash .\POCKETBOOK-APPS-1.0.0-en.zip -Algorithm SHA256
Linux:   sha256sum POCKETBOOK-APPS-1.0.0-en.zip
macOS:   shasum -a 256 POCKETBOOK-APPS-1.0.0-en.zip
```

The hash must match. Reference: release notes and SHA256SUMS.txt.

## Features

### Everyday
- Search: book index by author, title or keyword; opens the hit directly.
- Contacts: name, phone, e-mail, note.
- Shopping: list with checkboxes and 40 common items to tap.
- Notes: date and time, own categories.
- Calendar: month view, day view, yearly entries, preview of the next 60 days.
- Tasks: due date, priority, repetition.
- Timer: three kitchen timers and a stopwatch.
- Converter: length, weight, cooking measures, temperature, area, speed, consumption, time, energy, pressure.
- Budget: expenses and income by category, monthly overview.
- Faith: 592 Bible words for 65 concerns, a word for the day, 81 prayers.
- Help: notices and disclaimer, then usage of every program.

### Preparedness
- Pantry: stock by best-before date.
- Recipes: shows what can be cooked from stock; puts missing items on the shopping list.
- Medicines: intake plan with checkboxes, stock and range.
- Emergency card: blood group, allergies, medicines, emergency contacts and numbers on one screen.
- Check plan: equipment with check intervals; due items first.
- Logbook: daily log with weather, temperature, events.
- CPR beat: tempo for chest compressions.
- Sun and moon: sunrise, sunset, twilight, day length, moon phase from coordinates.
- Garden calendar: sowing, planting, harvest per month for 30 crops; own beds.

### Learning and games
- Flashcards: spaced repetition; card sets are text files.
- Morse: translator, full-screen flasher, trainer, table.
- Word games: hangman and anagram.
- Game night: dice from d4 to d100 as pictures, coin, score keeper.

### Languages
- Every program exists as a German and an English edition (`Kontakte.app`, `Contacts.app`). Both start the same binary; the launcher script sets the language.

## Requirements

- PocketBook e-reader with firmware generation 6.
- Tested on PocketBook Verse Pro (PB634, 1072 × 1448 pixels). The layout depends only on the screen height.
- USB connection to a computer for installation.
- Python 3 for the optional scripts.

## Privacy

- Network: none.
- Permissions: none beyond the device's file system.
- Storage: plain-text files, UTF-8, unencrypted, in `/mnt/ext1/Daten` on the device. Launcher scripts log start, end and messages to `Daten/programm.log`.

## Limitations

- Data is stored unencrypted. Anyone holding the device can read it.
- Medicines, CPR beat and Emergency card are memory aids, not medical advice. See DISCLAIMER.md.
- Sun and moon times, unit conversions and garden dates are approximations.
- Without a menu entry a program shows a placeholder icon and an `@` before its name.
- Search needs a book index `Daten/buchindex.txt`; `buchindex.py` creates it from a folder of books.
- Tested on one model only (PB634).

## Operation

- Every view has Back at the bottom left: one level up, at the top level out to the app page.
- Paging at the bottom right with `<` and `>` or with the device's page buttons.
- New entries ask for their fields one after the other; the grey hint in the empty field names the content and the meaning of an empty field.
- Button labels never wrap. If a label does not fit, the whole footer uses a smaller font.

## Menu registration

The firmware reads `system/config/desktop/view.json` on the device. `desktop_eintrag.py --apply` registers all programs in eight groups (German and English), backs up the original and rewrites the file. Manual entry per program, with an absolute path:

```
"U_Notes": {
    "path": "/mnt/ext1/applications/Notes.app",
    "title": "Notes",
    "icon": { "path": "applications/icons/Notizen.bmp" },
    "focused_icon": { "path": "applications/icons/Notizen_aus.bmp" }
}
```

Then add the key `U_Notes` to a group under `view.groups`.

## File formats

UTF-8, one line per entry, fields separated by tabs. Writes go to a temporary file first and are then renamed.

```
notizen.txt           Timestamp  Category  Text  [Changed]
aufgaben.txt          Text  Due  Priority  Repeat  Done
vorrat.txt            Item  Amount  Unit  Best-before  Place
rezepte.txt           Name  Ingredients (comma separated)  Preparation  Servings
medikamente.txt       Name  Dose  Times  Stock  Doses-per-day
karten/<Set>.txt      Question  Answer
buchindex.txt         Author  Title  Topic  Path
glaube/bibel_de.txt   Category  Topic  Reference  Text   (bibel_en.txt likewise)
glaube/gebete_de.txt  Group  Title  Text (\n as line break)
```

## Bible texts

- German: Luther translation of 1912 (public domain). English: King James Version, Project Gutenberg #10 (public domain).
- Selection of passages and assignment to concerns are part of this project; every passage was checked by hand.
- Psalm verse numbers follow the German counting; the English reference is converted.
- Texts live in `Daten/glaube/` and can be replaced. The name in `quelle_de.txt` is shown under every Bible word. Rights for self-loaded texts lie with the user.
- Prayers with the same title: Faith opens one at random; Another cycles through the rest.

## Build

PocketBook SDK for firmware 6 (`SDK-B300-6.8`) on Linux or WSL. Compiler: clang from the SDK with the flags from its `config.cmake`; `-fsigned-char` is required because `char` is unsigned on ARM.

```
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
python paketieren.py 1.0.0    # release zips into paket/
```

`aufs_geraet.py --apply` copies `fertig/` to a connected device and verifies every file by checksum without overwriting existing data.

## Architecture

- One folder per program with one C file.
- `gemeinsam/daten.c`: lists and text files.
- `gemeinsam/ui.c`: lists, buttons, forms, selection pages.
- `gemeinsam/sprache.c`: shared language table. Each program carries `SPRACHE[][2]` with English labels; source labels are German and pass through `T()`. `APP_SPRACHE=de|en` selects the language, otherwise the device language decides.
- The `.app` in `applications` is a shell script that starts the program and logs to `Daten/programm.log`.
- `_nachbau/`: InkView stand-in for test runs on a PC.
- `_bibelwerkzeug/`: tool chain for the Bible texts (see `LIESMICH.md`).

## License

MIT. See LICENSE. Third-party components: THIRD_PARTY_NOTICES.md.

Support: Ko-fi ko-fi.com/eversorhn · PayPal paypal.me/FAMarco · Bitcoin bc1qv92c3eyeqvhgfnez7spfd7v2aytkhpshsl65yv

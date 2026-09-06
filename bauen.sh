#!/bin/bash
# Baut die PocketBook-Apps mit dem offiziellen SDK B300-6.8.
#
# Aufruf aus Windows heraus:
#   wsl -e bash -c "bash '/mnt/c/ebook download/skripte/apps/bauen.sh'"
#
# Uebersetzt wird mit dem clang aus dem SDK und genau den Flags aus dessen
# config.cmake - nicht mit dem ebenfalls beiliegenden gcc und dessen
# Voreinstellungen. Wichtig darunter: -fsigned-char, denn auf ARM ist char
# sonst vorzeichenlos.
#
# Ergebnis in skripte/apps/fertig/:
#   eigene/<name>     die eigentlichen Programme
#   <Name>.app        Startskripte, wie KOReader es macht: Sie rufen das
#                     Programm auf und schreiben Start, Ende und alle
#                     Fehlermeldungen nach Daten/programm.log. So laesst
#                     sich am Rechner nachlesen, woran es lag.
#                     Jedes Programm gibt es zweimal: Kontakte.app (deutsch)
#                     und Contacts.app (englisch). Beide starten dieselbe
#                     Programmdatei; das Skript setzt APP_SPRACHE=de bzw. en.
#
# Hinweis: Der Pfad enthaelt ein Leerzeichen ("ebook download"). Deshalb steht
# hier alles in Feldern (Arrays) und in Anfuehrungszeichen.
set -u

SDK="${PBSDK:-$HOME/pb/sdk68/SDK-B300-6.8}/usr"
SYSROOT="$SDK/arm-obreey-linux-gnueabi/sysroot"
CC="$SDK/bin/arm-obreey-linux-gnueabi-clang"
HIER="$(cd "$(dirname "$0")" && pwd)"
ZIEL="$HIER/fertig"

if [ ! -x "$CC" ]; then
    echo "Der Uebersetzer fehlt: $CC"
    echo "SDK holen: https://github.com/pocketbook/SDK_6.3.0/releases/download/6.8/SDK-B300-6.8.7z"
    exit 1
fi

# Der clang aus dem SDK braucht libtinfo.so.5; neuere Ubuntu haben nur .so.6,
# und ein Symlink reicht nicht (andere Symbolversionen). Paket aus dem Archiv:
if ! ldconfig -p | grep -q libtinfo.so.5; then
    echo "libtinfo5 fehlt. Holen mit:"
    echo "  wget http://archive.ubuntu.com/ubuntu/pool/universe/n/ncurses/libtinfo5_6.3-2ubuntu0.3_amd64.deb && dpkg -i libtinfo5_*.deb"
    exit 1
fi

# Flags aus config.cmake des SDK (CMAKE_C_FLAGS_RELEASE)
CFLAGS=(-mcpu=cortex-a8 -march=armv7-a -mfpu=neon -mfloat-abi=softfp
        -DNDEBUG -fsigned-char -fomit-frame-pointer -fPIC -Wall -O2 -Wno-format-y2k
        -Wno-unused-parameter
        -I"$SYSROOT/usr/local/include"
        -I"$HIER/gemeinsam")
LDFLAGS=(-L"$SYSROOT/usr/local/lib" -linkview -lm -s)
GEMEINSAM=("$HIER/gemeinsam/daten.c" "$HIER/gemeinsam/ui.c" "$HIER/gemeinsam/sprache.c")


# Englischer Name jedes Programms (fuer das zweite Startskript)
englisch() {
    case "$1" in
        aufgaben) echo Tasks;;        einkauf) echo Shopping;;     garten) echo Garden;;
        glaube) echo Faith;;          haushalt) echo Budget;;      hilfe) echo Help;;
        kalender) echo Calendar;;     karten) echo Flashcards;;    kontakte) echo Contacts;;
        logbuch) echo Logbook;;       medikamente) echo Medicines;; morse) echo MorseCode;;
        notfall) echo Emergency;;     notizen) echo Notes;;        pruefplan) echo Checkplan;;
        rezepte) echo Recipes;;       sonne) echo Sun;;            spiele) echo Games;;
        suche) echo Search;;          takt) echo Beat;;            timer) echo Timers;;
        umrechner) echo Converter;;   vorrat) echo Pantry;;        woerter) echo Words;;
        *) echo "$1";;
    esac
}

# Startskript schreiben: $1 Dateiname ohne .app, $2 Programm, $3 Sprache (de/en).
# Zeilenenden muessen LF sein, sonst versteht die Busybox-Shell auf dem
# Geraet schon die erste Zeile nicht.
startskript() {
    printf '%s\n' \
        '#!/bin/sh' \
        "# Startet $2 ($3) und protokolliert nach Daten/programm.log." \
        'P=/mnt/ext1/applications/eigene' \
        'L=/mnt/ext1/Daten/programm.log' \
        'mkdir -p /mnt/ext1/Daten' \
        '[ -f "$P/daten_einrichten.sh" ] && sh "$P/daten_einrichten.sh"' \
        "export APP_SPRACHE=$3" \
        "echo \"\$(date '+%Y-%m-%d %H:%M')  start $2 $3\" >> \"\$L\"" \
        "\"\$P/$2\" \"\$@\" >> \"\$L\" 2>&1" \
        'RC=$?' \
        "echo \"\$(date '+%Y-%m-%d %H:%M')  ende $2, Rueckgabe \$RC\" >> \"\$L\"" \
        'exit $RC' \
        > "$ZIEL/$1.app"
}

mkdir -p "$ZIEL/eigene"

# Startdaten (Rezepte, Kartensaetze, Wortlisten, Bibelworte) wandern mit ins
# Programmpaket nach eigene/daten. Das Startskript ruft daten_einrichten.sh auf,
# das sie beim ersten Start nach /mnt/ext1/Daten legt. So genuegt es, den
# Inhalt des Pakets in den Ordner applications zu schieben.
rm -rf "$ZIEL/eigene/daten"
cp -r "$HIER/daten" "$ZIEL/eigene/daten"
printf '%s\n' \
    '#!/bin/sh' \
    '# Versorgt /mnt/ext1/Daten mit den Startdaten aus applications/eigene/daten.' \
    '# Mitgelieferte Inhalte (Bibelworte, Gebete, Wortlisten) werden erneuert, wenn' \
    '# sie sich unterscheiden; alles andere (Rezepte, Kartensaetze) nur angelegt,' \
    '# wenn es fehlt, denn das darf der Nutzer geaendert haben.' \
    'Q=/mnt/ext1/applications/eigene/daten' \
    'D=/mnt/ext1/Daten' \
    'mkdir -p "$D"' \
    '[ -d "$Q" ] || exit 0' \
    'cd "$Q" || exit 0' \
    'find . -type f | while read f; do' \
    '  f="${f#./}"' \
    '  case "$f" in' \
    '    glaube/*|woerter_*) mkdir -p "$D/$(dirname "$f")"; cmp -s "$Q/$f" "$D/$f" || cp -f "$Q/$f" "$D/$f" ;;' \
    '    *) [ -e "$D/$f" ] || { mkdir -p "$D/$(dirname "$f")"; cp "$Q/$f" "$D/$f"; } ;;' \
    '  esac' \
    'done' \
    'exit 0' \
    > "$ZIEL/eigene/daten_einrichten.sh"

fehler=0
gebaut=0

for verzeichnis in "$HIER"/*/; do
    name="$(basename "$verzeichnis")"
    case "$name" in gemeinsam|fertig|_*|__*) continue;; esac

    quellen=()
    for q in "$verzeichnis"*.c; do [ -e "$q" ] && quellen+=("$q"); done
    [ ${#quellen[@]} -eq 0 ] && continue

    # Der erste Buchstabe gross, das sieht im Menue des Geraets besser aus
    App="$(echo "${name:0:1}" | tr '[:lower:]' '[:upper:]')${name:1}"
    printf '%-24s' "$name"
    if "$CC" "${CFLAGS[@]}" "${quellen[@]}" "${GEMEINSAM[@]}" -o "$ZIEL/eigene/$name" "${LDFLAGS[@]}" 2> "$ZIEL/$name.log"; then
        groesse=$(stat -c%s "$ZIEL/eigene/$name")
        warnungen=$(grep -c 'warning:' "$ZIEL/$name.log")
        echo "fertig, $((groesse/1024)) KB, $warnungen Warnungen"
        [ "$warnungen" -gt 0 ] && grep 'warning:' "$ZIEL/$name.log" | head -4 | sed 's/^/    /'
        rm -f "$ZIEL/$name.log"
        gebaut=$((gebaut+1))

        # Zwei Startskripte: deutsch unter dem deutschen, englisch unter dem englischen Namen
        startskript "$App" "$name" de
        en="$(englisch "$name")"
        startskript "$en" "$name" en
    else
        echo "FEHLER:"
        head -14 "$ZIEL/$name.log" | sed 's/^/    /'
        fehler=$((fehler+1))
    fi
done

# Aus frueheren Bauten: Die Hilfe gab es je Gruppe dreimal; jetzt nur noch einmal.
rm -f "$ZIEL"/Hilfe_*.app

# Alte Binaer-.app aus frueheren Bauten, die jetzt Skripte sind, nicht liegen lassen
for alt in "$ZIEL"/*.app; do
    [ -e "$alt" ] || continue
    n="$(basename "$alt" .app)"
    k="$(echo "${n:0:1}" | tr '[:upper:]' '[:lower:]')${n:1}"
    gefunden=0
    for prog in "$ZIEL"/eigene/*; do
        pn="$(basename "$prog")"
        [ "$k" = "$pn" ] && gefunden=1
        [ "$n" = "$(englisch "$pn")" ] && gefunden=1
    done
    [ $gefunden -eq 1 ] || { echo "verwaist, entfernt: $(basename "$alt")"; rm -f "$alt"; }
done

echo
if [ $fehler -eq 0 ]; then
    echo "$gebaut App(s) gebaut, sie liegen in: $ZIEL"
else
    echo "$gebaut gebaut, $fehler mit Fehlern."
    exit 1
fi

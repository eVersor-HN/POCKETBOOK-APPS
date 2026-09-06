#!/bin/bash
# Uebersetzt die Apps fuer den PC gegen den InkView-Nachbau (siehe inkview_nachbau.c).
#
#   wsl -e bash -c "bash '/mnt/c/ebook download/skripte/apps/_nachbau/nachbau.sh'"
#
# Ergebnis: _nachbau/bin/<name>, lauffaehig unter Linux/WSL. Gebraucht werden
# gcc, libfreetype-dev und der Header inkview.h aus dem SDK (nur der Header).
set -u
SDK="${PBSDK:-$HOME/pb/sdk68/SDK-B300-6.8}/usr"
INK="$SDK/arm-obreey-linux-gnueabi/sysroot/usr/local/include"
HIER="$(cd "$(dirname "$0")" && pwd)"
APPS="$(dirname "$HIER")"
DATEN="$HIER/daten"                       # Datenordner des Nachbaus (Kopie der Startdaten)
mkdir -p "$HIER/bin"

CFLAGS=(-O1 -g -Wall -Wno-unused-parameter -Wno-unused-function -fsigned-char
        -I"$INK" -I"$APPS/gemeinsam" $(pkg-config --cflags freetype2)
        -DDATEN_ORDNER="\"$DATEN\"")
LIBS=($(pkg-config --libs freetype2) -lm)
GEMEINSAM=("$APPS/gemeinsam/daten.c" "$APPS/gemeinsam/ui.c" "$APPS/gemeinsam/sprache.c" "$HIER/inkview_nachbau.c")

fehler=0
for verzeichnis in "$APPS"/*/; do
    name="$(basename "$verzeichnis")"
    case "$name" in gemeinsam|fertig|paket|daten|_*|__*) continue;; esac
    quellen=()
    for q in "$verzeichnis"*.c; do [ -e "$q" ] && quellen+=("$q"); done
    [ ${#quellen[@]} -eq 0 ] && continue
    if [ -n "${1:-}" ] && [ "$1" != "$name" ]; then continue; fi
    printf '%-14s' "$name"
    if gcc "${CFLAGS[@]}" "${quellen[@]}" "${GEMEINSAM[@]}" -o "$HIER/bin/$name" "${LIBS[@]}" 2> "$HIER/bin/$name.log"; then
        w=$(grep -c 'warning:' "$HIER/bin/$name.log"); echo "ok, $w Warnungen"
        [ "$w" -gt 0 ] && grep 'warning:' "$HIER/bin/$name.log" | head -3 | sed 's/^/    /'
        rm -f "$HIER/bin/$name.log"
    else
        echo FEHLER; head -12 "$HIER/bin/$name.log" | sed 's/^/    /'; fehler=$((fehler+1))
    fi
done
[ $fehler -eq 0 ] && echo "alle uebersetzt: $HIER/bin" || { echo "$fehler Fehler"; exit 1; }

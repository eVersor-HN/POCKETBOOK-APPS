# -*- coding: utf-8 -*-
"""Baut das Buchverzeichnis fuer die Such-App.

Gelesen wird der fertige Geraeteordner, geschrieben wird eine Textdatei mit je
einer Zeile pro Buch: Autor, Titel, Thema, Pfad, getrennt durch Tabulatoren.
Die Datei kommt auf das Geraet nach Daten/buchindex.txt.

Autor und Titel stammen aus dem Dateinamen, nicht aus den Metadaten: Die Namen
im Geraeteordner sind sauber gepflegt, die eingebetteten Metadaten oft nicht.

    python buchindex.py [QUELLE] [ZIEL]
"""
import os, re, sys

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

QUELLE = r"C:\ebook download\geraet"
ZIEL = r"C:\ebook download\geraet\_Daten\buchindex.txt"
EXT = (".epub", ".pdf", ".txt", ".fb2", ".mobi", ".djvu")


def zerlegen(stem):
    """Aus »Nachname, Vorname - Reihe 03 - Titel (Jahr)« Autor und Titel machen."""
    jahr = ""
    m = re.search(r"\s*\((1[5-9]\d\d|20[0-2]\d)\)\s*$", stem)
    if m:
        jahr = m.group(1)
        stem = stem[:m.start()]
    stem = re.sub(r"\s*\(\d+\)$", "", stem).strip()
    teile = [t.strip() for t in stem.split(" - ")]
    if len(teile) >= 2 and len(teile[0]) <= 60 and ("," in teile[0] or teile[0].count(" ") <= 3):
        autor = teile[0]
        titel = " - ".join(teile[1:])
    else:
        autor = ""
        titel = stem
    if jahr:
        titel = f"{titel} ({jahr})"
    return autor, titel


def main():
    quelle = sys.argv[1] if len(sys.argv) > 1 else QUELLE
    ziel = sys.argv[2] if len(sys.argv) > 2 else ZIEL
    zeilen = []
    for dp, dn, fn in os.walk(quelle):
        for f in sorted(fn):
            if f.startswith("_") or not f.lower().endswith(EXT):
                continue
            rel = os.path.relpath(os.path.join(dp, f), quelle)
            teile = rel.split(os.sep)
            if len(teile) == 1:
                # Datei liegt unmittelbar im Wurzelverzeichnis, hat also kein Thema
                thema = "Wurzelverzeichnis"
            else:
                thema = teile[0]
                unter = os.sep.join(teile[1:-1])
                if unter:
                    thema = f"{thema} / {unter.replace(os.sep, ' / ')}"
            autor, titel = zerlegen(os.path.splitext(f)[0])
            # Auf dem Geraet liegt der Bestand unter Bibliothek/
            pfad = "Bibliothek/" + rel.replace("\\", "/")
            zeilen.append(f"{autor}\t{titel}\t{thema}\t{pfad}")

    os.makedirs(os.path.dirname(ziel), exist_ok=True)
    with open(ziel, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(zeilen) + "\n")
    mit_autor = sum(1 for z in zeilen if z.split("\t")[0])
    print(f"{len(zeilen)} Buecher im Verzeichnis, davon {mit_autor} mit Autorenangabe")
    print(f"{os.path.getsize(ziel)/1024:.0f} KB geschrieben: {ziel}")
    print()
    print("Beispiele:")
    for z in zeilen[:3] + zeilen[len(zeilen)//2:len(zeilen)//2+2]:
        a, t, th, p = z.split("\t")
        print(f"   {a[:26]:28} | {t[:34]:36} | {th[:30]}")


if __name__ == "__main__":
    main()

# -*- coding: utf-8 -*-
"""Schnuert die Pakete zum Weitergeben, nach dem Bauen (bauen.sh, symbole.py,
daten_bauen.py, glaube_daten.py):

    paket/POCKETBOOK-APPS-X.Y.Z-de.zip       deutsche Ausgabe
    paket/POCKETBOOK-APPS-X.Y.Z-en.zip       englische Ausgabe
    paket/skripte/                   menue_eintragen.py und geraet_optimieren.py
    paket/POCKETBOOK-APPS-X.Y.Z-scripts.zip  dieselben Skripte mit LIESMICH und README

Der Inhalt einer Zip wird auf dem Geraet in den Ordner applications geschoben:

    applications/<Name>.app          Startskripte der jeweiligen Sprache
    applications/eigene/             Programme, Startdaten, daten_einrichten.sh
    applications/icons/              Symbole

Die Startdaten (Bibelworte, Rezepte, Kartensaetze, Wortlisten) legt das
Startskript beim ersten Start selbst nach Daten/. Die Skripte tragen die
Programme ins Menue ein und optimieren das Geraet; sie brauchen Python.

    python paketieren.py X.Y.Z
"""
import os, sys, zipfile, shutil, time

sys.stdout.reconfigure(encoding="utf-8", errors="replace")
HIER = os.path.dirname(os.path.abspath(__file__))
FERTIG = os.path.join(HIER, "fertig")
PAKET = os.path.join(HIER, "paket")
sys.path.insert(0, HIER)
from desktop_eintrag import DEUTSCH, ENGLISCH, APPS  # noqa: E402


def zip_bauen(name, starter):
    ziel = os.path.join(PAKET, name)
    with zipfile.ZipFile(ziel, "w", zipfile.ZIP_DEFLATED) as z:
        n = 0
        for s in starter:
            p = os.path.join(FERTIG, s + ".app")
            if not os.path.isfile(p):
                print(f"   FEHLT: {s}.app"); continue
            z.write(p, s + ".app"); n += 1
        for ordner in ("eigene", "icons"):
            wurzel = os.path.join(FERTIG, ordner)
            for dp, _, fn in os.walk(wurzel):
                for f in sorted(fn):
                    p = os.path.join(dp, f)
                    z.write(p, os.path.relpath(p, FERTIG).replace(os.sep, "/")); n += 1
    print(f"{name}: {n} Dateien, {os.path.getsize(ziel) / 1048576:.1f} MB")


def main():
    if len(sys.argv) < 2 or sys.argv[1].count(".") != 2:
        print(__doc__); return 1
    v = sys.argv[1].lstrip("v")
    if not os.path.isdir(os.path.join(FERTIG, "eigene")):
        print("Nichts gebaut. Zuerst bauen.sh."); return 1
    os.makedirs(PAKET, exist_ok=True)
    de = [n for n, _, _, _ in APPS if any(n == d[0] for d in DEUTSCH)]
    en = [n for n, _, _, _ in APPS if n not in de]
    zip_bauen(f"POCKETBOOK-APPS-{v}-de.zip", de)
    zip_bauen(f"POCKETBOOK-APPS-{v}-en.zip", en)
    sk = os.path.join(PAKET, "skripte")
    os.makedirs(sk, exist_ok=True)
    shutil.copy2(os.path.join(HIER, "desktop_eintrag.py"), os.path.join(sk, "menue_eintragen.py"))
    shutil.copy2(os.path.join(HIER, "geraet_optimieren.py"), os.path.join(sk, "geraet_optimieren.py"))
    datum = time.strftime("%Y-%m-%d")
    open(os.path.join(PAKET, "LIESMICH.txt"), "w", encoding="utf-8", newline="\n").write(
        "PocketBook-Alltagsprogramme, Paket vom " + datum + "\n\n"
        "1. Geraet per USB anschliessen.\n"
        f"2. POCKETBOOK-APPS-{v}-de.zip (deutsch) oder POCKETBOOK-APPS-{v}-en.zip (englisch) oder beide\n"
        "   oeffnen und den Inhalt in den Ordner applications auf dem Geraet schieben.\n"
        "3. Mit Python: python skripte/menue_eintragen.py --apply\n"
        "   Das traegt die Programme mit Namen und Symbol ins Menue ein. Ohne diesen\n"
        "   Schritt laufen sie auch, erscheinen aber mit einem @ vor dem Namen.\n"
        "4. Wahlweise: python skripte/geraet_optimieren.py --apply\n"
        "   (Lesestatistik aus, Buecher nur einmal statt dauernd suchen, Vorlesestimme\n"
        "   und fremdsprachige Handbuecher weg; Buecher, Lesestand und Datenbank bleiben\n"
        "   unangetastet). Vorher ohne --apply ansehen, was passieren wuerde.\n"
        "5. Hardware sicher entfernen, abstecken. Die Programme stehen unter Anwendungen.\n\n"
        "Bitte die Hinweise in der Hilfe-App lesen (Haftung, Medizin, Notruf, Daten).\n"
        "Quelltext und Lizenz: siehe README.\n")
    open(os.path.join(PAKET, "README.txt"), "w", encoding="utf-8", newline="\n").write(
        "PocketBook everyday apps, package of " + datum + "\n\n"
        "1. Connect the reader via USB.\n"
        f"2. Open POCKETBOOK-APPS-{v}-en.zip (English) or POCKETBOOK-APPS-{v}-de.zip (German) or both\n"
        "   and drop the contents into the applications folder on the device.\n"
        "3. With Python: python skripte/menue_eintragen.py --apply\n"
        "   This registers the programs in the menu with name and icon. They also run\n"
        "   without this step, but show up with an @ in front of the name.\n"
        "4. Optional: python skripte/geraet_optimieren.py --apply\n"
        "   (reading statistics off, scan for books once instead of continuously,\n"
        "   text-to-speech voice and foreign-language manuals removed; books, reading\n"
        "   positions and the library database stay untouched). Run it without --apply\n"
        "   first to see what it would do.\n"
        "5. Eject the device safely and unplug it. The programs appear under Applications.\n\n"
        "Please read the notices in the Help app (liability, medical, emergency, data).\n"
        "Source code and licence: see README.\n")
    with zipfile.ZipFile(os.path.join(PAKET, f"POCKETBOOK-APPS-{v}-scripts.zip"), "w", zipfile.ZIP_DEFLATED) as z:
        for f in ("LIESMICH.txt", "README.txt"):
            z.write(os.path.join(PAKET, f), f)
        for f in sorted(os.listdir(sk)):
            z.write(os.path.join(sk, f), "skripte/" + f)
    print("Skripte und LIESMICH in", sk, f"und POCKETBOOK-APPS-{v}-scripts.zip")
    return 0


if __name__ == "__main__":
    sys.exit(main())

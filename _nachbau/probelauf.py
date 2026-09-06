# -*- coding: utf-8 -*-
"""Laesst eine App im Nachbau laufen und macht Bildschirmfotos.

    python probelauf.py spiele skripte/spiele.txt          -> bilder/spiele_*.png
    python probelauf.py spiele "tap 500 1400; shot start; end"   Befehle direkt

Vorher einmal bauen:  wsl -e bash -c "bash '/mnt/c/ebook download/skripte/apps/_nachbau/nachbau.sh'"
Die Programme laufen in WSL; die PGM-Fotos werden hier zu PNG gewandelt.
Ausgabe des Programms (TASTATUR, DIALOG, MELDUNG, BILD, FEHLER) wird gezeigt.
"""
import os, sys, subprocess, glob, tempfile

sys.stdout.reconfigure(encoding="utf-8", errors="replace")
HIER = os.path.dirname(os.path.abspath(__file__))
FONTS = r"C:\ebook download\aktuelle firmware\cramfs\fonts"
BILDER = os.path.join(HIER, "bilder")


def wsl_pfad(p):
    p = os.path.abspath(p).replace("\\", "/")
    return "/mnt/" + p[0].lower() + p[2:]


def main():
    if len(sys.argv) < 3:
        print(__doc__); return 2
    app, skript = sys.argv[1], sys.argv[2]
    sprache = "en" if "--en" in sys.argv else "de"
    os.makedirs(BILDER, exist_ok=True)
    if os.path.isfile(skript):
        befehle = open(skript, encoding="utf-8").read()
    else:
        befehle = "\n".join(t.strip() for t in skript.split(";"))
    if "end" not in befehle.split():
        befehle += "\nend\n"
    tmp = os.path.join(HIER, "_lauf.txt")
    open(tmp, "w", encoding="utf-8", newline="\n").write(befehle + "\n")
    for alt in glob.glob(os.path.join(BILDER, f"{app}_*.pgm")):
        os.remove(alt)
    # Programm laeuft mit Praefix app_ fuer die Fotos: shot NAME -> app_NAME
    befehle2 = "\n".join((f"shot {app}_{z[5:]}" if z.startswith("shot ") else z) for z in befehle.split("\n"))
    open(tmp, "w", encoding="utf-8", newline="\n").write(befehle2 + "\n")
    cmd = (f"cd '{wsl_pfad(HIER)}' && NACHBAU_SKRIPT='{wsl_pfad(tmp)}' NACHBAU_AUSGABE='{wsl_pfad(BILDER)}' "
           f"NACHBAU_FONTS='{wsl_pfad(FONTS)}' APP_SPRACHE={sprache} NACHBAU_LANG={sprache} ./bin/{app}")
    r = subprocess.run(["wsl", "-e", "bash", "-c", cmd], capture_output=True, text=True, encoding="utf-8", errors="replace")
    print(r.stdout.strip())
    if r.stderr.strip():
        print("STDERR:", r.stderr.strip())
    from PIL import Image
    n = 0
    for pgm in sorted(glob.glob(os.path.join(BILDER, f"{app}_*.pgm"))):
        png = pgm[:-4] + ".png"
        Image.open(pgm).save(png)
        os.remove(pgm); n += 1
        print("PNG", png)
    return 0 if r.returncode == 0 else 1


if __name__ == "__main__":
    sys.exit(main())

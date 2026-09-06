# -*- coding: utf-8 -*-
"""Apps und Gerätedaten auf das PocketBook kopieren.

Kopiert wird:
    skripte/apps/fertig/*.app        ->  D:\\applications\\         (Startskripte)
    skripte/apps/fertig/eigene/*     ->  D:\\applications\\eigene\\  (die Programme)
    skripte/apps/fertig/icons/*.bmp  ->  D:\\applications\\icons\\
    daten/*                          ->  D:\\Daten\\

Entfernt werden nur Dateien, die dieses Skript frueher selbst dorthin gelegt
hat und die es am Rechner nicht mehr gibt (VERWORFEN).

Danach wird jede Datei ueber die Pruefsumme verglichen. Auf dem Geraet wird
nichts anderes angefasst: keine Umbenennung, keine Loeschung, kein Aufraeumen.
Das ist die Lehre aus dem Werksreset.

    python aufs_geraet.py            -> nur pruefen
    python aufs_geraet.py --apply    -> kopieren (deutsche Ausgabe, englische Startskripte weg)
    python aufs_geraet.py --apply --sprache en|beide
"""
import os, sys, shutil, hashlib

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

HIER = os.path.dirname(os.path.abspath(__file__))
APPS = os.path.join(HIER, "fertig")
DATEN = os.path.join(HIER, "daten")            # Startdaten der Apps
DATEN_EXTRA = r"C:\ebook download\daten"       # Buchindex dieser Bibliothek
ICONS = os.path.join(APPS, "icons")
EIGENE = os.path.join(APPS, "eigene")
ZIEL_APPS = r"D:\applications"
ZIEL_ICONS = r"D:\applications\icons"
ZIEL_EIGENE = r"D:\applications\eigene"
ZIEL_DATEN = r"D:\Daten"
# Frueher aufgespielt, inzwischen verworfen: Das Geraet hat schon einen Rechner
VERWORFEN = [r"D:\applications\Rechner.app", r"D:\applications\icons\Rechner.bmp",
             r"D:\applications\icons\Rechner_aus.bmp", r"D:\applications\eigene\rechner"] + \
            [rf"D:\applications\Hilfe_{g}.app" for g in ("Alltag", "Vorsorge", "Lernen")] + \
            [rf"D:\applications\icons\Hilfe_{g}{a}.bmp" for g in ("Alltag", "Vorsorge", "Lernen") for a in ("", "_aus")] + \
            [r"D:\applications\Timer_en.app", r"D:\applications\Morse_en.app"]   # Zwischenstand vom 2026-09-06 frueh


def md5(p):
    h = hashlib.md5()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def sammeln(ordner, endung=None, tief=False):
    """Dateien als (Name, Pfad); mit tief=True auch aus Unterordnern, der
    Name traegt dann den Unterordner (etwa karten/Erste Hilfe.txt)."""
    aus = []
    if not os.path.isdir(ordner):
        return aus
    for dp, dn, fn in os.walk(ordner):
        for f in sorted(fn):
            p = os.path.join(dp, f)
            if endung is not None and not f.lower().endswith(endung):
                continue
            aus.append((os.path.relpath(p, ordner), p))
        if not tief:
            break
    return aus


def main():
    apply = "--apply" in sys.argv
    if not os.path.isdir("D:\\"):
        print("Laufwerk D: ist nicht da. Geraet anschliessen und noch einmal starten.")
        return 1

    # Sprache: auf dieses Geraet kommt die deutsche Ausgabe; die englischen
    # Startskripte werden entfernt (--sprache en oder beide, wenn gewuenscht)
    sprache = sys.argv[sys.argv.index("--sprache") + 1] if "--sprache" in sys.argv else "de"
    sys.path.insert(0, HIER)
    from desktop_eintrag import DEUTSCH, ENGLISCH
    de_namen = {n for n, _, _ in DEUTSCH}
    en_namen = {n for n, _, _, _ in ENGLISCH}
    erlaubt = {"de": de_namen, "en": en_namen, "beide": de_namen | en_namen}[sprache]
    weg = {"de": en_namen, "en": de_namen, "beide": set()}[sprache]
    apps = [(f, p) for f, p in sammeln(APPS, ".app") if f[:-4] in erlaubt]
    for n in sorted(weg):
        VERWORFEN.append(os.path.join(ZIEL_APPS, n + ".app"))
    icons = sammeln(ICONS, ".bmp")
    eigene = sammeln(EIGENE, tief=True)      # auch eigene/daten und daten_einrichten.sh
    daten = sammeln(DATEN, tief=True) + sammeln(DATEN_EXTRA, tief=True)
    # Private Fassung der Glaube-Texte (Schlachter 2000 aus dem gekauften EPUB,
    # nicht veroeffentlicht) statt der gemeinfreien Luther-Fassung des Pakets;
    # sie ersetzt beide Ablagen: Daten/glaube und applications/eigene/daten/glaube
    privat = os.path.join(HIER, "daten_privat", "glaube")
    if os.path.isdir(privat):
        pv = {f: p for f, p in sammeln(privat, tief=True)}
        daten = [(f, pv.get(f[len("glaube") + 1:], p)) if f.startswith("glaube" + os.sep) else (f, p) for f, p in daten]
        eigene = [(f, pv.get(f[len(os.path.join("daten", "glaube")) + 1:], p))
                  if f.startswith(os.path.join("daten", "glaube") + os.sep) else (f, p) for f, p in eigene]
        print("Glaube-Texte: private Fassung (Schlachter 2000)")
    if not apps:
        print("Keine gebauten Apps gefunden. Zuerst bauen.sh laufen lassen.")
        return 1

    gr = sum(os.path.getsize(p) for _, p in apps + eigene + icons + daten)
    frei = shutil.disk_usage("D:\\").free
    print(f"{len(apps)} Startskripte, {len(eigene)} Programme, {len(icons)} Symbole und "
          f"{len(daten)} Datendateien, "
          f"zusammen {gr/1024**2:.1f} MB")
    print(f"Geraet: {frei/1024**3:.2f} GB frei")
    for f, p in apps:
        print(f"   App    {f[:40]:42} {os.path.getsize(p)//1024:4d} KB")
    for f, p in daten:
        print(f"   Daten  {f[:40]:42} {os.path.getsize(p)//1024:4d} KB")
    if not icons:
        print("   (keine Symbole gebaut; dann bleibt es beim Standardsymbol)")

    if not apply:
        print("\nZum Kopieren: python aufs_geraet.py --apply")
        return 0

    fehler = 0
    for alt in VERWORFEN:
        if os.path.exists(alt):
            os.remove(alt)
            print(f"   verworfen, entfernt: {alt}")
    for zielordner, dateien in ((ZIEL_APPS, apps), (ZIEL_EIGENE, eigene),
                                (ZIEL_ICONS, icons), (ZIEL_DATEN, daten)):
        os.makedirs(zielordner, exist_ok=True)
        for f, p in dateien:
            z = os.path.join(zielordner, f)
            os.makedirs(os.path.dirname(z), exist_ok=True)
            # Vorhandene Nutzerdaten nicht ueberschreiben. Mitgelieferte Inhalte
            # (Buchverzeichnis, Bibelworte und Gebete, Wortlisten) werden
            # dagegen immer erneuert; Rezepte und Kartensaetze darf der Nutzer
            # ergaenzt haben, die bleiben.
            mitgeliefert = f == "buchindex.txt" or f.startswith("glaube" + os.sep) or f.startswith("woerter_")
            if zielordner == ZIEL_DATEN and os.path.exists(z) and not mitgeliefert:
                print(f"   bleibt unangetastet (schon vorhanden): {f}")
                continue
            shutil.copy2(p, z)
            if md5(p) != md5(z):
                print(f"   FEHLER beim Kopieren: {f}")
                fehler += 1

    print()
    if fehler:
        print(f"{fehler} Datei(en) fehlerhaft kopiert.")
        return 1
    print("Alles kopiert und geprueft.")
    print("Damit Titel und Symbole erscheinen, muss noch desktop_eintrag.py --apply laufen.")
    print("Jetzt: Hardware sicher entfernen, abstecken, und im Menue unter »Anwendungen« nachsehen.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

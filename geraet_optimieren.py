# -*- coding: utf-8 -*-
"""Findet das angeschlossene PocketBook Verse Pro und optimiert es.

    python geraet_optimieren.py                 nur zeigen, was geschehen wuerde
    python geraet_optimieren.py --apply         ausfuehren (Standardpaket)
    python geraet_optimieren.py --apply --nur datenbank,statistik

Standardpaket (gilt ohne Auswahl):
    statistik      Lesestatistik aus (statistics_enabled=0)
    scan           Bibliothek-Scan auf »Einmal« (scanmode=1): kein Neuscan
                   aller Buecher bei jedem Start; nach Buecherwechsel einmal
                   »Auto« oder erneut dieses Skript
    sprachausgabe  englische Vorlesestimme loeschen (system/tts, 294 MB)
    handbuecher    Handbuecher ausser Deutsch und Englisch loeschen (40 MB)

Nur auf ausdrueckliche Anweisung (--nur datenbank): Bibliotheksdatenbank
loeschen; das Geraet baut sie neu auf. ACHTUNG: Lesepositionen, Gelesen-
Markierungen und Favoriten liegen in dieser Datenbank (books_settings) und
gehen dabei verloren. Deshalb nicht im Standardpaket.

Weitere Schalter (nicht im Standardpaket):
    --sperre aus|5|10       automatische Tastensperre in Minuten
    --abschalten aus|10|20|30|60   automatisches Abschalten in Minuten
                   (die Firmware kennt nur diese Stufen; sie speichert eine
                   Auswahlnummer, keine Minuten)
    --wurzel PFAD           Probelauf an einer Kopie des Systemordners statt am Geraet

Sicherheit: Vor jeder Aenderung wird system/config und die Datenbank nach
protokolle/geraet_sicherung/<Zeitstempel>/ kopiert. Konfigurationsdateien
tragen am Ende eine CRC32-Pruefsumme; sie wird neu berechnet, sonst faellt
die Firmware auf die .back-Datei zurueck. Die Bibliothek (Buecher) wird nie
angefasst.
"""
import os, sys, shutil, time, zlib, re, string

sys.stdout.reconfigure(encoding="utf-8", errors="replace")
SICHERUNG = r"C:\ebook download\protokolle\geraet_sicherung"
STANDARD = ["statistik", "scan", "sprachausgabe", "handbuecher"]   # datenbank nur auf Wunsch (--nur datenbank)
SPERRE = {"aus": "0", "5": "1", "10": "2"}
ABSCHALTEN = {"aus": "0", "10": "1", "20": "2", "30": "3", "60": "4"}


def geraet_finden():
    """Laufwerk mit PocketBook-Systemordner; erkannt an global.cfg und dem Geraetesymbol."""
    for b in string.ascii_uppercase:
        wurzel = f"{b}:\\"
        if os.path.isfile(os.path.join(wurzel, "system", "config", "global.cfg")) and \
           os.path.isfile(os.path.join(wurzel, "system", "device634.ico")):
            return wurzel
    return None


def cfg_lesen(pfad):
    raw = open(pfad, "rb").read()
    m = re.search(rb"\n\n#([0-9a-f]{8})\s*$", raw)
    body = raw[:m.start()] if m else raw.rstrip(b"\n")
    zeilen = body.decode("utf-8").split("\n")
    return zeilen


def cfg_schreiben(pfad, zeilen):
    body = "\n".join(zeilen).encode("utf-8")
    crc = zlib.crc32(body + b"\n") & 0xffffffff
    daten = body + b"\n\n#" + f"{crc:08x}".encode() + b"\n"
    tmp = pfad + ".neu"
    open(tmp, "wb").write(daten)
    os.replace(tmp, pfad)


def cfg_setzen(zeilen, schluessel, wert):
    """Gibt (neue Zeilen, alter Wert)."""
    alt = None
    neu = []
    gefunden = False
    for z in zeilen:
        if z.startswith(schluessel + "="):
            alt = z.split("=", 1)[1]
            neu.append(f"{schluessel}={wert}")
            gefunden = True
        else:
            neu.append(z)
    if not gefunden:
        neu.append(f"{schluessel}={wert}")
        neu.sort()
    return neu, alt


def groesse(pfad):
    if os.path.isfile(pfad):
        return os.path.getsize(pfad)
    g = 0
    for wurzel, _, dateien in os.walk(pfad):
        for d in dateien:
            try: g += os.path.getsize(os.path.join(wurzel, d))
            except OSError: pass
    return g


def mb(n):
    return f"{n / 1048576:.1f} MB"


def main():
    apply = "--apply" in sys.argv
    auswahl = list(STANDARD)
    if "--nur" in sys.argv:
        auswahl = sys.argv[sys.argv.index("--nur") + 1].split(",")
    sperre = sys.argv[sys.argv.index("--sperre") + 1] if "--sperre" in sys.argv else None
    abschalten = sys.argv[sys.argv.index("--abschalten") + 1] if "--abschalten" in sys.argv else None
    if sperre and sperre not in SPERRE:
        print("--sperre: aus, 5 oder 10"); return 2
    if abschalten and abschalten not in ABSCHALTEN:
        print("--abschalten: aus, 10, 20, 30 oder 60"); return 2

    d = sys.argv[sys.argv.index("--wurzel") + 1] if "--wurzel" in sys.argv else geraet_finden()   # --wurzel: Probelauf an einer Kopie
    if not d:
        print("Kein PocketBook gefunden. Haengt das Geraet am USB und ist es als Laufwerk sichtbar?")
        return 1
    print(f"PocketBook gefunden: {d}")
    system = os.path.join(d, "system")
    cfg = os.path.join(system, "config", "global.cfg")
    db_ordner = os.path.join(system, "explorer-3")

    plan = []      # (Beschreibung, Funktion)

    # --- Bibliotheksdatenbank
    if "datenbank" in auswahl:
        dbs = [os.path.join(db_ordner, n) for n in ("explorer-3.db", "explorer-3.db-wal", "explorer-3.db-shm")
               if os.path.exists(os.path.join(db_ordner, n))]
        if dbs:
            def tun_db(dbs=dbs):
                for p in dbs: os.remove(p)
            plan.append((f"Bibliotheksdatenbank loeschen ({mb(sum(groesse(p) for p in dbs))}); "
                         "das Geraet baut sie beim naechsten Start neu auf", tun_db))

    # --- global.cfg
    zeilen = cfg_lesen(cfg)
    aenderungen = []
    if "statistik" in auswahl:
        aenderungen.append(("statistics_enabled", "0", "Lesestatistik aus"))
    if "scan" in auswahl:
        aenderungen.append(("scanmode", "1", "Bibliothek-Scan auf »Einmal«"))
    if sperre:
        aenderungen.append(("keylock", SPERRE[sperre], f"Tastensperre: {sperre}" + (" min" if sperre != "aus" else "")))
    if abschalten:
        aenderungen.append(("poweroff", ABSCHALTEN[abschalten], f"Abschalten: {abschalten}" + (" min" if abschalten != "aus" else "")))
    neu = list(zeilen)
    for schluessel, wert, text in aenderungen:
        neu, alt = cfg_setzen(neu, schluessel, wert)
        if alt == wert:
            print(f"   schon so: {text} ({schluessel}={wert})")
        else:
            plan.append((f"{text} ({schluessel}: {alt if alt is not None else 'nicht gesetzt'} -> {wert})", None))
    if neu != zeilen:
        plan.append(("global.cfg mit neuer Pruefsumme schreiben", lambda: cfg_schreiben(cfg, neu)))

    # --- Sprachausgabe
    tts = os.path.join(system, "tts")
    if "sprachausgabe" in auswahl and os.path.isdir(tts):
        plan.append((f"Vorlesestimmen loeschen: system/tts ({mb(groesse(tts))})", lambda: shutil.rmtree(tts)))

    # --- Handbuecher
    manuals = os.path.join(system, "manuals")
    if "handbuecher" in auswahl and os.path.isdir(manuals):
        weg = [os.path.join(manuals, n) for n in os.listdir(manuals)
               if n.lower().endswith(".pdf") and not re.search(r"_(DE|EN)\.pdf$", n, re.I)]
        if weg:
            def tun_man(weg=weg):
                for p in weg: os.remove(p)
            plan.append((f"{len(weg)} fremdsprachige Handbuecher loeschen ({mb(sum(groesse(p) for p in weg))}), "
                         "Deutsch und Englisch bleiben", tun_man))

    if not plan:
        print("Nichts zu tun, alles ist schon so eingestellt.")
        return 0
    print("\nGeplant:")
    for text, _ in plan:
        print(f" - {text}")
    if not apply:
        print("\nnur gezeigt; mit --apply wird es ausgefuehrt")
        return 0

    # --- Sicherung
    ziel = os.path.join(SICHERUNG, time.strftime("%Y%m%d-%H%M%S"))
    os.makedirs(ziel, exist_ok=True)
    shutil.copytree(os.path.join(system, "config"), os.path.join(ziel, "config"))
    if os.path.isdir(db_ordner):
        shutil.copytree(db_ordner, os.path.join(ziel, "explorer-3"))
    print(f"\nSicherung: {ziel}")

    for text, tun in plan:
        if tun:
            tun()
        print(f" erledigt: {text}")
    # Pruefung: Datei wieder lesbar, Pruefsumme stimmt
    raw = open(cfg, "rb").read()
    m = re.search(rb"\n\n#([0-9a-f]{8})\s*$", raw)
    ok = m and f"{zlib.crc32(raw[:m.start()] + b'\n') & 0xffffffff:08x}" == m.group(1).decode()
    print("global.cfg Pruefsumme:", "stimmt" if ok else "FEHLER")
    print("\nJetzt: Hardware sicher entfernen, abstecken, Geraet neu starten. "
          "Der erste Start dauert laenger, weil die Bibliothek neu eingelesen wird.")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

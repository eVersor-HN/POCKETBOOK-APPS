# -*- coding: utf-8 -*-
"""Traegt die eigenen Programme ins Anwendungsmenue des Geraets ein.

Die Firmware liest /system/config/desktop/view.json. Wer dort nicht steht,
bekommt keinen Titel und kein Symbol, sondern einen rohen
Uebersetzungsschluessel mit »@« davor. Die Datei erklaert ihr Format selbst
in einem eingebauten Kommentar; genau daran haelt sich dieses Skript:

    "U_Suche": {"path": ..., "title": ..., "icon": {"path": ...},
                "focused_icon": {"path": ...}}

Die Originaldatei wird vorher gesichert. Die Pruefsummendatei hash.txt wird
nicht angefasst: Sie merkt sich den Auslieferungszustand: die daneben
liegende apps.json weicht laengst davon ab und bleibt trotzdem bestehen.

    python desktop_eintrag.py            -> nur zeigen
    python desktop_eintrag.py --apply    -> auf das Geraet schreiben
    python desktop_eintrag.py --wurzel PFAD   -> Probelauf an einer Kopie

Das Geraet wird automatisch gefunden (Laufwerk mit system/config/global.cfg).
Eingetragen wird nur, was in applications/ wirklich liegt: das deutsche Paket,
das englische, oder beide.
"""
import os, sys, json, time, shutil, string

sys.stdout.reconfigure(encoding="utf-8", errors="replace")


def geraet_finden():
    """Laufwerk des PocketBook: erkannt an system/config/global.cfg und dem Geraetesymbol."""
    if "--wurzel" in sys.argv:
        return sys.argv[sys.argv.index("--wurzel") + 1]
    for b in string.ascii_uppercase:
        w = b + ":\\"
        if os.path.isfile(os.path.join(w, "system", "config", "global.cfg")) and \
           os.path.isfile(os.path.join(w, "system", "device634.ico")):
            return w
    return None


WURZEL = geraet_finden() or "D:\\"
GERAET = os.path.join(WURZEL, "system", "config", "desktop", "view.json")
HIER = os.path.dirname(os.path.abspath(__file__))
SICHERUNG = os.path.join(HIER, "sicherung")          # Sicherung der Menuedatei vor jeder Aenderung
ENTWURF = os.path.join(HIER, "fertig", "view.json")

# (Dateiname der App, Titel im Menü, Gruppe, Symboldatei). Jedes Programm gibt
# es als deutsche und als englische Ausgabe; das englische Startskript traegt
# den englischen Namen und benutzt dasselbe Symbol. Die Gruppen erscheinen in
# dieser Reihenfolge ueber den Gruppen der Firmware: erst die deutschen, dann
# die englischen, und die Hilfe jeweils als letzte Gruppe.
DEUTSCH = [
    ("Suche",       "Suche",           "Alltag"),
    ("Kontakte",    "Kontakte",        "Alltag"),
    ("Einkauf",     "Einkauf",         "Alltag"),
    ("Notizen",     "Notizen",         "Alltag"),
    ("Kalender",    "Kalender",        "Alltag"),
    ("Aufgaben",    "Aufgaben",        "Alltag"),
    ("Timer",       "Timer",           "Alltag"),
    ("Umrechner",   "Umrechner",       "Alltag"),
    ("Haushalt",    "Haushaltsbuch",   "Alltag"),
    ("Glaube",      "Glaube",          "Alltag"),
    ("Vorrat",      "Vorrat",          "Vorsorge"),
    ("Rezepte",     "Rezepte",         "Vorsorge"),
    ("Medikamente", "Medikamente",     "Vorsorge"),
    ("Notfall",     "Notfallkarte",    "Vorsorge"),
    ("Pruefplan",   "Prüfplan",        "Vorsorge"),
    ("Logbuch",     "Logbuch",         "Vorsorge"),
    ("Takt",        "Takt",            "Vorsorge"),
    ("Sonne",       "Sonne und Mond",  "Vorsorge"),
    ("Garten",      "Gartenkalender",  "Vorsorge"),
    ("Karten",      "Karteikarten",    "Lernen und Spiele"),
    ("Morse",       "Morse",           "Lernen und Spiele"),
    ("Woerter",     "Wörter raten",    "Lernen und Spiele"),
    ("Spiele",      "Spieleabend",     "Lernen und Spiele"),
    ("Hilfe",       "Hilfe",           "Hilfe"),
]
# (englischer Dateiname, Titel, Gruppe, deutscher Name fuer das Symbol)
ENGLISCH = [
    ("Search",      "Search",          "Everyday",            "Suche"),
    ("Contacts",    "Contacts",        "Everyday",            "Kontakte"),
    ("Shopping",    "Shopping",        "Everyday",            "Einkauf"),
    ("Notes",       "Notes",           "Everyday",            "Notizen"),
    ("Calendar",    "Calendar",        "Everyday",            "Kalender"),
    ("Tasks",       "Tasks",           "Everyday",            "Aufgaben"),
    ("Timers",      "Timers",          "Everyday",            "Timer"),
    ("Converter",   "Converter",       "Everyday",            "Umrechner"),
    ("Budget",      "Budget",          "Everyday",            "Haushalt"),
    ("Faith",       "Faith",           "Everyday",            "Glaube"),
    ("Pantry",      "Pantry",          "Preparedness",        "Vorrat"),
    ("Recipes",     "Recipes",         "Preparedness",        "Rezepte"),
    ("Medicines",   "Medicines",       "Preparedness",        "Medikamente"),
    ("Emergency",   "Emergency card",  "Preparedness",        "Notfall"),
    ("Checkplan",   "Check plan",      "Preparedness",        "Pruefplan"),
    ("Logbook",     "Logbook",         "Preparedness",        "Logbuch"),
    ("Beat",        "CPR beat",        "Preparedness",        "Takt"),
    ("Sun",         "Sun and moon",    "Preparedness",        "Sonne"),
    ("Garden",      "Garden calendar", "Preparedness",        "Garten"),
    ("Flashcards",  "Flashcards",      "Learning and games",  "Karten"),
    ("MorseCode",   "Morse code",      "Learning and games",  "Morse"),
    ("Words",       "Word games",      "Learning and games",  "Woerter"),
    ("Games",       "Game night",      "Learning and games",  "Spiele"),
    ("Help",        "Help",            "Help",                "Hilfe"),
]
APPS = [(n, t, g, n) for n, t, g in DEUTSCH] + [(n, t, g, sym) for n, t, g, sym in ENGLISCH]
GRUPPEN = ["Alltag", "Vorsorge", "Lernen und Spiele", "Hilfe",
           "Everyday", "Preparedness", "Learning and games", "Help"]
ALTE_GRUPPEN = ["Eigene Programme"]


def eintrag(name, titel, symbol):
    return {
        # Absolut, nicht relativ: Ein relativer Programmpfad wird von der
        # Firmware nicht unter /mnt/ext1 gesucht - das Programm startete nie.
        "path": f"/mnt/ext1/applications/{name}.app",
        "title": titel,
        "icon": {"path": f"applications/icons/{symbol}.bmp"},
        "focused_icon": {"path": f"applications/icons/{symbol}_aus.bmp"},
    }


def vorhandene(wurzel):
    """Nur Programme, deren Startskript auf dem Geraet liegt: so passt der
    Eintrag auch, wenn nur das deutsche oder nur das englische Paket kopiert wurde."""
    return [a for a in APPS if os.path.isfile(os.path.join(wurzel, "applications", a[0] + ".app"))]


def umbauen(daten, apps=None):
    """Eigene Programme eintragen. Mehrfaches Ausfuehren aendert nichts weiter."""
    apps = APPS if apps is None else apps
    namen = [n for n, _, _, _ in apps]
    anw = daten.setdefault("applications", {})
    # Eigene Eintraege, die es nicht mehr gibt (etwa den Rechner), wieder raus
    for k in [k for k in anw if k.startswith("U_") and k[2:] not in namen]:
        del anw[k]
    for name, titel, _, symbol in apps:
        anw[f"U_{name}"] = eintrag(name, titel, symbol)

    gruppen = daten.setdefault("view", {}).setdefault("groups", [])
    gruppen[:] = [g for g in gruppen if g.get("title") not in GRUPPEN + ALTE_GRUPPEN]
    i = 0
    for gname in GRUPPEN:
        mitglieder = [f"U_{n}" for n, _, g, _ in apps if g == gname]
        if not mitglieder:
            continue                      # leere Gruppen (etwa Englisch ohne englisches Paket) weglassen
        gruppen.insert(i, {"title": gname, "sort": "fixed", "apps": mitglieder})
        i += 1
    return daten


def main():
    apply = "--apply" in sys.argv
    if not os.path.isfile(GERAET):
        print(f"Nicht gefunden: {GERAET}\nHaengt das Geraet?")
        return 1
    print(f"PocketBook gefunden: {WURZEL}")
    apps = vorhandene(WURZEL)
    if not apps:
        print("In applications/ auf dem Geraet liegt keines der Programme. Zuerst das Paket hineinkopieren.")
        return 1

    roh = open(GERAET, encoding="utf-8").read()
    daten = json.loads(roh)
    vorher = sorted(k for k in daten.get("applications", {}) if k.startswith("U_"))
    APPS_NAMEN = [n for n, _, _, _ in apps]

    text = json.dumps(umbauen(daten, apps), ensure_ascii=False, indent=4) + "\n"
    os.makedirs(os.path.dirname(ENTWURF), exist_ok=True)
    open(ENTWURF, "w", encoding="utf-8", newline="\n").write(text)

    print(f"Vorher eingetragene eigene Programme: {vorher or 'keine'}")
    gruppen = [g for g in GRUPPEN if any(a[2] == g for a in apps)]
    print(f"Nachher: {len(apps)} Programme in {len(gruppen)} Gruppen: {', '.join(gruppen)}")
    print(f"Entwurf: {ENTWURF} ({len(text)} Zeichen)")

    fehlend = [n for n, _, _, sym in apps
               if not os.path.isfile(os.path.join(WURZEL, "applications", "icons", f"{sym}.bmp"))]
    if fehlend:
        print(f"\nOhne Symbol auf dem Geraet: {fehlend}")

    if not apply:
        print("\nnur gezeigt; mit --apply wird geschrieben")
        return 0

    os.makedirs(SICHERUNG, exist_ok=True)
    ziel = os.path.join(SICHERUNG, f"view.json.{time.strftime('%Y%m%d-%H%M%S')}")
    shutil.copy2(GERAET, ziel)
    print(f"\nOriginal gesichert: {ziel}")

    tmp = GERAET + ".neu"
    open(tmp, "w", encoding="utf-8", newline="\n").write(text)
    os.replace(tmp, GERAET)
    zurueck = json.loads(open(GERAET, encoding="utf-8").read())
    fehler = [n for n in APPS_NAMEN if f"U_{n}" not in zurueck.get("applications", {})]
    print("geschrieben und wieder eingelesen:",
          "in Ordnung" if not fehler else f"FEHLT: {fehler}")
    return 1 if fehler else 0


if __name__ == "__main__":
    sys.exit(main())

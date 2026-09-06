# -*- coding: utf-8 -*-
"""Schreibt skripte/apps/glaube_daten.py neu: BIBEL aus bibel_final.json,
Gebete aus gebete_daten.py (Psalmen aus psalmen_gebete.json eingesetzt)."""
import sys, os, json, re
sys.stdout.reconfigure(encoding="utf-8")
HIER = os.path.dirname(os.path.abspath(__file__))
APPS = os.path.dirname(HIER)
sys.path.insert(0, APPS)
import gebete_daten as G

# --luther: deutsche Texte aus der gemeinfreien Luther 1912 (fuer die
# Veroeffentlichung); ohne Schalter Schlachter 2000 (privat, gekauftes EPUB).
# Die privaten Dateien bibel_final.json und psalmen_gebete.json enthalten
# Schlachter-Text und liegen nicht im Repository; aus ihnen werden hier die
# veroeffentlichten Fassungen ohne deutschen Text abgeleitet (stellen_final.json,
# psalmen_gebete_en.json), mit denen --luther auskommt.
LUTHER = "--luther" in sys.argv
_privat = os.path.join(HIER, "bibel_final.json")
if os.path.exists(_privat):
    F = json.load(open(_privat, encoding="utf-8"))
    PS = json.load(open(os.path.join(HIER, "psalmen_gebete.json"), encoding="utf-8"))
    json.dump([{k: v for k, v in f.items() if k != "de"} for f in F],
              open(os.path.join(HIER, "stellen_final.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    json.dump({k: {"en": p["en"]} for k, p in PS.items()},
              open(os.path.join(HIER, "psalmen_gebete_en.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
else:
    if not LUTHER:
        sys.exit("bibel_final.json (Schlachter, privat) fehlt; nur --luther ist moeglich.")
    F = json.load(open(os.path.join(HIER, "stellen_final.json"), encoding="utf-8"))
    PS = json.load(open(os.path.join(HIER, "psalmen_gebete_en.json"), encoding="utf-8"))
QUELLE_DE = "Luther 1912" if LUTHER else "Schlachter 2000"
QUELLE_EN = "King James Version"
ZIEL_PY = sys.argv[sys.argv.index("--ziel") + 1] if "--ziel" in sys.argv else os.path.join(APPS, "glaube_daten.py")
if LUTHER:
    from luther import luther
    # Psalm-Ueberschriften am Anfang von Vers 1 weglassen (wie in glaube_bauen.py)
    TITEL_DE = re.compile(r"^(?:(?:Dem Vorsänger|Für den Vorsänger|Ein |Von |Für |Nach |Auf |Mit |Zur |Zum |Bei |Nicht zu verderben|Der Knecht|Im |Zu |Vorzusingen)[^.!?]*[.!?:]\s*)+")
    for f in F:
        t = luther(f["stelle"])
        if re.search(r",1(?:-|\.|$)", f["stelle"]):
            t2 = TITEL_DE.sub("", t)
            if len(t2) > 20: t = t2
        if t and t[0].islower(): t = t[0].upper() + t[1:]
        if t and t[-1] not in ".!?»«,;:)": t += "."
        f["de"] = t
    for key, p in PS.items():
        m = re.match(r"Psalm (\d+),(\d+)-(\d+)", key)
        kap, v1, v2 = int(m.group(1)), int(m.group(2)), int(m.group(3))
        zeilen_ = []
        for v in range(v1, v2 + 1):
            t = luther(f"Psalm {kap},{v}")
            if v == 1:
                t2 = TITEL_DE.sub("", t)
                if len(t2) > 20: t = t2
            zeilen_.append(t)
        p["de"] = "\n".join(zeilen_)

# Uebersetzungen der Kategorien und Themen
UEB = {
 "Angst und Sorge": "Fear and worry", "Angst vor der Zukunft": "Fear of the future", "Sorgen im Alltag": "Everyday worries",
 "Angst in der Nacht": "Fear at night", "Unruhiges Herz": "A restless heart", "Schwermut und Erschöpfung": "Despondency and exhaustion",
 "Panik und Bedrängnis": "Panic and distress",
 "Trauer und Verlust": "Grief and loss", "Tod eines Menschen": "Death of a loved one", "Trost": "Comfort", "Einsamkeit": "Loneliness",
 "Angst vor dem Sterben": "Fear of dying", "Verlust von Heimat und Besitz": "Loss of home and possessions",
 "Krankheit und Schmerz": "Illness and pain", "Eigene Krankheit": "My own illness", "Kranke Angehörige": "Sick relatives",
 "Alter und Schwäche": "Old age and weakness", "Geduld im Leiden": "Patience in suffering",
 "Schuld und Vergebung": "Guilt and forgiveness", "Eigene Schuld": "My own guilt", "Anderen vergeben": "Forgiving others",
 "Neuanfang": "A new beginning", "Scham und Selbstvorwürfe": "Shame and self-reproach",
 "Hoffnung und Mut": "Hope and courage", "Kraft in Schwäche": "Strength in weakness", "Durchhalten": "Perseverance", "Vertrauen": "Trust",
 "Wenn ich mich wertlos fühle": "When I feel worthless", "Mut zum Handeln": "Courage to act",
 "Dank und Freude": "Thanks and joy", "Danken": "Giving thanks", "Loben": "Praise", "Freude": "Joy", "Staunen über die Schöpfung": "Wonder at creation",
 "Entscheidungen und Weg": "Decisions and the way", "Führung suchen": "Seeking guidance", "Geduld und Warten": "Patience and waiting",
 "Zweifel": "Doubt", "Weisheit": "Wisdom",
 "Familie und Beziehungen": "Family and relationships", "Liebe und Ehe": "Love and marriage", "Kinder": "Children",
 "Eltern und Großeltern": "Parents and grandparents", "Streit und Versöhnung": "Quarrel and reconciliation", "Freundschaft": "Friendship",
 "Feinde und schwierige Menschen": "Enemies and difficult people",
 "Arbeit und Geld": "Work and money", "Not und Mangel": "Need and want", "Besitz und Genügsamkeit": "Possessions and contentment",
 "Arbeit": "Work", "Ruhe finden": "Finding rest", "Geben und Teilen": "Giving and sharing",
 "Glaube und Gebet": "Faith and prayer", "Wenn Gott fern scheint": "When God seems far", "Beten": "Praying", "Ewiges Leben": "Eternal life",
 "Gottes Wort": "God's word", "Nachfolge": "Following Christ",
 "Not und Gefahr": "Distress and danger", "Bedrohung": "Threat", "Schutz": "Protection", "Unrecht erlitten": "Suffering injustice",
 "Hunger und Krise": "Hunger and crisis", "Krieg und Unruhe": "War and unrest", "Unterwegs und auf Reisen": "On the road and travelling",
 "Alltag und Charakter": "Daily life and character", "Worte": "Words", "Demut und Dienst": "Humility and service", "Versuchung": "Temptation",
 "Zorn und Geduld": "Anger and patience", "Fleiß und Ordnung": "Diligence and order", "Wahrheit und Ehrlichkeit": "Truth and honesty",
 "Stärke und Kampfgeist": "Strength and fighting spirit", "Die Waffenrüstung Gottes": "The armour of God",
 "Psalm 37 - Gelassenheit vor dem Bösen": "Psalm 37 - calm in the face of evil", "Aufstehen nach dem Fall": "Rising after a fall",
 "Sieg und Überwinden": "Victory and overcoming", "Ein tapferes Herz": "A brave heart",
 # Gebete: bisherige Gruppen und Titel
 "Grundgebete": "Basic prayers", "Vater unser": "Our Father", "Gegrüßet seist du, Maria": "Hail Mary", "Ehre sei dem Vater": "Glory Be",
 "Apostolisches Glaubensbekenntnis": "Apostles' Creed", "Komm, Heiliger Geist": "Come, Holy Spirit",
 "Morgen und Abend": "Morning and evening", "Morgengebet": "Morning prayer", "Morgenopfer": "Morning offering", "Abendgebet": "Evening prayer",
 "Müde bin ich, geh zur Ruh": "Now I lay me down to sleep", "Schutzengelgebet": "Guardian angel prayer",
 "Tischgebete": "Grace at meals", "Vor dem Essen": "Before the meal", "Vor dem Essen (Segen)": "Before the meal (blessing)", "Nach dem Essen": "After the meal",
 "Stoßgebete": "Short prayers", "Kurze Gebete für den Augenblick": "Short prayers for the moment", "In Angst": "In fear", "In Not": "In distress",
 "Rosenkranz": "Rosary", "Der Rosenkranz": "How to pray the Rosary", "Freudenreiche Geheimnisse": "Joyful Mysteries", "Schmerzhafte Geheimnisse": "Sorrowful Mysteries",
 "Glorreiche Geheimnisse": "Glorious Mysteries", "Lichtreiche Geheimnisse": "Luminous Mysteries", "Sei gegrüßt, o Königin": "Hail Holy Queen", "Der Engel des Herrn": "The Angelus",
 "Umkehr und Beichte": "Repentance and confession", "Reuegebet": "Act of Contrition", "Gewissenserforschung": "Examination of conscience",
 "Die Zehn Gebote": "The Ten Commandments", "Die Seligpreisungen": "The Beatitudes", "Werke der Barmherzigkeit": "Works of mercy",
 "Lobgesänge": "Canticles", "Magnificat": "Magnificat", "Te Deum (Auszug)": "Te Deum (excerpt)",
}
UEB.update(G.UEBERSETZUNG_NEU)

# Bisherige Gebete uebernehmen (ohne die, die in gebete_daten neu gefasst sind)
import importlib.util
# Die bisherigen Gebete kommen aus der zuletzt geschriebenen glaube_daten.py
# (beim ersten Lauf aus einer Sicherung glaube_daten_alt.py, falls vorhanden)
_quelle = os.path.join(HIER, "glaube_daten_alt.py")
if not os.path.exists(_quelle):
    _quelle = os.path.join(APPS, "glaube_daten.py")
_spec = importlib.util.spec_from_file_location("glaube_daten_alt", _quelle)
_alt = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(_alt)
GEBETE_ALT = _alt.GEBETE
NEU_TITEL = {t for _, t, _, _ in G.GEBETE_NEU}
ERSETZT_GRUPPEN = {"In besonderen Lagen", "Psalmen und Lobgesänge"}
gebete = []
for grp, t, de, en in GEBETE_ALT:
    if grp in ERSETZT_GRUPPEN:
        if t in ("Magnificat", "Te Deum (Auszug)"):
            gebete.append(("Lobgesänge", t, de, en))
        continue
    if t in NEU_TITEL:
        continue
    gebete.append((grp, t, de, en))
for grp, t, de, en in G.GEBETE_NEU:
    if de.startswith("@"):
        p = PS[de[1:]]
        de, en = p["de"], p["en"]
        if t == "Psalm 103 (Auszug)":
            de = "\n".join(de.split("\n")[:12]); en = "\n".join(en.split("\n")[:12])
    gebete.append((grp, t, de, en))
# Weitere Gebete zu vorhandenen Titeln (die App waehlt zufaellig und blaettert)
import gebete_mehr as GM
_mehr = {(g, t, de) for g, t, de, _ in GM.GEBETE_MEHR}
gebete = [x for x in gebete if (x[0], x[1], x[2]) not in _mehr]   # nicht doppelt aus der letzten Ausgabe
for grp, t, de, en in GM.GEBETE_MEHR:
    assert any(g == grp and tt == t for g, tt, _, _ in gebete), (grp, t)
    gebete.append((grp, t, de, en))
assert len({(g, t, de) for g, t, de, _ in gebete}) == len(gebete), "doppelte Gebete"

def lit(s):
    return json.dumps(s, ensure_ascii=False)

zeilen = []
zeilen.append('''# -*- coding: utf-8 -*-
"""Texte fuer die App »Glaube«: Bibelworte nach Anliegen und Gebete.

    daten/glaube/bibel_de.txt    Kategorie  Thema  Stelle  Text     (Schlachter 2000)
    daten/glaube/bibel_en.txt    dasselbe                            (King James Version)
    daten/glaube/gebete_de.txt   Gruppe  Titel  Text  (Zeilenumbrueche als \\\\n)
    daten/glaube/gebete_en.txt   dasselbe

Die deutschen Bibelworte sind woertlich der in QUELLE_DE genannten
Uebersetzung entnommen (Luther 1912, gemeinfrei; oder privat die Schlachter
2000 aus dem gekauften EPUB), die englischen der King James Version (Project
Gutenberg Nr. 10). Die
Zuordnung zu Kategorien und Themen ist eigene Auswahl. Diese Datei wird von
einem Werkzeug erzeugt; Aenderungen an den Stellen gehoeren in die
Stellenliste, Gebete in gebete_daten.py.

    python glaube_daten.py [--ziel ORDNER]
"""
import os, sys

HIER = os.path.dirname(os.path.abspath(__file__))
ZIEL = sys.argv[sys.argv.index("--ziel") + 1] if "--ziel" in sys.argv else os.path.join(HIER, "daten", "glaube")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

# Name der Uebersetzung; wird nach glaube/quelle_de.txt und quelle_en.txt geschrieben
QUELLE_DE = ''' + lit(QUELLE_DE) + '''
QUELLE_EN = ''' + lit(QUELLE_EN) + '''

# (Kategorie, Thema, Stelle, Stelle englisch, Deutsch, Englisch)
BIBEL = [''')
kat_alt = None
for f in F:
    if f["kategorie"] != kat_alt:
        zeilen.append(f" # ---- {f['kategorie']} ----")
        kat_alt = f["kategorie"]
    zeilen.append(f" ({lit(f['kategorie'])}, {lit(f['thema'])}, {lit(f['stelle'])}, {lit(f['stelle_en'])},\n  {lit(f['de'])},\n  {lit(f['en'])}),")
zeilen.append("]\n")
zeilen.append("# (Gruppe, Titel, Deutsch, Englisch)\nGEBETE = [")
for grp, t, de, en in gebete:
    zeilen.append(f" ({lit(grp)}, {lit(t)},\n  {lit(de)},\n  {lit(en)}),")
zeilen.append("]\n")
zeilen.append("# Englische Namen der Kategorien, Themen, Gruppen und Titel\nUEBERSETZUNG = {")
for k, v in UEB.items():
    zeilen.append(f" {lit(k)}: {lit(v)},")
zeilen.append("}\n")
zeilen.append('''
def schreiben(name, zeilen):
    os.makedirs(ZIEL, exist_ok=True)
    p = os.path.join(ZIEL, name)
    with open(p + ".neu", "w", encoding="utf-8", newline="\\n") as f:
        f.write("\\n".join(zeilen) + "\\n")
    os.replace(p + ".neu", p)


def main():
    de = [f"{k}\\t{t}\\t{s}\\t{d}" for k, t, s, se, d, e in BIBEL]
    en = [f"{UEBERSETZUNG[k]}\\t{UEBERSETZUNG[t]}\\t{se}\\t{e}" for k, t, s, se, d, e in BIBEL]
    schreiben("bibel_de.txt", de); schreiben("bibel_en.txt", en)
    gd = [f"{g}\\t{t}\\t{d.replace(chr(10), chr(92) + 'n')}" for g, t, d, e in GEBETE]
    ge = [f"{UEBERSETZUNG[g]}\\t{UEBERSETZUNG[t]}\\t{e.replace(chr(10), chr(92) + 'n')}" for g, t, d, e in GEBETE]
    schreiben("gebete_de.txt", gd); schreiben("gebete_en.txt", ge)
    schreiben("quelle_de.txt", [QUELLE_DE]); schreiben("quelle_en.txt", [QUELLE_EN])
    kats = sorted({k for k, *_ in BIBEL}); themen = {(k, t) for k, t, *_ in BIBEL}
    print(f"Bibelworte: {len(BIBEL)} in {len(kats)} Kategorien, {len(themen)} Themen")
    print(f"Gebete: {len(GEBETE)} in {len({g for g, *_ in GEBETE})} Gruppen")
    fehlt = [x for x in [k for k, *_ in BIBEL] + [t for _, t, *_ in BIBEL] + [g for g, *_ in GEBETE] + [t for _, t, *_ in GEBETE] if x not in UEBERSETZUNG]
    if fehlt: print("Ohne Übersetzung:", sorted(set(fehlt)))


if __name__ == "__main__":
    main()
''')
ziel = ZIEL_PY
open(ziel, "w", encoding="utf-8").write("\n".join(zeilen))
print("geschrieben:", ziel, len(F), "Bibelworte,", len(gebete), "Gebete")

# -*- coding: utf-8 -*-
"""King James Version (Project Gutenberg #10) als Versindex.
kjv("Psalm 23,1-3") -> englischer Text; deutsche Buchnamen wie in glaube_daten."""
import re, os
HIER = os.path.dirname(os.path.abspath(__file__))
zeilen = open(os.path.join(HIER, "kjv.txt"), encoding="utf-8-sig").read().split("\n")

# Reihenfolge der 66 Buecher; Titel wie im Gutenberg-Text
TITEL = [z.strip() for z in zeilen[24:96] if z.strip() and "Testament of the King James" not in z]
assert TITEL[0].startswith("The First Book of Moses") and len(TITEL) == 66, (len(TITEL), TITEL[:3])
DEUTSCH = ["1. Mose", "2. Mose", "3. Mose", "4. Mose", "5. Mose", "Josua", "Richter", "Ruth", "1. Samuel", "2. Samuel",
           "1. Könige", "2. Könige", "1. Chronik", "2. Chronik", "Esra", "Nehemia", "Esther", "Hiob", "Psalm", "Sprüche",
           "Prediger", "Hohelied", "Jesaja", "Jeremia", "Klagelieder", "Hesekiel", "Daniel", "Hosea", "Joel", "Amos",
           "Obadja", "Jona", "Micha", "Nahum", "Habakuk", "Zephanja", "Haggai", "Sacharja", "Maleachi",
           "Matthäus", "Markus", "Lukas", "Johannes", "Apostelgeschichte", "Römer", "1. Korinther", "2. Korinther",
           "Galater", "Epheser", "Philipper", "Kolosser", "1. Thessalonicher", "2. Thessalonicher", "1. Timotheus",
           "2. Timotheus", "Titus", "Philemon", "Hebräer", "Jakobus", "1. Petrus", "2. Petrus", "1. Johannes",
           "2. Johannes", "3. Johannes", "Judas", "Offenbarung"]
ENGLISCH = ["Genesis", "Exodus", "Leviticus", "Numbers", "Deuteronomy", "Joshua", "Judges", "Ruth", "1 Samuel", "2 Samuel",
            "1 Kings", "2 Kings", "1 Chronicles", "2 Chronicles", "Ezra", "Nehemiah", "Esther", "Job", "Psalm", "Proverbs",
            "Ecclesiastes", "Song of Solomon", "Isaiah", "Jeremiah", "Lamentations", "Ezekiel", "Daniel", "Hosea", "Joel", "Amos",
            "Obadiah", "Jonah", "Micah", "Nahum", "Habakkuk", "Zephaniah", "Haggai", "Zechariah", "Malachi",
            "Matthew", "Mark", "Luke", "John", "Acts", "Romans", "1 Corinthians", "2 Corinthians",
            "Galatians", "Ephesians", "Philippians", "Colossians", "1 Thessalonians", "2 Thessalonians", "1 Timothy",
            "2 Timothy", "Titus", "Philemon", "Hebrews", "James", "1 Peter", "2 Peter", "1 John", "2 John", "3 John", "Jude", "Revelation"]

# Text ab Zeile 100 in Buecher teilen
VERSE = {}   # (buchindex, kapitel, vers) -> text
buch = -1
puffer = []
def _ablegen(buch, text):
    text = re.sub(r"\s+", " ", text)
    for m in re.finditer(r"(\d+):(\d+) (.*?)(?=\s\d+:\d+ |$)", text):
        VERSE[(buch, int(m.group(1)), int(m.group(2)))] = m.group(3).strip()
titel_rest = list(TITEL)
for z in zeilen[100:]:
    s = z.strip()
    if titel_rest and s == titel_rest[0]:
        if buch >= 0: _ablegen(buch, " ".join(puffer))
        buch += 1; titel_rest.pop(0); puffer = []
        continue
    if s.startswith("*** END OF"):
        break
    puffer.append(s)
if buch >= 0: _ablegen(buch, " ".join(puffer))

def stelle_en(stelle):
    m = re.match(r"(.+?)\s+(\d+),([\d.\-]+)$", stelle.strip())
    b = DEUTSCH.index(m.group(1))
    return f"{ENGLISCH[b]} {m.group(2)}:{m.group(3).replace('.', ',')}"

def kjv(stelle):
    m = re.match(r"(.+?)\s+(\d+),([\d.\-]+)$", stelle.strip())
    b = DEUTSCH.index(m.group(1)); kap = int(m.group(2))
    teile = []
    for teil in m.group(3).split("."):
        if "-" in teil:
            x, y = (int(v) for v in teil.split("-"))
        else:
            x = y = int(teil)
        t = " ".join(VERSE[(b, kap, v)] for v in range(x, y + 1))
        teile.append(t)
    return " … ".join(teile)

if __name__ == "__main__":
    import sys; sys.stdout.reconfigure(encoding="utf-8")
    print(len(VERSE), "Verse")
    for s in ["Psalm 23,1-3", "Johannes 3,16", "Jesaja 41,10", "Psalm 13,2.6", "Offenbarung 21,4"]:
        print(stelle_en(s), "|", kjv(s))

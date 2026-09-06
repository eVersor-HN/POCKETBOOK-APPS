# -*- coding: utf-8 -*-
"""Luther 1912 (gemeinfrei) als Versindex, gleiche Schnittstelle wie kjv.py:
luther("Psalm 23,1-3") -> Text. Quelle: luther1912_roh/GermanLuther1912Bible.xml
(Beblia Holy-Bible-XML-Format, Buecher 1..66 in kanonischer Reihenfolge)."""
import re, os, html
HIER = os.path.dirname(os.path.abspath(__file__))
from kjv import DEUTSCH

VERSE = {}
_xml = open(os.path.join(HIER, "luther1912_roh", "GermanLuther1912Bible.xml"), encoding="utf-8").read()
for bm in re.finditer(r'<book number="(\d+)">(.*?)</book>', _xml, re.S):
    b = int(bm.group(1)) - 1
    for cm in re.finditer(r'<chapter number="(\d+)">(.*?)</chapter>', bm.group(2), re.S):
        k = int(cm.group(1))
        for vm in re.finditer(r'<verse number="(\d+)">(.*?)</verse>', cm.group(2), re.S):
            VERSE[(b, k, int(vm.group(1)))] = html.unescape(vm.group(2)).strip()


def luther(stelle):
    m = re.match(r"(.+?)\s+(\d+),([\d.\-]+)$", stelle.strip())
    b = DEUTSCH.index(m.group(1)); kap = int(m.group(2))
    teile = []
    for teil in m.group(3).split("."):
        x, y = (int(v) for v in teil.split("-")) if "-" in teil else (int(teil), int(teil))
        teile.append(" ".join(VERSE[(b, kap, v)] for v in range(x, y + 1)))
    return " … ".join(teile)


if __name__ == "__main__":
    import sys; sys.stdout.reconfigure(encoding="utf-8")
    print(len(VERSE), "Verse")
    for s in ["Psalm 23,1", "Psalm 3,6", "Psalm 51,12", "Jesaja 9,5", "Nehemia 4,8", "Prediger 5,9", "Johannes 3,16", "Psalm 8,2", "Psalm 13,2-3.6"]:
        print(s, "|", luther(s))

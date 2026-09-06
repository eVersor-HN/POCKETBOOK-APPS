# -*- coding: utf-8 -*-
"""Zeichnet die Symbole fuer die Apps im Anwendungsmenue.

Wie die Firmware Symbole findet, steht in der Datei
/system/config/desktop/view.json auf dem Geraet selbst: Eigene Programme
werden dort unter einem Schluessel mit dem Vorsatz »U_« eingetragen, mit
Titel, Symbol und Symbol-fuer-ausgewaehlt. Ohne diesen Eintrag baut die
Firmware aus dem Dateinamen einen Uebersetzungsschluessel, findet ihn nicht
und zeigt ihn roh an - daher das »@« vor dem Namen.

Gezeichnet wird schwarz auf weiss in klaren Formen: Auf E-Ink und in
Symbolgroesse verschwindet alles Zarte. Damit die Symbole in jeder Groesse
sauber aussehen, entsteht jedes zuerst in vierfacher Aufloesung und wird
dann verkleinert.

    python symbole.py [--groesse 96]
    python symbole.py --probe     jedes Symbol in einer anderen Groesse,
                                  um am Geraet die richtige zu finden
"""
import os, sys

HIER = os.path.dirname(os.path.abspath(__file__))
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
from PIL import Image, ImageDraw, ImageOps, ImageFont


def font(bold=True, size=24):
    """Eine fette Schrift fuer die wenigen Buchstaben in Symbolen; nimmt,
    was das System hat, und faellt sonst auf die eingebaute zurueck."""
    for name in ("DejaVuSans-Bold.ttf", "arialbd.ttf", "LiberationSans-Bold.ttf",
                 "C:/Windows/Fonts/arialbd.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            continue
    return ImageFont.load_default()

ZIEL = os.path.join(HIER, "fertig", "icons")
RASTER = 96     # Alle Zeichnungen sind in diesem Raster angelegt
UEBER = 4       # Ueberabtastung: erst gross zeichnen, dann verkleinern

# Groessen fuer den Versuch am Geraet. Acht Apps, acht Groessen - so sagt ein
# einziger Absteck-Zyklus, welche die Firmware erwartet.
PROBE = {"Kontakte": 48, "Einkauf": 64, "Notizen": 80, "Kalender": 96,
         "Vorrat": 112, "Suche": 144, "Takt": 160}

# Laut Erfahrungsberichten nimmt die Firmware 8-Bit-BMP bis 128 x 128 an,
# sicher erprobt sind 106 breit und 128 hoch. 96 liegt bequem darunter.
STANDARD = 80


class Skala:
    """Reicht Zeichenbefehle vergroessert an PIL weiter.

    So bleiben die Zeichnungen unten im bequemen 96er-Raster stehen, waehrend
    tatsaechlich vierfach so gross gezeichnet wird.
    """

    def __init__(self, zeichner, faktor):
        self.z, self.f = zeichner, faktor

    def _p(self, xy):
        return [v * self.f for v in xy]

    def __getattr__(self, name):
        fn = getattr(self.z, name)

        def aufruf(xy, *a, **k):
            if "width" in k:
                k["width"] = max(1, k["width"] * self.f)
            if "radius" in k:
                k["radius"] = k["radius"] * self.f
            return fn(self._p(xy), *a, **k)
        return aufruf


def leer():
    k = RASTER * UEBER
    b = Image.new("L", (k, k), 255)
    return b, Skala(ImageDraw.Draw(b), UEBER)


def rahmen(z, dick=4):
    z.rounded_rectangle([2, 2, RASTER - 3, RASTER - 3], radius=10, outline=0, width=dick)


def kontakte():
    b, z = leer(); rahmen(z)
    z.ellipse([36, 20, 60, 44], outline=0, width=4)             # Kopf
    z.arc([24, 46, 72, 90], 180, 360, fill=0, width=4)          # Schultern
    return b


def einkauf():
    b, z = leer(); rahmen(z)
    z.line([20, 26, 30, 26], fill=0, width=4)                   # Griff
    z.line([30, 26, 42, 66], fill=0, width=4)                   # Bogen zum Korb
    z.line([30, 34, 76, 34], fill=0, width=4)                   # Korb
    z.line([76, 34, 70, 60], fill=0, width=4)
    z.line([70, 60, 38, 60], fill=0, width=4)
    z.line([38, 60, 30, 34], fill=0, width=4)
    z.ellipse([38, 68, 48, 78], fill=0)                         # Raeder
    z.ellipse([60, 68, 70, 78], fill=0)
    return b


def notizen():
    b, z = leer(); rahmen(z)
    for i, y in enumerate((34, 46, 58, 70)):                    # Zeilen, letzte kurz
        z.line([24, y, 72 - (12 if i == 3 else 0), y], fill=0, width=4)
    return b


def kalender():
    b, z = leer(); rahmen(z)
    z.line([14, 36, RASTER - 15, 36], fill=0, width=4)          # Kopfleiste
    z.line([32, 14, 32, 26], fill=0, width=5)                   # Ringe
    z.line([64, 14, 64, 26], fill=0, width=5)
    for y in (48, 64):
        for x in (26, 44, 62):
            z.rectangle([x, y, x + 10, y + 8], fill=0)
    return b


def vorrat():
    b, z = leer(); rahmen(z)
    z.line([14, 44, RASTER - 15, 44], fill=0, width=4)          # Regalbretter
    z.line([14, 68, RASTER - 15, 68], fill=0, width=4)
    for y in (26, 50):                                          # Glaeser
        for x in (24, 42, 60):
            z.rectangle([x, y, x + 12, y + 16], outline=0, width=3)
    return b


def rechner():
    b, z = leer(); rahmen(z)
    z.rectangle([22, 20, 74, 34], outline=0, width=3)           # Anzeige
    for y in (44, 58, 72):                                      # Tasten
        for x in (24, 42, 60):
            z.rectangle([x, y, x + 12, y + 10], fill=0)
    return b


def suche():
    b, z = leer(); rahmen(z)
    z.ellipse([24, 22, 62, 60], outline=0, width=5)             # Lupe
    z.line([58, 56, 76, 76], fill=0, width=6)                   # Griff
    return b


def takt():
    """Herz im Umriss oben, die Pulslinie klar darunter."""
    b, z = leer(); rahmen(z)
    z.pieslice([28, 16, 50, 38], 180, 360, outline=0, width=5)
    z.pieslice([46, 16, 68, 38], 180, 360, outline=0, width=5)
    z.line([28, 28, 48, 56], fill=0, width=5)
    z.line([68, 28, 48, 56], fill=0, width=5)
    z.line([14, 72, 32, 72, 38, 62, 46, 82, 54, 66, 60, 72, 82, 72], fill=0, width=4)
    return b


def aufgaben():
    b, z = leer(); rahmen(z)
    for i, y in enumerate((24, 44, 64)):
        z.rectangle([20, y, 34, y + 14], outline=0, width=3)
        if i < 2:
            z.line([23, y + 7, 27, y + 11, 32, y + 3], fill=0, width=3)
        z.line([42, y + 7, 76, y + 7], fill=0, width=4)
    return b


def timer():
    b, z = leer(); rahmen(z)
    z.ellipse([24, 24, 72, 72], outline=0, width=4)
    z.line([48, 48, 48, 30], fill=0, width=4)
    z.line([48, 48, 62, 56], fill=0, width=4)
    z.line([42, 14, 54, 14], fill=0, width=4)
    return b


def umrechner():
    b, z = leer(); rahmen(z)
    z.line([22, 36, 72, 36], fill=0, width=4)
    z.polygon([72, 26, 84, 36, 72, 46], fill=0)
    z.line([24, 60, 74, 60], fill=0, width=4)
    z.polygon([24, 50, 12, 60, 24, 70], fill=0)
    return b


def medikamente():
    b, z = leer(); rahmen(z)
    z.rounded_rectangle([18, 40, 78, 56], radius=8, outline=0, width=4)
    z.line([48, 40, 48, 56], fill=0, width=4)
    z.rectangle([18, 40, 48, 56], fill=0)
    z.rectangle([60, 14, 70, 34], fill=0)
    z.rectangle([55, 19, 75, 29], fill=0)
    return b


def notfall():
    b, z = leer(); rahmen(z)
    z.rectangle([40, 18, 56, 78], fill=0)
    z.rectangle([18, 40, 78, 56], fill=0)
    return b


def haushalt():
    b, z = leer(); rahmen(z)
    z.ellipse([22, 30, 54, 62], outline=0, width=4)
    z.ellipse([42, 36, 74, 68], outline=0, width=4)
    z.line([30, 46, 46, 46], fill=0, width=3)
    return b


def logbuch():
    b, z = leer(); rahmen(z)
    z.rectangle([24, 18, 72, 78], outline=0, width=4)
    z.line([24, 18, 24, 78], fill=0, width=8)
    for y in (34, 46, 58):
        z.line([36, y, 62, y], fill=0, width=3)
    return b


def karten():
    b, z = leer(); rahmen(z)
    z.rectangle([30, 30, 80, 66], fill=255, outline=0, width=4)
    z.rectangle([16, 22, 66, 58], fill=255, outline=0, width=4)
    z.text((30, 30), "?", fill=0, font=font(True, 24 * UEBER))
    return b


def morse():
    b, z = leer(); rahmen(z)
    z.ellipse([16, 30, 28, 42], fill=0)
    z.rectangle([36, 30, 64, 42], fill=0)
    z.ellipse([72, 30, 84, 42], fill=0)
    z.rectangle([16, 54, 44, 66], fill=0)
    z.ellipse([52, 54, 64, 66], fill=0)
    z.rectangle([72, 54, 84, 66], fill=0)
    return b


def sonne():
    import math
    b, z = leer(); rahmen(z)
    z.ellipse([34, 34, 62, 62], outline=0, width=4)
    for i in range(8):
        a = i * math.pi / 4
        z.line([48 + 20 * math.cos(a), 48 + 20 * math.sin(a), 48 + 30 * math.cos(a), 48 + 30 * math.sin(a)], fill=0, width=4)
    return b


def garten():
    b, z = leer(); rahmen(z)
    z.line([48, 78, 48, 40], fill=0, width=4)
    z.ellipse([20, 28, 48, 48], outline=0, width=4)
    z.ellipse([48, 20, 76, 40], outline=0, width=4)
    z.line([18, 78, 78, 78], fill=0, width=4)
    return b


def rezepte():
    b, z = leer(); rahmen(z)
    z.rounded_rectangle([22, 40, 74, 74], radius=6, outline=0, width=4)
    z.line([14, 46, 82, 46], fill=0, width=4)
    z.line([38, 40, 38, 18], fill=0, width=4)
    z.ellipse([32, 10, 44, 22], fill=0)
    return b


def pruefplan():
    b, z = leer(); rahmen(z)
    z.rectangle([22, 20, 74, 78], outline=0, width=4)
    z.rectangle([38, 14, 58, 26], fill=0)
    z.line([32, 48, 42, 58, 64, 36], fill=0, width=5)
    return b


def spiele():
    b, z = leer(); rahmen(z)
    z.rounded_rectangle([22, 22, 74, 74], radius=8, outline=0, width=4)
    for x, y in ((34, 34), (62, 34), (48, 48), (34, 62), (62, 62)):
        z.ellipse([x - 5, y - 5, x + 5, y + 5], fill=0)
    return b


def woerter():
    b, z = leer(); rahmen(z)
    z.text((16, 26), "A", fill=0, font=font(True, 30 * UEBER))
    z.line([44, 60, 56, 60], fill=0, width=4)
    z.line([62, 60, 74, 60], fill=0, width=4)
    return b


def glaube():
    b, z = leer(); rahmen(z)
    z.rectangle([43, 14, 53, 82], fill=0)
    z.rectangle([24, 32, 72, 42], fill=0)
    return b


def hilfe():
    b, z = leer(); rahmen(z)
    z.text((28, 14), "?", fill=0, font=font(True, 44 * UEBER))
    return b


SYMBOLE = {
    "Kontakte": kontakte, "Einkauf": einkauf, "Notizen": notizen,
    "Kalender": kalender, "Vorrat": vorrat, "Suche": suche, "Takt": takt,
    "Aufgaben": aufgaben, "Timer": timer, "Umrechner": umrechner,
    "Medikamente": medikamente, "Notfall": notfall, "Haushalt": haushalt,
    "Logbuch": logbuch, "Karten": karten, "Morse": morse, "Sonne": sonne,
    "Garten": garten, "Rezepte": rezepte, "Pruefplan": pruefplan,
    "Spiele": spiele, "Woerter": woerter, "Glaube": glaube,
    "Hilfe": hilfe,
}


def bild(name, groesse):
    gross = SYMBOLE[name]()
    return gross.resize((groesse, groesse), Image.LANCZOS)


def main():
    groesse = STANDARD
    if "--groesse" in sys.argv:
        groesse = int(sys.argv[sys.argv.index("--groesse") + 1])
    probe = "--probe" in sys.argv

    os.makedirs(ZIEL, exist_ok=True)
    for name in SYMBOLE:
        g = PROBE[name] if probe else groesse
        b = bild(name, g)
        b.save(os.path.join(ZIEL, f"{name}.bmp"), "BMP")
        # Ausgewaehlt wird invertiert dargestellt, wie bei den Systemsymbolen
        ImageOps.invert(b).save(os.path.join(ZIEL, f"{name}_aus.bmp"), "BMP")
        print(f"   {name:12} {g:>4} px   "
              f"{os.path.getsize(os.path.join(ZIEL, name + '.bmp')):>6} Byte")
    print(f"\n{len(SYMBOLE)*2} Dateien in {ZIEL}")
    if probe:
        print("Versuchslauf: jedes Symbol in einer anderen Groesse.")


if __name__ == "__main__":
    main()

# Werkzeugkette für die Bibelworte der App »Glaube«

Veröffentlichte Fassung (Luther 1912, gemeinfrei), läuft aus dem Repository:

    python glaube_daten_schreiben.py --luther   # deutsche Texte aus luther1912_roh/, englische aus stellen_final.json
    python ../glaube_daten.py                    # schreibt ../daten/glaube/*.txt

Dazu werden gebraucht: `luther1912_roh/GermanLuther1912Bible.xml` (Beblia,
Holy-Bible-XML-Format) und `kjv.txt` (Project Gutenberg Nr. 10); beide sind
gemeinfrei und liegen wegen ihrer Größe nicht im Repository. Herunterladen
und an diese Stellen legen. `stellen_final.json` enthält die 592 Stellen mit
Kategorie, Thema, deutscher und englischer Stellenangabe und dem Text der
King James Version; `psalmen_gebete_en.json` die englischen Psalmgebete.

Private Fassung (Schlachter 2000 aus einem gekauften EPUB). Diese Kette
liegt nicht im Repository, weil ihre Dateien Text der geschützten
Übersetzung enthalten; hier nur zur Dokumentation:

    python stellen_holen.py          # zieht jede Stelle aus stellen.py wörtlich aus
                                     # schlachter2000.txt und kjv.txt
    python glaube_bauen.py           # manuelle Korrekturen, Titel weg, -> bibel_final.json
    python glaube_daten_schreiben.py # ohne --luther: Schlachter; schreibt nebenbei
                                     # stellen_final.json und psalmen_gebete_en.json neu
    python ../glaube_daten.py

Neue Stellen für die veröffentlichte Fassung: in stellen_final.json
eintragen (Kategorie, Thema, Stelle, Stelle_en, en aus kjv.py), dann die
beiden Befehle oben. Gebete stehen in ../gebete_daten.py und ../gebete_mehr.py (mehrere Gebete zu
einem Titel).

# -*- coding: utf-8 -*-
"""Legt die Startdaten fuer die Apps an, die welche brauchen.

    daten/karten/<Satz>.txt   Karteikarten aus den Quizfragen: Frage<Tab>Antwort
    daten/rezepte.txt         Vorratsrezepte fuer die Rezepte-App
    daten/woerter_de.txt      Wortliste fuer »Wörter raten«
    daten/woerter_en.txt      dasselbe auf Englisch

Alles landet in skripte/apps/daten und wird von aufs_geraet.py nach
D:\\Daten kopiert - vorhandene Dateien auf dem Geraet bleiben unangetastet,
damit eigene Aenderungen nicht ueberschrieben werden.

    python daten_bauen.py
"""
import os, sys, re

HIER = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HIER), "spiele"))
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

DATEN = os.path.join(HIER, "daten")
KARTEN = os.path.join(DATEN, "karten")

UMLAUT = [("Kaelte", "Kälte"), ("Waenden", "Wänden"), ("Wildkraeuter", "Wildkräuter"),
          ("Ueberlebens", "Überlebens"), ("Faehrte", "Fährte"), ("toetet", "tötet"),
          ("Maerchen", "Märchen"), ("Baeume", "Bäume"), ("Straeucher", "Sträucher"),
          ("Voegel", "Vögel"), ("Koerper", "Körper"), ("Kueche", "Küche"), ("fuer", "für"),
          ("ueber", "über"), ("Ueber", "Über"), ("Himmelskoerper", "Himmelskörper")]


def schreiben(pfad, zeilen):
    os.makedirs(os.path.dirname(pfad), exist_ok=True)
    tmp = pfad + ".neu"
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(zeilen) + "\n")
    os.replace(tmp, pfad)


def karten():
    import quiz_alle
    n_saetze = n_karten = 0
    for datei, titel, untertitel, fragen, rnd in quiz_alle.hefte():
        name = titel.replace("Quiz: ", "")
        for a, b in UMLAUT:
            name = name.replace(a, b)
        name = name.replace("/", "-").replace(":", "")
        zeilen = []
        for frage in fragen:
            q, richtig, falsch, erkl = frage[0], frage[1], frage[2], frage[3] if len(frage) > 3 else ""
            q = q.replace("\t", " ").strip()
            antwort = richtig.replace("\t", " ").strip()
            if erkl:
                antwort = f"{antwort}  —  {erkl.replace(chr(9), ' ').strip()}"
            zeilen.append(f"{q}\t{antwort}")
        schreiben(os.path.join(KARTEN, name + ".txt"), zeilen)
        n_saetze += 1
        n_karten += len(zeilen)
    print(f"Karteikarten: {n_saetze} Sätze, {n_karten} Karten in {KARTEN}")


REZEPTE = [
 ("Linsensuppe", "250 g Linsen, 1 Zwiebel, 2 Karotten, 1 Kartoffel, 1 EL Öl, 1 l Wasser, Salz, Essig",
  "Zwiebel und Gemüse klein schneiden, in Öl anschwitzen. Linsen und Wasser dazu, 40 Minuten köcheln. Mit Salz und einem Schuss Essig abschmecken.", "4"),
 ("Kartoffelsuppe", "800 g Kartoffeln, 1 Zwiebel, 2 Karotten, 1 l Wasser, Salz, Majoran",
  "Alles würfeln, mit Wasser aufkochen, 25 Minuten weich kochen, grob zerdrücken. Mit Salz und Majoran würzen.", "4"),
 ("Eintopf aus der Dose", "1 Dose Bohnen, 1 Dose Tomaten, 1 Zwiebel, 200 g Nudeln, Salz, Pfeffer",
  "Zwiebel anbraten, Tomaten und Bohnen samt Flüssigkeit dazu, mit Wasser auffüllen, Nudeln darin garen.", "4"),
 ("Pfannkuchen", "250 g Mehl, 3 Eier, 500 ml Milch, 1 Prise Salz, Öl",
  "Alles glatt rühren, 10 Minuten quellen lassen. In wenig Öl dünn ausbacken. Ohne Eier: 1 EL Mehl mehr und etwas Backpulver.", "4"),
 ("Haferbrei", "100 g Haferflocken, 500 ml Wasser, 1 Prise Salz, Zucker",
  "Haferflocken mit Wasser aufkochen, 5 Minuten rühren. Mit Salz, Zucker, Obst oder Marmelade.", "2"),
 ("Reispfanne", "250 g Reis, 1 Dose Mais, 1 Zwiebel, 2 Eier, 2 EL Öl, Salz",
  "Reis kochen. Zwiebel in Öl anbraten, Reis und Mais dazu, Eier darüber schlagen und stocken lassen.", "3"),
 ("Nudeln mit Tomatensoße", "400 g Nudeln, 1 Dose Tomaten, 1 Zwiebel, 1 Zehe Knoblauch, 2 EL Öl, Salz, Zucker",
  "Zwiebel und Knoblauch in Öl glasig dünsten, Tomaten dazu, 15 Minuten einkochen, mit Salz und einer Prise Zucker abschmecken. Nudeln kochen.", "4"),
 ("Bratkartoffeln", "800 g Kartoffeln, 1 Zwiebel, 3 EL Öl, Salz, Pfeffer",
  "Gekochte Kartoffeln in Scheiben schneiden, in heißem Öl knusprig braten, Zwiebel zum Schluss dazu.", "3"),
 ("Bohnensalat", "1 Dose Bohnen, 1 Zwiebel, 2 EL Essig, 2 EL Öl, Salz, Pfeffer",
  "Bohnen abgießen, Zwiebel fein würfeln, alles mit Essig, Öl, Salz und Pfeffer mischen. Eine Stunde ziehen lassen.", "3"),
 ("Thunfischnudeln", "400 g Nudeln, 1 Dose Thunfisch, 1 Zwiebel, 1 Dose Tomaten, 2 EL Öl",
  "Zwiebel anbraten, Tomaten dazu, kurz einkochen, Thunfisch unterheben. Über die gekochten Nudeln.", "4"),
 ("Grießbrei", "80 g Grieß, 500 ml Milch, 1 EL Zucker, 1 Prise Salz",
  "Milch mit Zucker und Salz aufkochen, Grieß einrühren, 2 Minuten köcheln, 5 Minuten quellen lassen.", "2"),
 ("Brot in der Pfanne", "300 g Mehl, 1 TL Salz, 1 TL Backpulver, 200 ml Wasser, 1 EL Öl",
  "Teig kneten, flache Fladen formen, in der trockenen oder leicht geölten Pfanne bei mittlerer Hitze je Seite 4 Minuten backen.", "4"),
 ("Kohleintopf", "500 g Weißkohl, 2 Kartoffeln, 1 Zwiebel, 1 Karotte, 1 l Wasser, Kümmel, Salz",
  "Kohl in Streifen, Gemüse würfeln, alles mit Wasser, Kümmel und Salz 30 Minuten kochen.", "4"),
 ("Erbsensuppe", "250 g getrocknete Erbsen, 1 Zwiebel, 2 Kartoffeln, 1 Karotte, 1,2 l Wasser, Salz, Majoran",
  "Erbsen über Nacht einweichen. Mit Gemüse und Wasser eine Stunde kochen, würzen.", "4"),
 ("Rührei mit Zwiebeln", "4 Eier, 1 Zwiebel, 1 EL Butter, Salz, Pfeffer",
  "Zwiebel in Butter glasig braten, verquirlte Eier dazu, bei kleiner Hitze stocken lassen.", "2"),
 ("Milchreis", "250 g Reis, 1 l Milch, 2 EL Zucker, 1 Prise Salz",
  "Reis in Milch mit Zucker und Salz aufkochen, bei kleiner Hitze 30 Minuten quellen lassen, öfter rühren.", "3"),
 ("Apfelkompott", "1 kg Äpfel, 100 ml Wasser, 2 EL Zucker, Zimt",
  "Äpfel schälen und würfeln, mit Wasser und Zucker 15 Minuten weich kochen, mit Zimt abschmecken. Hält gekühlt drei Tage.", "4"),
 ("Kartoffelpuffer", "800 g Kartoffeln, 1 Zwiebel, 2 Eier, 2 EL Mehl, Salz, Öl",
  "Kartoffeln und Zwiebel reiben, ausdrücken, mit Eiern, Mehl und Salz mischen. In Öl beidseitig goldbraun backen.", "4"),
]

WOERTER_DE = """
APFEL BIRNE KIRSCHE PFLAUME TRAUBE BANANE ZITRONE ORANGE MELONE ERDBEERE HIMBEERE NUSS
BROT BUTTER KÄSE MILCH HONIG ZUCKER SALZ PFEFFER MEHL NUDEL REIS KARTOFFEL ZWIEBEL KNOBLAUCH
TOMATE GURKE PAPRIKA BOHNE ERBSE LINSE KOHL MÖHRE SPINAT SALAT RADIESCHEN KÜRBIS
WASSER FEUER ERDE LUFT WIND REGEN SCHNEE NEBEL WOLKE DONNER BLITZ STURM FROST HAGEL SONNE MOND STERN
HAUS FENSTER TÜR DACH KELLER TREPPE ZIMMER KÜCHE GARTEN ZAUN MAUER BRUNNEN SCHEUNE HÜTTE ZELT
TISCH STUHL BETT SCHRANK LAMPE KERZE OFEN HERD SPIEGEL TEPPICH KISSEN DECKE VORHANG
MESSER GABEL LÖFFEL TELLER TASSE TOPF PFANNE FLASCHE EIMER KANNE SCHÜSSEL KORB SACK
HAMMER ZANGE SÄGE BOHRER NAGEL SCHRAUBE DRAHT SEIL KETTE SCHAUFEL SPATEN RECHEN AXT BEIL FEILE
WALD BAUM BLATT WURZEL ZWEIG RINDE MOOS FARN PILZ BLUME WIESE FELD ACKER WEG PFAD BACH FLUSS SEE TEICH
BERG TAL HÜGEL FELSEN HÖHLE UFER INSEL KÜSTE STRAND DÜNE MEER WELLE STROM QUELLE
HUND KATZE PFERD KUH SCHAF ZIEGE SCHWEIN HUHN GANS ENTE TAUBE HASE FUCHS WOLF BÄR HIRSCH REH
WILDSCHWEIN IGEL MAUS RATTE EULE ADLER FALKE RABE AMSEL MEISE SPATZ STORCH SCHWAN FISCH FORELLE KARPFEN
BIENE WESPE AMEISE KÄFER SCHMETTERLING SPINNE MÜCKE FLIEGE LIBELLE SCHNECKE WURM FROSCH KRÖTE
KOPF HAND FUSS ARM BEIN AUGE OHR NASE MUND ZAHN HAAR HERZ LUNGE MAGEN KNOCHEN HAUT FINGER
JACKE MANTEL HOSE HEMD KLEID ROCK SCHUH STIEFEL MÜTZE HUT SCHAL HANDSCHUH SOCKE GÜRTEL KNOPF
BUCH SEITE BRIEF PAPIER STIFT TINTE KARTE BILD RAHMEN UHR KOMPASS FERNGLAS LATERNE FUNKGERÄT
STRASSE BRÜCKE TURM KIRCHE SCHULE MARKT BAHNHOF HAFEN DORF STADT BURG SCHLOSS MÜHLE
WAGEN RAD FAHRRAD SCHIFF BOOT ZUG FLUGZEUG ANKER SEGEL RUDER MOTOR TANK
ARZT BAUER BÄCKER SCHMIED JÄGER FISCHER LEHRER KOCH MÜLLER SCHNEIDER GÄRTNER FÖRSTER
MORGEN MITTAG ABEND NACHT WOCHE MONAT JAHR FRÜHLING SOMMER HERBST WINTER STUNDE MINUTE
FREUDE ANGST MUT RUHE KRAFT GEDULD HOFFNUNG GLÜCK TRAUM LIED SPIEL TANZ FEST GESCHENK
VORRAT NOTFALL RETTUNG HILFE VERBAND PFLASTER SCHERE PINZETTE DECKE TASCHENLAMPE BATTERIE RADIO
KOHLE HOLZ ASCHE RAUCH GLUT FUNKE ZÜNDHOLZ FEUERZEUG STAHL EISEN KUPFER GOLD SILBER STEIN SAND LEHM
GLAS TON WOLLE LEDER STOFF FADEN NADEL KNOTEN NETZ FALLE KÖDER ANGEL SPEER BOGEN PFEIL SCHILD
""".split()

WOERTER_EN = """
APPLE PEAR CHERRY PLUM GRAPE BANANA LEMON ORANGE MELON STRAWBERRY RASPBERRY WALNUT
BREAD BUTTER CHEESE MILK HONEY SUGAR SALT PEPPER FLOUR NOODLE RICE POTATO ONION GARLIC
TOMATO CUCUMBER PEPPER BEAN PEA LENTIL CABBAGE CARROT SPINACH LETTUCE RADISH PUMPKIN
WATER FIRE EARTH AIR WIND RAIN SNOW FOG CLOUD THUNDER LIGHTNING STORM FROST HAIL SUN MOON STAR
HOUSE WINDOW DOOR ROOF CELLAR STAIRS ROOM KITCHEN GARDEN FENCE WALL WELL BARN CABIN TENT
TABLE CHAIR BED CUPBOARD LAMP CANDLE OVEN STOVE MIRROR CARPET PILLOW BLANKET CURTAIN
KNIFE FORK SPOON PLATE CUP POT PAN BOTTLE BUCKET JUG BOWL BASKET SACK
HAMMER PLIERS SAW DRILL NAIL SCREW WIRE ROPE CHAIN SHOVEL SPADE RAKE AXE HATCHET FILE
FOREST TREE LEAF ROOT BRANCH BARK MOSS FERN MUSHROOM FLOWER MEADOW FIELD PATH BROOK RIVER LAKE POND
MOUNTAIN VALLEY HILL ROCK CAVE SHORE ISLAND COAST BEACH DUNE OCEAN WAVE CURRENT SPRING
DOG CAT HORSE COW SHEEP GOAT PIG CHICKEN GOOSE DUCK PIGEON HARE FOX WOLF BEAR DEER
BOAR HEDGEHOG MOUSE RAT OWL EAGLE FALCON RAVEN BLACKBIRD SPARROW STORK SWAN FISH TROUT CARP
BEE WASP ANT BEETLE BUTTERFLY SPIDER MOSQUITO FLY DRAGONFLY SNAIL WORM FROG TOAD
HEAD HAND FOOT ARM LEG EYE EAR NOSE MOUTH TOOTH HAIR HEART LUNG STOMACH BONE SKIN FINGER
JACKET COAT TROUSERS SHIRT DRESS SKIRT SHOE BOOT CAP HAT SCARF GLOVE SOCK BELT BUTTON
BOOK PAGE LETTER PAPER PENCIL INK MAP PICTURE FRAME CLOCK COMPASS BINOCULARS LANTERN RADIO
STREET BRIDGE TOWER CHURCH SCHOOL MARKET STATION HARBOUR VILLAGE TOWN CASTLE PALACE MILL
WAGON WHEEL BICYCLE SHIP BOAT TRAIN PLANE ANCHOR SAIL OAR ENGINE TANK
DOCTOR FARMER BAKER SMITH HUNTER FISHER TEACHER COOK MILLER TAILOR GARDENER FORESTER
MORNING NOON EVENING NIGHT WEEK MONTH YEAR SPRING SUMMER AUTUMN WINTER HOUR MINUTE
JOY FEAR COURAGE CALM STRENGTH PATIENCE HOPE LUCK DREAM SONG GAME DANCE FEAST GIFT
SUPPLY EMERGENCY RESCUE HELP BANDAGE PLASTER SCISSORS TWEEZERS FLASHLIGHT BATTERY
COAL WOOD ASH SMOKE EMBER SPARK MATCH LIGHTER STEEL IRON COPPER GOLD SILVER STONE SAND CLAY
GLASS WOOL LEATHER CLOTH THREAD NEEDLE KNOT NET TRAP BAIT HOOK SPEAR BOW ARROW SHIELD
""".split()


def main():
    karten()
    schreiben(os.path.join(DATEN, "rezepte.txt"), ["\t".join(r) for r in REZEPTE])
    print(f"Rezepte: {len(REZEPTE)}")
    de = sorted(set(WOERTER_DE)); en = sorted(set(WOERTER_EN))
    schreiben(os.path.join(DATEN, "woerter_de.txt"), de)
    schreiben(os.path.join(DATEN, "woerter_en.txt"), en)
    print(f"Wörter: {len(de)} deutsch, {len(en)} englisch")


if __name__ == "__main__":
    main()

# -*- coding: utf-8 -*-
"""Release auf GitHub anlegen und aeltere Releases verstecken.

    python veroeffentlichen.py v1.0.0 [--notizen DATEI]

Vorher: bauen.sh, symbole.py, glaube_daten.py, paketieren.py. Das Skript
haengt die drei Zips aus paket/ an, veroeffentlicht das Release und setzt
alle bisherigen Releases des Repositories auf Entwurf (draft), damit nur das
neueste sichtbar bleibt. Braucht die GitHub-Kommandozeile (gh, angemeldet).
"""
import os, sys, json, subprocess

HIER = os.path.dirname(os.path.abspath(__file__))
PAKET = os.path.join(HIER, "paket")
REPO = "eVersor-HN/POCKETBOOK-APPS"


def gh(*args, eingabe=None):
    r = subprocess.run(["gh", *args], capture_output=True, text=True, encoding="utf-8", input=eingabe)
    if r.returncode:
        sys.exit(f"gh {' '.join(args[:3])} ...: {r.stderr.strip()}")
    return r.stdout


def main():
    if len(sys.argv) < 2 or not sys.argv[1].startswith("v"):
        print(__doc__); return 1
    tag = sys.argv[1]
    v = tag[1:]
    DATEIEN = [f"POCKETBOOK-APPS-{v}-de.zip", f"POCKETBOOK-APPS-{v}-en.zip", f"POCKETBOOK-APPS-{v}-scripts.zip"]
    notizen = sys.argv[sys.argv.index("--notizen") + 1] if "--notizen" in sys.argv else None
    for f in DATEIEN:
        if not os.path.isfile(os.path.join(PAKET, f)):
            sys.exit(f"fehlt: paket/{f} (zuerst paketieren.py)")

    alte = json.loads(gh("api", f"repos/{REPO}/releases", "--paginate"))
    befehl = ["release", "create", tag, "--repo", REPO, "--title", f"POCKETBOOK-APPS {tag}", "--latest"]
    befehl += ["--notes-file", notizen] if notizen else ["--generate-notes"]
    befehl += [os.path.join(PAKET, f) for f in DATEIEN]
    print(gh(*befehl).strip())

    for r in alte:
        if r["tag_name"] == tag or r["draft"]:
            continue
        gh("api", "-X", "PATCH", f"repos/{REPO}/releases/{r['id']}", "-F", "draft=true")
        print(f"   auf Entwurf gesetzt: {r['tag_name']}")
    print(f"Sichtbar ist jetzt nur {tag}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

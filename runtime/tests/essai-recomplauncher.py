#!/usr/bin/env python3
"""Easy Setup, puis Play, comme RecompLauncher les fait (règles de son code : profile.rs fill/done_in, setup_state.rs).
Usage : essai-recomplauncher.py <recomplauncher.json> <WakfuRecomp[.exe]> <paquet du jeu> <mise à jour> <dossier d'essai>
Un .exe passe par Wine (WINEPREFIX du dossier d'essai). Vérifie : préparation -> `prepare.done` présent ; mise à jour sans la copie du
jeu (keeps_copy) ; témoin perdu -> remis. Le défaut de la v1.0.0 (témoin cherché ailleurs, Easy Setup sans fin) échoue ici."""
import json
import os
import pathlib
import shutil
import subprocess
import sys

fiche, programme, jeu, maj, essai = (pathlib.Path(a).resolve() for a in sys.argv[1:6])
p = json.loads(fiche.read_text(encoding="utf-8"))
windows = programme.suffix == ".exe"
install, maison = essai / "install", essai / "maison"
data = install / "recompdata"
for d in (install, maison, data):
    d.mkdir(parents=True, exist_ok=True)
shutil.copy(programme, install / programme.name)
env = dict(os.environ, RECOMPLAUNCHER="1", RECOMPLAUNCHER_VERSION="0.95.0-beta.2", WINEDEBUG="-all",
           WINEDLLOVERRIDES="winedbg.exe=d")   # XenosRecomp plante sur des shaders jamais utilisés : sans débogueur qui attend
if windows:
    env["WINEPREFIX"] = str(essai / "wine")
    subprocess.run(["wineboot", "-i"] if shutil.which("wineboot") else ["/usr/lib/wine/wine64", "wineboot", "-i"], env=env, capture_output=True)
    utilisateur = next(u for u in (essai / "wine/drive_c/users").iterdir() if u.name != "Public")
    lieux = {"{local}": utilisateur / "AppData/Local", "{config}": utilisateur / "AppData/Roaming"}
else:
    env.update(HOME=str(maison), XDG_DATA_HOME=str(maison / ".local/share"), XDG_CONFIG_HOME=str(maison / ".config"))
    lieux = {"{local}": maison / ".local/share", "{config}": maison / ".config"}
lieux |= {"{data}": data, "{install}": install}
montre = lambda c: "Z:" + str(c).replace("/", "\\") if windows else str(c)
env["RECOMPLAUNCHER_DATA"] = montre(data)


def chemin(t):
    for k, v in lieux.items():
        t = t.replace(k, str(v))
    return pathlib.Path(t)


def dossier(l):   # premier dont `if` existe, sinon celui sans `if`
    return chemin(next((e for e in l if "if" in e and chemin(e["if"]).exists()), next((e for e in l if "if" not in e), l[0]))["path"])


def preparer(avec_copie):
    args = [a.replace("{input:game}", montre(jeu)).replace("{input:update}", montre(maj))
            for a in p["prepare"]["args"] if avec_copie or "{input:game}" not in a]
    lance = (["/usr/lib/wine/wine64"] if windows else []) + [str(install / programme.name)]
    r = subprocess.run(lance + args, env=env, cwd=install, capture_output=True, text=True, errors="replace")
    if r.returncode:
        print(r.stdout[-1500:], r.stderr[-500:])
    return r.returncode


echecs = 0


def attendu(nom, ok):
    global echecs
    echecs += not ok
    print(("OK    " if ok else "ÉCHEC ") + nom, flush=True)


done = [chemin(d) for d in p["prepare"]["done"]]
attendu("chemins de prepare.done sous {data} ou {install}", all(d.startswith(("{data}", "{install}")) for d in p["prepare"]["done"]))
# Cloud limité à 95 Mo : jamais le dossier de données entier (captures, journaux, copies de secours)
attendu("saves : sauvegardes et réglages seulement", all(d.rsplit("/", 1)[1] in ("content", "profile", "profile2", "succes.txt", "config.toml") for d in p["saves"]))
attendu("préparation : code 0", preparer(True) == 0)
attendu("préparation : prepare.done écrit", all(d.exists() for d in done))
attendu("folders.game : jeu gardé trouvé", (dossier(p["folders"]["game"]) / "patched").is_dir())
for d in done:
    d.unlink(missing_ok=True)
attendu("sans la copie, déjà compilé : code 0", preparer(False) == 0)
attendu("sans la copie, déjà compilé : prepare.done remis", all(d.exists() for d in done))


# Jouer (`start`, sans argument) : fenêtre du lanceur par défaut, jeu tout de suite avec passer_par_lanceur = false. Le jeu s'arrête
# seul (WAKFU_STOP_AT_SWAP) ; la fenêtre est pilotée par ses captures. Demande un écran (DISPLAY) et Vulkan.
def jouer(**plus):
    lance = (["/usr/lib/wine/wine64"] if windows else []) + [str(install / programme.name)]
    r = subprocess.run(lance, env=dict(env, WAKFU_STOP_AT_SWAP="300", WAKFU_SKIP_VIDEOS="1", **plus), cwd=install, capture_output=True, text=True,
                       errors="replace", timeout=300)
    return r.returncode


if os.environ.get("DISPLAY"):
    donnees = lieux["{config}"] / "WakfuRecomp" if windows else lieux["{local}"] / "wakfu-recomp/userdata"
    journal, captures = donnees / "journal.log", essai / "captures"
    joue = lambda: journal.exists() and "[arret]" in journal.read_text(encoding="utf-8", errors="replace")
    journal.unlink(missing_ok=True)
    rc = jouer(WAKFURECOMP_CAPTURE=montre(captures), WAKFURECOMP_CAPTURE_REEL="1", WAKFURECOMP_CAPTURE_INSTALLE="1", WAKFURECOMP_CAPTURE_JOUER="1")
    attendu("Jouer, par défaut : fenêtre du lanceur, puis jeu, code 0", rc == 0 and joue() and any("25-jeu" in c.name for c in captures.glob("*.png")))
    config = donnees / "config.toml"
    texte = config.read_text(encoding="utf-8")
    attendu("option passer_par_lanceur écrite", "passer_par_lanceur = true" in texte)
    config.write_text(texte.replace("passer_par_lanceur = true", "passer_par_lanceur = false"), encoding="utf-8")
    journal.unlink()
    vides = essai / "captures-2"
    rc = jouer(WAKFURECOMP_CAPTURE=montre(vides))
    attendu("Jouer, passer_par_lanceur = false : jeu tout de suite, code 0", rc == 0 and joue() and not vides.exists())
sys.exit(echecs > 0)

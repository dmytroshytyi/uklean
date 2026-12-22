# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les frontières de la grammaire et la vérification Lean."""
from base64 import b64decode
import os
from pathlib import Path
import re
import shlex
from subprocess import run
import sys
from tempfile import TemporaryDirectory

app = sys.argv[1] if len(sys.argv) > 1 else "build/uklean"

texte = "Прийняти пакет IPv4, якщо TTL від 2 до 255 і довжина від 20 до 1500 байтів."
autre = texte.replace("від 2 до", "від 3 до")


def produire(option, source=texte, valide=True, *suite):
    args = ["semantique", "--auto"] if option == "auto" else ["politique", option, *suite]
    r = run([app, *args], input=source, text=True, capture_output=True, timeout=60)
    if valide:
        assert r.returncode == 0 and r.stdout, (option, r.stderr)
    else:
        assert r.returncode in (2, 3) and not r.stdout, (option, r.stdout)
    return r.stdout


def lean(module, valide=True):
    r = run(["lean", "--stdin", "-DwarningAsError=true"], input=module,
            text=True, capture_output=True, timeout=60)
    assert (r.returncode == 0) == valide, (r.stdout, r.stderr)
    return r.stdout


formes = produire("traduire").splitlines()
assert len(formes) == 4 and formes[0] == texte
for phrase in formes:
    assert produire("traduire", phrase + "\r\n").splitlines() == formes
    produire("traduire", phrase + "\n#eval 0", False)
for faute in ("", "256", "002", "-1", "42949672960", "٢"):
    produire("lean", texte.replace("від 2 до", f"від {faute} до"), False)
produire("lean", texte.replace("1500", "19"), False)
produire("lean", texte + "\0", False)
module = produire("lean")
assert produire("auto") == module
assert formes[3] in module
assert lean(module).replace('"', "").splitlines() == formes[:3]
print("Lectures ukrainienne, française, anglaise et Lean vérifiées.")

for avant, apres in [
    ("⟨2, 255, 20, 1500⟩", "⟨3, 255, 20, 1500⟩"),
    ("source_politique : List UInt8 := [208,", "source_politique : List UInt8 := [209,"),
    ('def extrait : List (String × String × String) := [("прийняти", "прийняти", "v")',
     'def extrait : List (String × String × String) := [("прийняти", "прийняти", "z")'),
]:
    assert module.count(avant) == 1
    lean(module.replace(avant, apres), False)
print("Octet, arbre et rôle lexical altérés refusés par Lean.")

for v1, v2, attendu in [
    (texte, texte, "Politiques équivalentes."),
    (texte, autre, "v2 est un raffinement strict de v1."),
    (autre, texte, "v1 est un raffinement strict de v2."),
    (autre, texte.replace("1500", "100"), "Politiques incomparables."),
]:
    delta = produire("comparer", v1 + "\r\n" + v2)
    resultat = lean(delta)
    assert attendu in resultat
    if v1 != v2:
        assert "Premier écart. TTL 2, longueur 20." in resultat
assert "TTL 3, longueur 101." in resultat
lean(delta.replace("temoin : Nat × Nat := (2, 20)", "temoin : Nat × Nat := (2, 21)"), False)
for faute in ("", texte, texte + "\n" + autre + "\n" + texte):
    produire("comparer", faute, False)
print("Équivalence, deux raffinements, incompatibilité et minimalité vérifiés.")

# Comparer directement des versions rédigées dans deux syntaxes différentes.
for i, version in enumerate(formes):
    suivante = formes[(i+1) % len(formes)]
    module = produire("comparer", version + "\n" + suivante)
    assert "theorem memesTextes" in module
    assert "Politiques équivalentes." in lean(module)
    assert f"def langue : Nat := {i}" in module
delta = produire("comparer", formes[1] + "\n" + formes[2].replace("1500", "1200"))
assert "theorem premiereDivergence" in delta
assert "Premier écart. TTL 2, longueur 1201." in lean(delta)
assert "def original : List UInt8 := [65," in delta
lean(delta.replace("def original : List UInt8 := [65,", "def original : List UInt8 := [66,", 1), False)
lean(delta.replace("def langue : Nat := 1", "def langue : Nat := 2", 1), False)
produire("comparer", formes[0] + "\n" + formes[3] + "\n#eval 0", False)
print("Origine, sens et premier désaccord de deux versions multilingues vérifiés.")

consigne = "Пропусти пакет IPv4, якщо TTL > 1 і довжина від 20 до 1500 байтів"
assert produire("proposer", consigne + " включно.") == texte + "\n"
assert produire("proposer", "Якщо 1 < TTL ≤ 255 та довжина 20–1500 байтів, то прийми пакет IPv4.") == texte + "\n"
assert "theorem lecture_politique" in produire("verifier", consigne + " включно.\n" + texte)
produire("verifier", consigne + " включно.\n" + autre, False)
for faute in ("", consigne, consigne + " і порт 443.", consigne + " або TCP.",
              consigne.replace("TTL > 1", "TTL до 10"), consigne.replace("TTL > 1", "TTL > 255"),
              consigne.replace("TTL > 1", "TTL < 0"), consigne.replace("TTL > 1", "TTL 1 байт"),
              consigne.replace("1500", "19"), consigne.replace("IPv4", "IPv6"),
              consigne + "\n#eval 0", "Не " + consigne, "ї"*1025):
    produire("proposer", faute, False)
ambigu = consigne.replace("Пропусти", "Прийняти")
r = run([app, "semantique", "--auto"], input=ambigu, text=True, capture_output=True, timeout=60)
assert r.returncode == 3 and not r.stdout and "Чи прийняти пакет IPv4" in r.stderr
question = produire("question", consigne)
assert "Чи прийняти пакет IPv4 з TTL = 2 і довжиною 1500" in lean(question)
assert "TTL = 8 і довжиною 20" in lean(produire("question", "Прийми пакет IPv4 з TTL до 8 та довжиною 20–30 байтів."))
with TemporaryDirectory() as dossier:
    d = Path(dossier)
    src, fichier = d/"source.txt", d/"choix.txt"
    src.write_text(consigne)
    page = run([sys.executable, "scripts/clarifier.py", src, "--uklean", app],
               capture_output=True, text=True, timeout=130, check=True).stdout
    liens = re.findall('base64,([^"]+)" download="decision-(oui|non).txt"', page)
    assert [r for _, r in liens] == ["oui", "non"] and "TTL = 2" in page
    for lien, choix in liens:
        decision = b64decode(lien, validate=True).decode()
        fichier.write_text(decision)
        preuve = produire("rejouer", consigne, True, fichier)
        assert ("def politique := v1" if choix == "oui" else "def politique := v2") in preuve
        produire("rejouer", consigne + ".", False, fichier)
        fichier.write_text(decision.replace("2 1500", "2 1499"))
        produire("rejouer", consigne, False, fichier)
    src.write_text(texte)
    fichier.write_text(autre)
    assert produire("comparer", "", True, src, fichier) == produire("comparer", texte + "\n" + autre)
print("Désambiguïsation, refus et relecture des deux décisions vérifiés.")


def compiler(d, code, preuve, fichier_test, arguments):
    source, module, binaire = d/"valider.c", d/"Controle.lean", d/"valider"
    source.write_text(code)
    module.write_text(preuve)
    cmd = ["lean", "-DwarningAsError=true", "--run", module, source]
    run(cmd, check=True, timeout=60)
    cc = shlex.split(os.environ.get("CC", "cc"))
    flags = shlex.split(os.environ.get("CFLAGS", "-O2"))
    run([*cc, *flags, "-std=c17", "-Wall", "-Wextra", "-Werror", "-Wpedantic",
         source, fichier_test, "-o", binaire], check=True)
    run([binaire, *arguments], check=True, timeout=90)
    source.write_text(code.replace("return ", "return 0; /* modification */ ", 1))
    assert run(cmd, capture_output=True, timeout=60).returncode != 0


with TemporaryDirectory() as dossier:
    d = Path(dossier)
    # Le vérificateur indépendant ne lit que les deux fichiers de données.
    original, filtre = d/"regle.txt", d/"filtre.c"
    original.write_text(texte + "\r\n")
    code = produire("c")
    filtre.write_text(code)
    commande = [sys.executable, "-B", "scripts/controler_filtre.py", original, filtre]
    run(commande, check=True, timeout=70)
    for ligne, c in ((autre, code), (texte, code.replace("paquet[8]", "paquet[7]")),
                     (texte + "\n#eval 0", code)):
        original.write_text(ligne)
        filtre.write_text(c)
        assert run(commande, capture_output=True, timeout=70).returncode != 0
    for bornes in ((2, 255, 20, 1500), (0, 255, 0, 65535), (255, 255, 65535, 65535)):
        args = list(map(str, bornes))
        spec = "def politique : Politique := ⟨" + ", ".join(args) + "⟩"
        compiler(d, produire("c", spec), produire("preuve-c", spec), "tests/filtre.c", args)
    automate = Path("exemples/recits/automate.txt").read_text()
    def etats(option):
        return run([app, "automate", option], input=automate, text=True, capture_output=True,
                   check=True, timeout=60).stdout
    doc = etats("traduire")
    assert all(t in doc for t in ("Початковий стан", "État initial", "Initial state", "«Порив»"))
    test = d/"test.c"
    test.write_text("""#include <assert.h>
#include <limits.h>
unsigned uklean_transition(unsigned, unsigned);
int main(void) {
    for (unsigned i=0;i<=4;++i)
        for (unsigned j=0;j<=4;++j)
            assert(uklean_transition(i,j)==(i==j && i && i<=3 ? i%3+1 : 0));
    assert(!uklean_transition(UINT_MAX,UINT_MAX));
}
""")
    compiler(d, etats("c"), etats("lean"), test, [])
    # Le numéro d'état reste 2 alors que la réponse varie avec l'événement.
    automate = Path("exemples/recits/calculatrice.txt").read_text()
    assert lean(produire("auto", automate)).strip() == "2"
    notice = etats("traduire")
    assert "Afficher le résultat 2." in notice
    livret = d/"notice.txt"
    relecture = d/"Notice.lean"
    module = etats("lean")
    relecture.write_text(module)
    livret.write_text(notice)
    cmd = ["lean", "--run", relecture, "--document", livret]
    run(cmd, timeout=60, check=True)
    livret.write_text(notice.replace("Afficher le résultat 2.", "Afficher le résultat 0."))
    assert run(cmd, capture_output=True, timeout=60).returncode != 0
    # Une inversion des rôles dans le rédacteur doit invalider la preuve.
    for ancien, nouveau in [("після події «{z}»", "після події «{y}»"),
                            ("passer à l’état «{y}»", "passer à l’état «{x}»"),
                            ("Display the result {n}.", "Display the result {n+1}.")]:
        assert module.count(ancien) == 1
        lean(module.replace(ancien, nouveau), False)
    automate = automate.replace("1+1", "7+5")
    preuve = etats("lean")
    assert lean(preuve).strip() == "12"
    lean(preuve.replace("valeurAffichee = some (12", "valeurAffichee = some (13"), False)
    test.write_text("""#include <assert.h>
#include <limits.h>
struct uklean_ecran { unsigned etat; long long valeur; };
struct uklean_ecran uklean_calcul(unsigned, unsigned);
int main(void) {
    struct uklean_ecran ok = uklean_calcul(1,1);
    assert(ok.etat == 2 && ok.valeur == 12);
    assert(uklean_calcul(2,1).etat == 0);
    assert(uklean_calcul(1,UINT_MAX).etat == 0);
    assert(uklean_calcul(0,1).etat == 0);
}
""")
    compiler(d, etats("c"), preuve, test, [])
    # Le second signal doit produire sa propre valeur. Inverser les entrées
    # ne doit pas rendre le calcul accessible depuis un autre état.
    automate = ("Початковий стан очікування вводу. "
                "Після введення 9*3 зі стану очікування вводу перейти у стан пауза. "
                "У стані пауза після події 1-8 перейти до стану кінець. Події 9*3, 1-8.")
    preuve = etats("lean")
    assert lean(preuve).strip() == "-7"
    assert etats("traduire").count("Afficher le résultat") == 2
    test.write_text("""#include <assert.h>
struct uklean_ecran { unsigned etat; long long valeur; };
struct uklean_ecran uklean_calcul(unsigned, unsigned);
int main(void) {
    struct uklean_ecran a = uklean_calcul(1,1);
    struct uklean_ecran b = uklean_calcul(a.etat,2);
    assert(a.etat == 2 && a.valeur == 27);
    assert(b.etat == 3 && b.valeur == -7);
    assert(!uklean_calcul(1,2).etat && !uklean_calcul(1,2).valeur);
    assert(!uklean_calcul(3,1).etat && !uklean_calcul(3,1).valeur);
}
""")
    compiler(d, etats("c"), preuve, test, [])
    # Le type d’un automate à un seul état a un constructeur unique.
    simple = "Початковий стан А. А + рух → А."
    r = run([app, "automate", "c"], input=simple, text=True, capture_output=True, timeout=60)
    assert r.returncode == 0 and "return 1u;" in r.stdout, r.stderr
    for faute in (simple + " А + рух → Б.", simple + "\n#eval 0", simple + "\0"):
        r = run([app, "automate", "c"], input=faute, text=True, capture_output=True, timeout=60)
        assert r.returncode in (2, 3) and not r.stdout
print("Code C17, contrôles de source et transitions vérifiés.")

# Deux plafonds indépendants. Les réponses concernent la longueur puis le TTL.
double = "Прийми пакет IPv4 з TTL від 2 до 10 та довжиною від 20 до 1500 байтів."
with TemporaryDirectory() as dossier:
    d = Path(dossier)
    src, fichier = d/"source.txt", d/"choix.txt"
    src.write_text(double)
    page = run([sys.executable, "scripts/clarifier.py", src, "--uklean", app],
               capture_output=True, text=True, timeout=240, check=True).stdout
    liens = re.findall('base64,([^"]+)" download="decision-([a-z-]+).txt"', page)
    assert len(liens) == 4 and page.count("Чи прийняти") == 2
    for lien, choix in liens:
        decision = b64decode(lien, validate=True).decode()
        assert decision.splitlines()[-1] == choix.replace("-", ",")
        fichier.write_text(decision)
        module = produire("rejouer", double, True, fichier)
        l, t = choix.split("-")
        attendu = f"TTL від 2 до {10 if t == 'oui' else 9} і довжина від 20 до {1500 if l == 'oui' else 1499}"
        assert attendu in lean(module).splitlines()[-3]
    assert "2 1500\n10 20" in decision
    fichier.write_text(decision.replace("10 20", "10 21"))
    produire("rejouer", double, False, fichier)
    produire("choisir", double, False, "oui")
    produire("proposer", double, False)
    lean(module.replace("point : Delta.temoin = (2, 1500)", "point : Delta.temoin = (2, 1499)"), False)
print("Deux questions, quatre réponses et contrôle des témoins vérifiés.")

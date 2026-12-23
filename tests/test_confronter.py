# Author : Dmytro Shytyi , date 23:12:2026
"""Vérifier le diagnostic avec du XML fixe et, sur demande, avec TagText."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

script = Path(__file__).resolve().parents[1] / "scripts" / "confronter.py"
ud = """# text = Олена читає книжку.
1\tОлена\tОлена\tPROPN\t_\tCase=Nom\t2\tnsubj\t_\t_
2\tчитає\tчитати\tVERB\t_\tVerbForm=Fin\t0\troot\t_\t_
3\tкнижку\tкнижка\tNOUN\t_\tCase=Acc\t2\tobj\t_\t_
4\t.\t.\tPUNCT\t_\t_\t2\tpunct\t_\t_
"""
xml = """<sentence>
<tokenReading><token value="Олена" lemma="Олена" tags="noun:anim:f:v_naz"/></tokenReading>
<tokenReading><token value="читає" lemma="читати" tags="verb:imperf:pres:s:3"/></tokenReading>
<tokenReading>
  <token value="книжку" lemma="книжок" tags="noun:inanim:m:v_zna"/>
  <token value="книжку" lemma="книжка" tags="noun:inanim:f:v_zna"/>
</tokenReading>
<tokenReading><token value="." tags="punct"/></tokenReading>
</sentence>"""


def essai(source=ud, lectures=xml, rejet=False):
    with tempfile.TemporaryDirectory() as dossier:
        entree, sortie = Path(dossier, "ud.conllu"), Path(dossier, "tagtext.xml")
        entree.write_text(source, encoding="utf-8")
        sortie.write_text("<text>" + lectures + "</text>", encoding="utf-8")
        r = subprocess.run([sys.executable, "-B", script, entree, sortie],
                           capture_output=True, encoding="utf-8", timeout=10)
        if rejet:
            assert r.returncode == 2 and not r.stdout, r
            return
        assert r.returncode == 0, r.stderr
        return [json.loads(l) for l in r.stdout.splitlines()]


sujet, objet = essai()
assert sujet["nom"] == [0, 5] and objet["nom"] == [12, 18]
assert sujet["verbe"] == objet["verbe"] == [6, 11]
assert sujet["lecture_nom"] == objet["lecture_nom"] == objet["lecture_verbe"] == "accord"
# Ne pas réunir le cas d'une lecture et le lemme d'une autre.
conflit = xml.replace("f:v_zna", "f:v_dav").replace('lemma="читати"', 'lemma="писати"')
assert essai(lectures=conflit)[1]["lecture_nom"] == "conflit"
assert essai(lectures=conflit)[0]["lecture_verbe"] == "conflit"
assert essai(ud.replace("Case=Acc", "_"))[1]["lecture_nom"] == "indetermine"
coupe = xml.replace('value="Олена"', 'value="Оле"/></tokenReading><tokenReading><token value="на"')
assert essai(lectures=coupe)[0]["lecture_nom"] == "non_aligne"
essai(lectures=xml.replace('value="книжку"', 'value="книгу"', 1), rejet=True)
essai(lectures=xml.replace("Олена", "Марта"), rejet=True)
essai(ud + "\n" + ud, xml, rejet=True)
essai(ud + "\n" + ud, xml + xml.replace("Олена", "Марта"), rejet=True)

# TagText transforme des signes typographiques sans déplacer les mots.
for original, rendu in [("Мар’яна", "Мар'яна"), ("Марʼяна", "Мар'яна"), ("А–Б", "А-Б")]:
    cas = ud.replace("Олена", original)
    lectures = xml.replace("Олена", rendu)
    sujet, objet = essai(cas, lectures)
    assert sujet["nom"] == [0, len(original)] and sujet["lecture_nom"] == "accord"
    assert objet["verbe"] == [len(original) + 1, len(original) + 6]
    essai(cas, lectures.replace(rendu, rendu[1:]), rejet=True)
    essai(cas.replace(original, rendu, 1), lectures, rejet=True)

if "--tagtext" in sys.argv:
    # La sortie standard est réservée au JSONL, même avec la JVM.
    with tempfile.TemporaryDirectory() as dossier:
        entree = Path(dossier, "ud.conllu")
        entree.write_text(ud, encoding="utf-8")
        resultat = subprocess.run([sys.executable, "-B", script, entree, "--tagtext"],
                                  capture_output=True, encoding="utf-8", timeout=100, check=True)
        assert [json.loads(l) for l in resultat.stdout.splitlines()] == essai()

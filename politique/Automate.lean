-- Author : Dmytro Shytyi , date 21:12:2026
-- Ce fragment reçoit les types, les noms et la transition du module Protocole.
namespace Protocole

-- 0 représente le rejet. Un numéro inconnu ne désigne aucun constructeur.
def pas (s e : Nat) : Nat :=
  numero (decoderEtat s >>= fun x => decoderSignal e >>= transition x)

theorem pasCorrect (s : Etat) (e : Evenement) :
    pas (numero (some s)) (signal e) = numero (transition s e) := by
  simp [pas, allerRetourEtat, allerRetourSignal]

theorem pasDeclare (s e : Nat) (h : pas s e ≠ 0) :
    ∃ a b c, decoderEtat s = some a ∧ decoderSignal e = some b ∧
      transition a b = some c ∧ pas s e = numero (some c) := by
  cases hs : decoderEtat s with
  | none => simp [pas, hs, numero] at h
  | some a =>
    cases he : decoderSignal e with
    | none => simp [pas, hs, he, numero] at h
    | some b =>
      cases ht : transition a b with
      | none => simp [pas, hs, he, ht, numero] at h
      | some c => exact ⟨a, b, c, rfl, rfl, ht, by simp [pas, hs, he, ht]⟩

theorem rejetDefinitif (e : Nat) : pas 0 e = 0 := rfl

theorem simulation (s : Option Etat) (xs : List Evenement) :
    (xs.map signal).foldl pas (numero s) = numero (jouer s xs) := by
  induction xs generalizing s with
  | nil => rfl
  | cons e xs ih =>
    have etape : pas (numero s) (signal e) = numero (avancer s e) := by
      cases s with
      | none => exact rejetDefinitif _
      | some a => exact pasCorrect a e
    simp only [List.map_cons, List.foldl_cons, etape]
    exact ih (avancer s e)

-- Énumérer les transitions du modèle vérifié. Les trois descriptions et
-- le code C utilisent les mêmes triplets. Aucun nom libre ne passe en C.
def transitions : List (Etat × Evenement × Etat) :=
  etats.flatMap fun s => evenements.filterMap fun e =>
    (transition s e).map fun t => (s,e,t)

theorem tableComplete (s : Etat) (e : Evenement) (t : Etat) :
    (s, e, t) ∈ transitions ↔ transition s e = some t := by
  have hs : s ∈ etats := by cases s <;> simp [etats]
  have he : e ∈ evenements := by cases e <;> simp [evenements]
  unfold transitions
  constructor
  · intro h
    obtain ⟨x, _, hx⟩ := List.mem_flatMap.mp h
    obtain ⟨y, _, hy⟩ := List.mem_filterMap.mp hx
    obtain ⟨z, hz, eq⟩ := Option.map_eq_some_iff.mp hy
    cases eq
    exact hz
  · intro h
    exact List.mem_flatMap.mpr ⟨s, hs, List.mem_filterMap.mpr ⟨e, he,
      Option.map_eq_some_iff.mpr ⟨t, h, rfl⟩⟩⟩

-- L'état de rejet reste distinct d'un résultat arithmétique nul.
def ecranC : String :=
  let lignes := transitions.filterMap fun (s,e,_) =>
    (afficher s e).map fun v =>
      s!"    if (etat == {numero (some s)}u && evenement == {signal e}u) return {v}LL;\n"
  if lignes.isEmpty then "" else
    "\nstruct uklean_ecran { unsigned etat; long long valeur; };\n" ++
    "static long long valeur_signal(unsigned etat, unsigned evenement)\n{\n" ++
    String.join lignes ++ "    return 0LL;\n}\n" ++
    "struct uklean_ecran uklean_calcul(unsigned etat, unsigned evenement)\n{\n" ++
    "    unsigned suivant = uklean_transition(etat, evenement);\n" ++
    "    return (struct uklean_ecran){suivant, valeur_signal(etat, evenement)};\n}\n"

-- Comparer le code C à la fonction typée évaluée pour chaque paire déclarée.
-- Les deux entrées symboliques couvrent aussi les numéros inconnus.
def harnais : String :=
  let lignes := transitions.map fun (s,e,_) =>
    let i := numero (some s)
    let j := signal e
    let valeur := (afficher s e).getD 0
    s!"    if (s == {i}u && e == {j}u) attendu = {pas i j}u;\n" ++
      (if ecranC.isEmpty then "" else
        s!"    if (s == {i}u && e == {j}u) valeur = {valeur}LL;\n")
  r#"
#ifdef UKLEAN_CBMC
#include <assert.h>
int main(void)
{
    unsigned s, e, attendu = 0u;
    __CPROVER_havoc_object(&s);
    __CPROVER_havoc_object(&e);
"# ++
    (if ecranC.isEmpty then "" else "    long long valeur = 0LL;\n") ++
    String.join lignes ++
    "    assert(uklean_transition(s, e) == attendu);\n" ++
    (if ecranC.isEmpty then "" else
      "    struct uklean_ecran r = uklean_calcul(s, e);\n    assert(r.etat == attendu && r.valeur == valeur);\n") ++
    "    return 0;\n}\n#endif\n"

def sourceC : String :=
  let lignes := transitions.map fun (s,e,t) =>
    s!"    if (etat == {numero (some s)}u && evenement == {signal e}u) return {numero (some t)}u;\n"
  "/* Author : Dmytro Shytyi , date 21:12:2026 */\n" ++
  "/* Etat initial 1. Le rejet 0 est definitif. */\n" ++
  "unsigned uklean_transition(unsigned etat, unsigned evenement)\n{\n" ++
  String.join lignes ++ "    return 0u;\n}\n" ++ ecranC ++ harnais

-- Les noms restent des données. Dans la phrase ukrainienne le signal
-- précède la cible. Dans les deux autres langues il la suit.
inductive Langue where | uk | fr | en
abbrev Arc := String × String × String × Option Int
abbrev Ligne := String × Option String

def arc (p : Etat × Evenement × Etat) : Arc :=
  let (s,e,t) := p
  (nomEtat s, nomSignal e, nomEtat t, afficher s e)

def rediger (l : Langue) (a : Arc) : Ligne :=
  let (x,z,y,v) := a
  match l with
  | .uk => (s!"У стані «{x}» після події «{z}» перейти до стану «{y}».",
           v.map fun n => s!"Показати результат {n}.")
  | .fr => (s!"Dans l’état «{x}», passer à l’état «{y}» à la réception de «{z}».",
           v.map fun n => s!"Afficher le résultat {n}.")
  | .en => (s!"In state «{x}», move to state «{y}» on event «{z}».",
           v.map fun n => s!"Display the result {n}.")

def decouper (segment : List Char) : Option (String × String) := do
  let [nom, suite] := segment.splitOn '»' | none
  guard (!nom.isEmpty)
  return (String.ofList nom, String.ofList suite)

def lireAffichage (l : Langue) (phrase : String) : Option Int := do
  let consigne := match l with
    | .uk => "Показати результат "
    | .fr => "Afficher le résultat "
    | .en => "Display the result "
  let valeur := (phrase.toList.drop consigne.toList.length).dropLast
  let negatif := valeur.head? == some '-'
  let chiffres := if negatif then valeur.drop 1 else valeur
  guard (!chiffres.isEmpty && chiffres.length ≤ 10 && chiffres.all Char.isDigit)
  let entier := chiffres.foldl (fun x c => 10*x + (c.toNat - 48)) 0
  let n : Int := if negatif then -Int.ofNat entier else Int.ofNat entier
  guard (phrase == consigne ++ toString n ++ ".")
  return n

def relire (l : Langue) (ligne : Ligne) : Option Arc := do
  let [intro, a, b, c] := ligne.1.toList.splitOn '«' | none
  let (x, milieu) ← decouper a
  let (y, suite) ← decouper b
  let (z, fin) ← decouper c
  guard (fin == ".")
  let valeur ← match ligne.2 with
    | none => pure none
    | some phrase => some <$> lireAffichage l phrase
  match l with
  | .uk =>
    guard (String.ofList intro == "У стані " && milieu == " після події " &&
           suite == " перейти до стану ")
    return (x,y,z,valeur)
  | .fr =>
    guard (String.ofList intro == "Dans l’état " && milieu == ", passer à l’état " &&
           suite == " à la réception de ")
    return (x,z,y,valeur)
  | .en =>
    guard (String.ofList intro == "In state " && milieu == ", move to state " &&
           suite == " on event ")
    return (x,z,y,valeur)

def relecture (l : Langue) : Option (List Arc) :=
  (transitions.map (rediger l ∘ arc)).mapM (relire l)

theorem relectureFidele (l : Langue) :
    relecture l = some (transitions.map arc) := by
  cases l <;> decide +kernel

def documentation : String :=
  let depart := nomEtat .s1
  let titres := [s!"Початковий стан «{depart}».", s!"État initial «{depart}».",
    s!"Initial state «{depart}»."]
  let lignes := transitions.flatMap fun p =>
    let (s,e,t) := p
    let textes := [Langue.uk, .fr, .en].map fun l => rediger l (arc p)
    [s!"[{numero (some s)}, {signal e}] → {numero (some t)}"] ++
      textes.map Prod.fst ++ textes.filterMap Prod.snd
  let fin := ["Будь-який інший перехід спричиняє остаточне відхилення.",
    "Toute autre transition entraîne un rejet définitif.",
    "Any other transition causes permanent rejection."]
  String.intercalate "\n" (titres ++ lignes ++ fin)
end Protocole

def main (args : List String) : IO Unit := do
  match args with
  | ["--document", chemin] =>
    unless (← IO.FS.readBinFile chemin) == (Protocole.documentation ++ "\n").toUTF8 do
      throw (IO.userError "La notice diffère des trois lectures vérifiées.")
  | [chemin] =>
    unless (← IO.FS.readBinFile chemin) == Protocole.sourceC.toUTF8 do
      throw (IO.userError "Le fichier ne correspond pas à cet automate.")
  | _ => throw (IO.userError "Indiquer le chemin du fichier C ou --document et la notice.")

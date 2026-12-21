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

def documentation : String :=
  let depart := nomEtat .s1
  let titres := [s!"Початковий стан «{depart}».", s!"État initial «{depart}».",
    s!"Initial state «{depart}»."]
  let lignes := transitions.flatMap fun (s,e,t) =>
    let x := nomEtat s
    let y := nomEtat t
    let z := nomSignal e
    [s!"[{numero (some s)}, {signal e}] → {numero (some t)}",
     s!"У стані «{x}» після події «{z}» перейти до стану «{y}».",
     s!"Dans l’état «{x}», passer à l’état «{y}» à la réception de «{z}».",
     s!"In state «{x}», move to state «{y}» on event «{z}»."]
    ++ match afficher s e with
    | none => []
    | some v => [s!"Показати результат {v}.", s!"Afficher le résultat {v}.", s!"Display the result {v}."]
  let fin := ["Будь-який інший перехід спричиняє остаточне відхилення.",
    "Toute autre transition entraîne un rejet définitif.",
    "Any other transition causes permanent rejection."]
  String.intercalate "\n" (titres ++ lignes ++ fin)
end Protocole

def main (args : List String) : IO Unit := do
  let [chemin] := args | throw (IO.userError "Indiquer le chemin du fichier C.")
  unless (← IO.FS.readBinFile chemin) == Protocole.sourceC.toUTF8 do
    throw (IO.userError "Le fichier ne correspond pas à cet automate.")

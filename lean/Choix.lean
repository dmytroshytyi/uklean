-- Author : Dmytro Shytyi , date 23:12:2026
import Relations

namespace Relations

-- Explorer toutes les parties du domaine annoncé, y compris le texte seul.
-- Le numéro d'une question est toujours celui du texte initial.
def fermee (p : Phrase) := p.question && !p.conclusion.mots.any (·.startsWith "$")

def signe (fs : List Motif) (m : Motif) : Nat :=
  (if fs.contains m then 1 else 0) + (if fs.contains (contraire m) then 2 else 0)

def cibles (ps : List Phrase) (fs : List Motif) (mode : Nat) : List (Motif × Nat) :=
  ps.zipIdx.foldl (fun vus (p,i) =>
    if fermee p && signe fs p.conclusion == mode &&
       !vus.any (fun x => x.1.mots == p.conclusion.mots)
    then vus ++ [(p.conclusion,i+1)] else vus) []

def selection {α : Type} (masque : Nat) (xs : List α) : List α :=
  xs.zipIdx.filterMap fun (x,i) => if masque.testBit i then some x else none

structure Variante where
  masque : Nat
  cout : Nat
  gain : Nat
  etats : List Nat
  faits : List Motif

-- Une correction conserve les conclusions déjà décidées et ne peut
-- transformer un conflit en silence. Un ajout ne crée aucun conflit.
def evaluerChoix (ps : List Phrase) (fs : List Motif) (buts : List Motif)
    (ajouts : List Phrase) (retraits : List Nat) (masque tours : Nat) : Option Variante := do
  let plus := selection masque ajouts
  let moins := selection masque retraits
  let texte := (ps.zipIdx.filterMap fun (p,i) =>
    if moins.contains i then none else some p) ++ plus
  let apres := calcul texte tours
  guard (sature texte apres)
  let etats := buts.map (signe apres)
  let ok := if retraits.isEmpty then
      apres.all fun m => fs.contains m || !apres.contains (contraire m)
    else
      !etats.contains 0 && ps.all fun p =>
        let avant := signe fs p.conclusion
        !fermee p || avant == 0 || avant == 3 || signe apres p.conclusion == avant
  let gain := if ok then etats.countP (fun n => n == 1 || n == 2) else 0
  return ⟨masque, plus.length + moins.length, gain, etats, apres⟩

def domineOuEgale (x y : Variante) : Bool :=
  x.gain > y.gain || (x.gain == y.gain && x.cout <= y.cout)

def meilleures (xs : List Variante) :=
  xs.filter fun x => x.gain > 0 && xs.all (domineOuEgale x)

theorem choixOptimal {xs : List Variante} {x : Variante} (hx : x ∈ meilleures xs)
    {y : Variante} (hy : y ∈ xs) :
    y.gain < x.gain ∨ (x.gain = y.gain ∧ x.cout ≤ y.cout) := by
  simp only [meilleures, List.mem_filter, Bool.and_eq_true] at hx
  have h := List.all_eq_true.mp hx.2.2 y hy
  simpa [domineOuEgale] using h

-- Les variantes sans prédiction restent possibles dans les deux branches.
-- Le premier maximum garantit un choix déterministe en cas d'égalité.
def precision (ajouts : List Phrase) (xs : List Variante) : List Nat := Id.run do
  let mut resultat := [0,0,0]
  let mut garanti := 0
  for (p,i) in ajouts.zipIdx do
    if p.conditions.isEmpty then
      let m := { p.conclusion with negatif := false }
      let oui := xs.countP fun x => signe x.faits m == 1
      let non := xs.countP fun x => signe x.faits m == 2
      if min oui non > garanti then
        garanti := min oui non
        resultat := [i+1, xs.length - non, xs.length - oui]
  return resultat

-- Chaque palier augmente strictement le gain. Un seul témoin est
-- nécessaire par coût inférieur, tous les ex æquo du dernier sont publiés.
def compromis (xs : List Variante) (cout : Nat) : List (List Nat) :=
  (List.range cout).filterMap fun k => do
    let x ← (meilleures (xs.filter fun v => v.cout ≤ k)).head?
    guard (x.cout == k)
    return x.gain :: k :: x.masque :: x.etats

def verifierBilan (ps : List Phrase) (fs : List Motif) (options : List (Phrase × Origine))
    (retraits tours : List Nat) (libelles : List String) (annonce paliers : List (List Nat)) : Bool := Id.run do
  let n := options.length + retraits.length
  if n == 0 || n > 6 || tours.length != 2^n || ps.length + options.length > 128 ||
      options.isEmpty == retraits.isEmpty then return false
  let ajouts := options.map Prod.fst
  if !(options.all fun (p,o) => bienFormee p && !p.question && origineValide ps fs p o)
    then return false
  if !(retraits.all fun i => match ps[i]? with
    | none => false
    | some p => !p.question && p.conditions.isEmpty && p.conclusion.mots.head? != some "Аналогія")
    then return false
  let noms := (ajouts.map fun p =>
    ((String.intercalate " " (restituer p)).replace " ," ",").replace " ." ".") ++
    retraits.map fun i => toString (i+1)
  if noms != libelles || noms.eraseDups.length != n then return false
  let buts := cibles ps fs (if retraits.isEmpty then 0 else 3)
  let some xs := tours.zipIdx.mapM (fun (t,i) =>
    evaluerChoix ps fs (buts.map Prod.fst) ajouts retraits i t) | return false
  let gagnants := meilleures xs
  let some premier := gagnants.head? |
    return paliers.isEmpty && annonce == [[0,0,0,0,0,0], buts.map Prod.snd]
  let commun := gagnants.foldl (fun m x => m &&& x.masque) premier.masque
  let resume := [premier.gain, premier.cout, commun] ++ precision ajouts gagnants
  return paliers == compromis xs premier.cout &&
    annonce == resume :: buts.map Prod.snd :: gagnants.map (fun x => x.masque :: x.etats)

end Relations

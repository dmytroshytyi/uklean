-- Author : Dmytro Shytyi , date 22:12:2026
import Std

namespace Relations

-- Un même mot peut servir de nom, de verbe ou de paramètre de relation.
-- Le signe négatif est une information explicite, indépendante du signe positif.
structure Motif where
  negatif : Bool
  mots : List String
  deriving DecidableEq, Repr

structure Phrase where
  conditions : List Motif
  conclusion : Motif
  question : Bool
  deriving Repr

abbrev Liens := List (String × String)

def lier : List String → List String → Liens → Option Liens
  | [], [], e => some e
  | x :: xs, y :: ys, e =>
    if x.startsWith "$" then
      match e.lookup x with
      | none => lier xs ys (e ++ [(x, y)])
      | some z => if y == z then lier xs ys e else none
    else if x == y then lier xs ys e else none
  | _, _, _ => none

def remplacer (e : Liens) (m : Motif) : Motif :=
  { m with mots := m.mots.map fun x => (e.lookup x).getD x }

def accorder (p f : Motif) (e : Liens) : Option Liens :=
  if p.negatif == f.negatif then lier p.mots f.mots e else none

-- Chaque condition choisit un fait et prolonge la même substitution.
def joindre (fs : List Motif) : List Motif → Liens → List Liens
  | [], e => [e]
  | p :: ps, e => fs.flatMap fun f =>
    match accorder p f e with
    | none => []
    | some suite => joindre fs ps suite

-- Une interprétation est un ensemble quelconque de faits signés.
-- Cette définition logique ne dépend ni de l'ordre ni du nombre de tours.
inductive Satisfait (v : Motif → Prop) : List Motif → Liens → Liens → Prop where
  | fin (e) : Satisfait v [] e e
  | suite {p ps e f d r} : v f → accorder p f e = some d →
      Satisfait v ps d r → Satisfait v (p :: ps) e r

theorem jointureExacte (fs : List Motif) (ps : List Motif) (e r : Liens) :
    r ∈ joindre fs ps e ↔ Satisfait (· ∈ fs) ps e r := by
  induction ps generalizing e with
  | nil =>
    constructor
    · intro h
      rw [List.mem_singleton.mp h]
      exact .fin e
    · intro h
      cases h
      exact List.mem_singleton.mpr rfl
  | cons p ps ih =>
    rw [joindre, List.mem_flatMap]
    constructor
    · rintro ⟨f, hf, h⟩
      cases a : accorder p f e with
      | none => simp [a] at h
      | some d => exact .suite hf a ((ih d).mp (by simpa [a] using h))
    · intro h
      cases h with
      | suite hf a suite => exact ⟨_, hf, by rw [a]; exact (ih _).mpr suite⟩

def respecte (v : Motif → Prop) (ps : List Phrase) : Prop :=
  ∀ p ∈ ps, p.question = false → ∀ e, Satisfait v p.conditions [] e →
    v (remplacer e p.conclusion)

def produire (ps : List Phrase) (fs : List Motif) : List Motif :=
  ps.flatMap fun p => if p.question then [] else
    (joindre fs p.conditions []).map fun e => remplacer e p.conclusion

def tour (ps : List Phrase) (fs : List Motif) : List Motif :=
  (fs ++ produire ps fs).eraseDups

def calcul (ps : List Phrase) : Nat → List Motif
  | 0 => []
  | n + 1 => tour ps (calcul ps n)

theorem deductionsValides {v : Motif → Prop} {ps : List Phrase}
    (h : respecte v ps) (n : Nat) : ∀ f ∈ calcul ps n, v f := by
  induction n with
  | zero => simp [calcul]
  | succ n ih =>
    intro f hf
    rw [calcul, tour, List.mem_eraseDups, List.mem_append] at hf
    rcases hf with ancien | nouveau
    · exact ih f ancien
    obtain ⟨p, hp, produit⟩ := List.mem_flatMap.mp nouveau
    cases q : p.question with
    | true => simp [q] at produit
    | false =>
      simp only [q, Bool.false_eq_true, ↓reduceIte, List.mem_map] at produit
      obtain ⟨e, he, rfl⟩ := produit
      apply h p hp q e
      have accord := (jointureExacte _ _ _ _).mp he
      clear he nouveau
      generalize ([] : Liens) = debut at accord ⊢
      generalize p.conditions = ps0 at accord ⊢
      induction accord with
      | fin => exact .fin _
      | suite hf a _ suite => exact .suite (ih _ hf) a suite

def sature (ps : List Phrase) (fs : List Motif) : Bool :=
  (produire ps fs).all fs.contains

-- Lorsque le contrôle de saturation réussit, le résultat est le plus petit
-- modèle. La borne de calcul proposée par C n'est donc pas une hypothèse.
theorem clotureExacte (ps : List Phrase) (n : Nat) (ok : sature ps (calcul ps n) = true)
    (f : Motif) : f ∈ calcul ps n ↔ ∀ v, respecte v ps → v f := by
  constructor
  · intro hf v h
    exact deductionsValides h n f hf
  · intro consequence
    apply consequence (· ∈ calcul ps n)
    intro p hp q e he
    apply List.contains_iff_mem.mp
    apply List.all_eq_true.mp ok
    apply List.mem_flatMap.mpr
    refine ⟨p, hp, ?_⟩
    simp only [q, Bool.false_eq_true, ↓reduceIte, List.mem_map]
    exact ⟨e, (jointureExacte _ _ _ _).mpr he, rfl⟩

def statut (fs : List Motif) (m : Motif) : String :=
  let oui := fs.contains m
  let non := fs.contains { m with negatif := !m.negatif }
  if oui && non then "conflit" else if oui then "affirmé" else
    if non then "nié" else "ouvert"

def reponses (fs : List Motif) (m : Motif) : List String :=
  if !m.mots.any (·.startsWith "$") then [statut fs m] else
  let choix := (fs.filterMap fun f => lier m.mots f.mots []).eraseDups
  if choix.isEmpty then ["ouvert"] else choix.map fun e =>
    let noms := String.intercalate ", " (e.map fun (x,y) => x ++ "→" ++ y)
    noms ++ " = " ++ statut fs (remplacer e m)

def resultat (fs : List Motif) (ps : List Phrase) : String :=
  let lignes := (ps.filter (·.question)).flatMap fun p => reponses fs p.conclusion
  if lignes.isEmpty then "description" else String.intercalate " / " lignes

-- Comparer chaque mot et chaque signe de ponctuation à la source originale.
def mots (m : Motif) := (if m.negatif then ["не"] else []) ++ m.mots

def restituer (p : Phrase) : List String :=
  if p.question then ["Чи"] ++ mots p.conclusion ++ ["?"] else
  let debut := if p.conditions.isEmpty then [] else
    ["Якщо"] ++ List.intercalate ["і"] (p.conditions.map mots) ++ [",", "то"]
  debut ++ mots p.conclusion ++ ["."]

-- Un connecteur ne doit pas devenir un nom lors de la restitution.
-- Une question ne peut dissimuler des conditions absentes du texte.
def bienFormee (p : Phrase) : Bool :=
  let reserves := ["не", "Не", "Чи", "і", "Якщо", "то", ".", ",", "?"]
  let places := p.conditions.flatMap Motif.mots
  (!p.question || p.conditions.isEmpty) &&
  (p.conclusion :: p.conditions).all (fun m =>
    !m.mots.isEmpty && m.mots.all (fun x => !reserves.contains x)) &&
  (p.question || p.conclusion.mots.all fun x => !x.startsWith "$" || places.contains x)

def fidele (original : String) (ps : List Phrase) : Bool :=
  let texte := ((original.replace "." " . ").replace "," " , ").replace "?" " ? "
  let lus := (texte.splitToList (fun c => c.isWhitespace)).filter (!·.isEmpty)
  !ps.isEmpty && ps.all bienFormee &&
  lus.map (fun x => if x == "Не" then "не" else x) ==
    ["Відношення", "."] ++ ps.flatMap restituer

-- Les exemples d'une induction proviennent uniquement des déclarations.
-- Une question, une déduction ou un couple contesté ne compte jamais.
def contraire (m : Motif) := { m with negatif := !m.negatif }

def observations (ps : List Phrase) (fs : List Motif) : List Motif :=
  (ps.filterMap fun p =>
    let f := p.conclusion
    if !p.question && p.conditions.isEmpty && f.mots.length == 3 &&
       f.mots.head? != f.mots.getLast? && !fs.contains (contraire f) then
      some f
    else none).eraseDups

def relie (m : Motif) (a b : String) : Bool :=
  match m.mots with
  | [x, r, y] => !m.negatif && !r.startsWith "$" &&
      ((x == a && y == b) || (x == b && y == a))
  | _ => false

def schema (p : Phrase) : Bool :=
  !p.question && bienFormee p &&
  match p.conclusion.mots, p.conditions with
  | ["$x", r, "$y"], [a] => !r.startsWith "$" && relie a "$x" "$y" &&
      a.mots != p.conclusion.mots
  | ["$x", r, "$y"], [a, b] => !r.startsWith "$" &&
      relie a "$x" "$z" && relie b "$z" "$y"
  | _, _ => false

-- Les motifs plus longs gardent le prédicat en deuxième position.
def exemples (ps : List Phrase) (fs : List Motif) : List Motif :=
  (ps.filterMap fun p =>
    let f := p.conclusion
    if !p.question && p.conditions.isEmpty && f.mots.length >= 2 &&
       !fs.contains (contraire f) then some f else none).eraseDups

def schemaEtendu (p : Phrase) : Bool :=
  let pred := p.conclusion.mots[1]?
  !p.conditions.isEmpty && p.conditions.length <= 4 &&
  p.conclusion.mots.contains "$v1" &&
  (p.conclusion :: p.conditions).all (fun m =>
    m.mots.length >= 2 && !(m.mots[1]?.getD "").startsWith "$" &&
    m.mots.any (·.startsWith "$v")) &&
  p.conditions.all fun m => m.mots[1]? != pred

def appuis (ps : List Phrase) (fs : List Motif) (regle : Phrase) : List Motif :=
  let base := if schema regle then observations ps fs else exemples ps fs
  let cas := (joindre base regle.conditions []).map fun e => remplacer e regle.conclusion
  base.filter cas.contains

-- La proposition doit résoudre une question initialement ouverte, sans
-- ajouter de conflit, même indirect. Chaque modèle part du même texte.
def utile (ps : List Phrase) (fs : List Motif) (regle : Phrase)
    (apres : List Motif) (indice : Nat) (annonce : String) : Bool :=
  match ps[indice]? with
  | none => false
  | some p =>
    let q := p.conclusion
    bienFormee regle && !regle.question && p.question && !q.mots.any (·.startsWith "$") &&
    statut fs q == "ouvert" && (annonce == "affirmé" || annonce == "nié") &&
    statut apres q == annonce && sature (ps ++ [regle]) apres &&
    apres.all fun f => fs.contains f || !apres.contains (contraire f)

def essaiValide (ps : List Phrase) (fs : List Motif) (regle : Phrase)
    (apres : List Motif) (indice nombre : Nat) (annonce : String) : Bool :=
  utile ps fs regle apres indice annonce && (schema regle || schemaEtendu regle) &&
  nombre >= 2 && (appuis ps fs regle).length == nombre

def horsQuestions (ps : List Phrase) (m : Motif) : Bool :=
  ps.all fun p => !p.question || p.conclusion.mots != m.mots

-- Une lacune doit activer la règle citée et ne peut reprendre une question.
def faitValide (ps : List Phrase) (fs : List Motif) (fait : Phrase)
    (apres : List Motif) (indice origine : Nat) (annonce : String) : Bool :=
  match ps[origine]? with
  | none => false
  | some r =>
    let m := fait.conclusion
    fait.conditions.isEmpty && horsQuestions ps m && statut fs m == "ouvert" &&
    (produire [r] (m :: fs)).any (fun f => !fs.contains f) &&
    utile ps fs fait apres indice annonce

def carte (p : Phrase) : Bool :=
  let m := p.conclusion
  !p.question && p.conditions.isEmpty && !m.negatif && m.mots.length == 5 &&
  m.mots.head? == some "Аналогія" && m.mots[1]? != m.mots[3]?

def traduire (ps : List Phrase) (fs : List Motif) (a : Motif) (m : Motif) : Option Motif := do
  let verbe ← m.mots[1]?
  let lignes := ps.filter fun p =>
    let t := p.conclusion.mots
    carte p && t[1]? == a.mots[1]? && t[3]? == a.mots[3]? && t[2]? == some verbe
  let ligne ← lignes.head?
  let cible ← ligne.conclusion.mots[4]?
  guard (lignes.all fun p => p.conclusion.mots[4]? == some cible &&
    !fs.contains (contraire p.conclusion))
  return { m with mots := m.mots.set 1 cible }

def analogieValide (ps : List Phrase) (fs : List Motif) (regle : Phrase)
    (apres : List Motif) (indice origine correspondance : Nat) (annonce : String) : Bool :=
  match ps[origine]?, ps[correspondance]? with
  | some r, some a =>
    let adapter := traduire ps fs a.conclusion
    carte a && a.conclusion.mots[2]? == r.conclusion.mots[1]? &&
    !r.conditions.isEmpty && adapter r.conclusion == some regle.conclusion &&
    r.conditions.mapM adapter == some regle.conditions &&
    utile ps fs regle apres indice annonce
  | _, _ => false

def temoinValide (ps : List Phrase) (fs gauche droite : List Motif)
    (m : Motif) (a b : String) : Bool :=
  horsQuestions ps m && statut fs m == "ouvert" && a != b &&
  statut gauche m == a && statut droite m == b

end Relations

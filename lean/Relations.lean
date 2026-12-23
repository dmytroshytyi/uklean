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

-- Pour une seule prémisse, les anciens faits ont déjà donné toutes
-- leurs conséquences. Pour une jointure, garder aussi les anciens témoins.
def entreeTour (fs recents : List Motif) (p : Phrase) :=
  if p.conditions.length == 1 then recents else fs

def calculAux (ps : List Phrase) : Nat → List Motif × Nat
  | 0 => ([], 0)
  | n + 1 =>
    let (fs,taille) := calculAux ps n
    let recents := fs.drop taille
    let candidats := ps.flatMap fun p => if p.question then [] else
      (joindre (entreeTour fs recents p) p.conditions []).map fun e => remplacer e p.conclusion
    (fs ++ (candidats.filter fun m => !fs.contains m).eraseDups, fs.length)

def calcul (ps : List Phrase) (n : Nat) := (calculAux ps n).1

theorem inclusTour (fs : List Motif) (n : Nat) (p : Phrase) {m : Motif}
    (h : m ∈ entreeTour fs (fs.drop n) p) : m ∈ fs := by
  unfold entreeTour at h
  split at h
  · exact List.mem_of_mem_drop h
  · exact h

theorem deductionsValides {v : Motif → Prop} {ps : List Phrase}
    (h : respecte v ps) (n : Nat) : ∀ f ∈ calcul ps n, v f := by
  induction n with
  | zero => simp [calcul, calculAux]
  | succ n ih =>
    intro f hf
    simp only [calcul, calculAux, List.mem_append, List.mem_eraseDups, List.mem_filter] at hf
    rcases hf with ancien | ⟨nouveau,-⟩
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
      | suite hf a _ suite => exact .suite (ih _ (inclusTour _ _ _ hf)) a suite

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
  !p.conditions.isEmpty && p.conditions.length <= 8 &&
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
def resout (ps : List Phrase) (fs : List Motif) (ajouts : List Phrase)
    (apres : List Motif) (indice : Nat) (annonce : String) : Bool :=
  match ps[indice]? with
  | none => false
  | some p =>
    let q := p.conclusion
    ajouts.all (fun r => bienFormee r && !r.question) &&
    p.question && !q.mots.any (·.startsWith "$") &&
    statut fs q == "ouvert" && (annonce == "affirmé" || annonce == "nié") &&
    statut apres q == annonce && sature (ps ++ ajouts) apres &&
    apres.all fun f => fs.contains f || !apres.contains (contraire f)

def inductionValide (ps : List Phrase) (fs : List Motif) (regle : Phrase)
    (nombre : Nat) : Bool :=
  (schema regle || schemaEtendu regle) &&
  nombre >= 2 && (appuis ps fs regle).length == nombre

def essaiValide (ps : List Phrase) (fs : List Motif) (regle : Phrase)
    (apres : List Motif) (indice nombre : Nat) (annonce : String) : Bool :=
  resout ps fs [regle] apres indice annonce && inductionValide ps fs regle nombre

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
    resout ps fs [fait] apres indice annonce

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

def transposition (ps : List Phrase) (fs : List Motif) (regle r : Phrase)
    (correspondance : Nat) : Bool :=
  match ps[correspondance]? with
  | some a =>
    let adapter := traduire ps fs a.conclusion
    carte a && a.conclusion.mots[2]? == r.conclusion.mots[1]? &&
    !r.conditions.isEmpty && adapter r.conclusion == some regle.conclusion &&
    r.conditions.mapM adapter == some regle.conditions
  | none => false

def transfertValide (ps : List Phrase) (fs : List Motif) (regle : Phrase)
    (origine correspondance : Nat) : Bool :=
  match ps[origine]? with
  | none => false
  | some r => transposition ps fs regle r correspondance

-- La règle apprise doit être compatible dans son propre domaine. Elle
-- ne devient pas pour autant une prémisse de la preuve dans le domaine cible.
def modeleValide (ps : List Phrase) (fs : List Motif) (regle apprise : Phrase)
    (nombre correspondance tours : Nat) : Bool :=
  let origine := ps ++ [apprise]
  let faits := calcul origine tours
  bienFormee apprise && !apprise.question && inductionValide ps fs apprise nombre &&
  transposition ps fs regle apprise correspondance && sature origine faits &&
  faits.all fun f => fs.contains f || !faits.contains (contraire f)

def projectionValide (ps : List Phrase) (fs : List Motif) (regle : Phrase)
    (apres : List Motif) (indice nombre correspondance tours : Nat)
    (apprise : Phrase) (annonce : String) : Bool :=
  resout ps fs [regle] apres indice annonce &&
  modeleValide ps fs regle apprise nombre correspondance tours

def analogieValide (ps : List Phrase) (fs : List Motif) (regle : Phrase)
    (apres : List Motif) (indice origine correspondance : Nat) (annonce : String) : Bool :=
  resout ps fs [regle] apres indice annonce &&
  transfertValide ps fs regle origine correspondance

def temoinValide (ps : List Phrase) (fs gauche droite : List Motif)
    (m : Motif) (a b : String) : Bool :=
  horsQuestions ps m && statut fs m == "ouvert" && a != b &&
  statut gauche m == a && statut droite m == b

-- Les preuves d'origine ne voient que les observations initiales.
inductive Origine where
  | induction (nombre : Nat)
  | analogie (regle carte : Nat)
  | transfert (apprise : Phrase) (nombre carte tours : Nat)
  | lacune

def origineValide (ps : List Phrase) (fs : List Motif) (r : Phrase) : Origine → Bool
  | .induction n => inductionValide ps fs r n
  | .analogie i j => transfertValide ps fs r i j
  | .transfert modele n i t => modeleValide ps fs r modele n i t
  | .lacune => r.conditions.isEmpty && horsQuestions ps r.conclusion &&
      statut fs r.conclusion == "ouvert"

-- Une sous-théorie ne peut imposer une conséquence absente du plus
-- petit modèle d'une théorie plus grande. Ce lemme justifie le contrôle
-- des retraits individuels pour exclure tous les sous-ensembles propres.
theorem sousEnsemble {ps qs : List Phrase} (inclusion : ∀ p ∈ qs, p ∈ ps)
    (n : Nat) (ok : sature ps (calcul ps n) = true) (m : Motif)
    (absent : m ∉ calcul ps n) : ¬ (∀ v, respecte v qs → v m) := by
  intro consequence
  apply absent
  apply (clotureExacte ps n ok m).mpr
  intro v h
  exact consequence v (fun p hp => h p (inclusion p hp))

def compositionValide (ps : List Phrase) (fs : List Motif) (ajouts : List Phrase)
    (apres : List Motif) (indice : Nat) (annonce : String)
    (sources : List Origine) (retraits : List Nat) : Bool :=
  match ps[indice]? with
  | none => false
  | some q =>
    ajouts.length >= 2 && ps.length + ajouts.length <= 256 &&
    sources.length == ajouts.length && retraits.length == ajouts.length &&
    resout ps fs ajouts apres indice annonce &&
    (List.range ajouts.length).all fun i =>
      match ajouts[i]?, sources[i]?, retraits[i]? with
      | some r, some source, some n =>
        let sans := ps ++ ajouts.eraseIdx i
        let reste := calcul sans n
        origineValide ps fs r source && sature sans reste &&
        statut reste q.conclusion == "ouvert"
      | _, _, _ => false

-- Une alternative explicite ne suppose jamais que le silence vaut négation.
theorem duFait {v : Motif → Prop} {m : Motif} (h : v m) :
    respecte v [⟨[], m, false⟩] := by
  intro p hp _ e he
  obtain rfl := List.mem_singleton.mp hp
  cases he
  simpa [remplacer] using h

-- Rejouer le texte sans la phrase indiquée. Chaque indice désigne une
-- occurrence précise, même si deux phrases sont identiques.
def retraitValide (ps : List Phrase) (fs : List Motif) (q i n : Nat)
    (avant apres : String) : Bool :=
  match ps[q]?, ps[i]? with
  | some question, some origine =>
    let sans := ps.eraseIdx i
    let reste := calcul sans n
    question.question && !origine.question && !question.conclusion.mots.any (·.startsWith "$") &&
    avant != apres && statut fs question.conclusion == avant &&
    sature sans reste && statut reste question.conclusion == apres
  | _, _ => false

end Relations

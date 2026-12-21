-- Author : Dmytro Shytyi , date 21:12:2026
import Std

namespace Discours

-- DEBUT
abbrev Fait := Nat × Bool
structure Regle where
  conditions : List Fait
  conclusion : Fait
  deriving Repr

-- DONNEES
-- Jeu vide pour la compilation autonome. Le lecteur insère les faits du texte ici.
def initiaux : List Fait := []
def regles : List Regle := []
def questions : List (Option Fait) := []
def candidats : List String := []
def partiel := false
-- PREUVES

-- Le signe appartient au fait. Une absence ne vaut jamais négation.
structure Etat where
  connus : Std.HashSet Fait
  attente : List Fait

-- Le type conserve la preuve d'appartenance de chaque règle à la liste.
abbrev Selection (rs : List Regle) := List {r // r ∈ rs}
abbrev Index (rs : List Regle) := Std.HashMap Fait (Selection rs)

def indexer (rs : List Regle) : Index rs :=
  rs.attach.foldl (fun m r =>
    r.val.conditions.foldl (fun a f => a.insert f (r :: a.getD f [])) m) {}

def activer {rs : List Regle} (e : Etat) (r : {r // r ∈ rs}) : Etat :=
  let c := r.val.conclusion
  if !e.connus.contains c && r.val.conditions.all e.connus.contains then
    ⟨e.connus.insert c, c :: e.attente⟩
  else e

-- Après le premier passage, seul un fait nouveau réveille les règles
-- qui le demandent. Chacune peut ajouter au plus une conclusion.
def propager {rs : List Regle} (idx : Index rs) : Nat → Etat → Etat
  | 0, e => e
  | n + 1, e =>
    match e.attente with
    | [] => e
    | f :: suite =>
      propager idx n ((idx.getD f []).foldl activer ⟨e.connus, suite⟩)

def cloture (base : List Fait) (rs : List Regle) : Std.HashSet Fait :=
  let depart := rs.attach.foldl activer ⟨Std.HashSet.ofList base, []⟩
  (propager (indexer rs) rs.length depart).connus

def deductions := cloture initiaux regles

-- Tout ensemble qui contient les faits de départ et respecte les règles
-- doit aussi contenir les faits produits par le calcul.
def respecte (v : Fait → Prop) (rs : List Regle) : Prop :=
  ∀ r ∈ rs, (∀ f ∈ r.conditions, v f) → v r.conclusion

def valides (v : Fait → Prop) (e : Etat) : Prop := ∀ f ∈ e.connus, v f

theorem tourValide {v : Fait → Prop} {rs : List Regle}
    (h : respecte v rs) (choix : Selection rs) (e : Etat) (he : valides v e) :
    valides v (choix.foldl activer e) := by
  apply List.foldlRecOn (motive := valides v) choix activer he
  intro a ha r _ f hf
  simp only [activer] at hf
  split at hf
  · rename_i ok
    rcases Std.HashSet.mem_insert.mp hf with egal | deja
    · rw [← eq_of_beq egal]
      apply h r.val r.property
      intro g hg
      exact ha g (Std.HashSet.contains_iff_mem.mp
        (List.all_eq_true.mp (Bool.and_eq_true_iff.mp ok).2 g hg))
    · exact ha f deja
  · exact ha f hf

theorem propagationValide {v : Fait → Prop} {rs : List Regle}
    (h : respecte v rs) (idx : Index rs) (n : Nat) (e : Etat) (he : valides v e) :
    valides v (propager idx n e) := by
  induction n generalizing e with
  | zero => exact he
  | succ n ih =>
    rw [propager]
    split
    · exact he
    · exact ih _ (tourValide h _ _ he)

theorem moindreCloture {v : Fait → Prop} (base : List Fait) (rs : List Regle)
    (b : ∀ f ∈ base, v f) (h : respecte v rs) :
    ∀ f ∈ cloture base rs, v f := by
  apply propagationValide h (indexer rs) rs.length
    (rs.attach.foldl activer ⟨Std.HashSet.ofList base, []⟩)
  apply tourValide h
  intro f hf
  exact b f (List.contains_iff_mem.mp (Std.HashSet.mem_ofList.mp hf))

-- Une interprétation classique doit tenir compte des deux signes.
def valeur (sens : Nat → Prop) (f : Fait) : Prop :=
  if f.2 then ¬ sens f.1 else sens f.1

def hypotheses (sens : Nat → Prop) : Prop :=
  (∀ f ∈ initiaux, valeur sens f) ∧ respecte (valeur sens) regles

theorem deductionsValides (sens : Nat → Prop) (h : hypotheses sens) :
    ∀ f ∈ cloture initiaux regles, valeur sens f :=
  moindreCloture initiaux regles h.1 h.2

theorem incompatibles (sens : Nat → Prop) (x : Nat)
    (oui : (x, false) ∈ cloture initiaux regles) (non : (x, true) ∈ cloture initiaux regles) :
    ¬ hypotheses sens := by
  intro h
  exact (deductionsValides sens h _ non) (deductionsValides sens h _ oui)

-- Contrôle indépendant de l'index. Toutes les règles applicables ont
-- déjà leur conclusion et tous les faits de départ sont conservés.
def verifier (base : List Fait) (rs : List Regle) (d : Std.HashSet Fait) : Bool :=
  base.all d.contains && rs.all fun r =>
    !(r.conditions.all d.contains) || d.contains r.conclusion

def sature : Bool := verifier initiaux regles deductions

theorem certificatValide (base : List Fait) (rs : List Regle) (d : Std.HashSet Fait)
    (h : verifier base rs d = true) :
    (∀ f ∈ base, f ∈ d) ∧ respecte (fun f => f ∈ d) rs := by
  obtain ⟨debut, suite⟩ := Bool.and_eq_true_iff.mp h
  constructor
  · intro f hf
    exact Std.HashSet.contains_iff_mem.mp (List.all_eq_true.mp debut f hf)
  · intro r hr possede
    have ok : r.conditions.all d.contains = true :=
      List.all_eq_true.mpr fun g hg => Std.HashSet.contains_iff_mem.mpr (possede g hg)
    have fin := List.all_eq_true.mp suite r hr
    simp [ok] at fin
    exact fin

-- Un certificat accepté donne exactement les conséquences des règles
-- signées. Une contradiction locale ne permet pas de déduire un autre fait.
theorem clotureExacte (base : List Fait) (rs : List Regle) (f : Fait)
    (h : verifier base rs (cloture base rs) = true) :
    f ∈ cloture base rs ↔ ∀ v : Fait → Prop,
      (∀ g ∈ base, v g) → respecte v rs → v f := by
  constructor
  · intro hf v b hr
    exact moindreCloture base rs b hr f hf
  · intro consequence
    have cert := certificatValide base rs _ h
    exact consequence (fun g => g ∈ cloture base rs) cert.1 cert.2

def interroger : Option Fait → String
  | none => "ouvert"
  | some q =>
    let oui := deductions.contains q
    let non := deductions.contains (q.1, !q.2)
    if oui && non then "conflit" else if oui then "affirmé" else
    if non then "nié" else "ouvert"

-- Chaque ligne répond à une seule question instanciée. Une question
-- fermée n'a pas de sujet à ajouter au libellé de la réponse.
theorem candidatsAlignes : candidats.length = questions.length := by decide +kernel

def reponse (nom : String) (q : Option Fait) : String :=
  if nom.isEmpty then interroger q else nom ++ " = " ++ interroger q

def statut : String :=
  if partiel then "ouvert" else
  match questions with
  | [] => "description"
  | qs => String.intercalate " / " (List.zipWith reponse candidats qs)
-- FIN

end Discours

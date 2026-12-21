-- Author : Dmytro Shytyi , date 21:12:2026
import Std

namespace Traces

-- Une observation contient le signal et la valeur éventuellement affichée.
abbrev Observation := String × Option Int

structure Arc where
  depart : Nat
  signal : Observation
  but : Nat

abbrev Machine := List Arc

def accepte (a : Machine) (s : Nat) : List Observation → Bool
  | [] => true
  | x :: xs => a.any fun t => t.depart == s && t.signal == x && accepte a t.but xs

def inclusion (a b : Machine) : Prop :=
  ∀ xs, accepte a 1 xs = true → accepte b 1 xs = true

-- La distance compte les pas depuis le départ. On poursuit jusqu'à la
-- limite exclue pour écarter les témoins plus courts. Zéro enlève la borne.
structure Couple where
  gauche : Nat
  droite : Nat
  distance : Nat
  deriving DecidableEq

def avant (limite n : Nat) : Bool := limite == 0 || n < limite

def ferme (a b : Machine) (r : List Couple) (limite : Nat) : Bool :=
  r.contains ⟨1,1,0⟩ && r.all fun p =>
    !(avant limite (p.distance+1)) || a.all fun t =>
      t.depart != p.gauche || b.any fun u =>
        u.depart == p.droite && u.signal == t.signal && r.any fun q =>
          q.gauche == t.but && q.droite == u.but && q.distance ≤ p.distance+1

-- Pour une suite de taille arbitraire, le premier pas conserve la relation.
theorem simuler (a b : Machine) (r : List Couple) (limite : Nat)
    (h : ferme a b r limite = true) (p : Couple) (hp : p ∈ r)
    (xs : List Observation) (longueur : limite = 0 ∨ p.distance + xs.length < limite)
    (ok : accepte a p.gauche xs = true) : accepte b p.droite xs = true := by
  simp only [ferme, Bool.and_eq_true] at h
  induction xs generalizing p with
  | nil => rfl
  | cons x xs ih =>
    simp only [List.length_cons] at longueur
    have court : avant limite (p.distance+1) = true := by
      simp only [avant, Bool.or_eq_true, beq_iff_eq, decide_eq_true_eq]
      omega
    have etape := List.all_eq_true.mp h.2 p hp
    simp only [court, Bool.not_true, Bool.false_or] at etape
    simp only [accepte, List.any_eq_true, Bool.and_eq_true, beq_iff_eq] at ok ⊢
    obtain ⟨t, ht, ⟨hs, hx⟩, suite⟩ := ok
    have candidat := List.all_eq_true.mp etape t ht
    simp only [hs, bne_self_eq_false, Bool.false_or, List.any_eq_true,
      Bool.and_eq_true, beq_iff_eq, decide_eq_true_eq] at candidat
    obtain ⟨u, hu, ⟨hd, he⟩, q, hq, ⟨hg, hb⟩, hdist⟩ := candidat
    refine ⟨u, hu, ⟨hd, he.trans hx⟩, ?_⟩
    rw [← hb]
    apply ih q hq (by omega)
    rw [hg]
    exact suite

theorem certifier (a b : Machine) (r : List Couple) (limite : Nat)
    (h : ferme a b r limite = true) (xs : List Observation)
    (longueur : limite = 0 ∨ xs.length < limite) :
    accepte a 1 xs = true → accepte b 1 xs = true := by
  have depart : (⟨1,1,0⟩ : Couple) ∈ r := by
    simp only [ferme, Bool.and_eq_true] at h
    simpa using h.1
  exact simuler a b r limite h _ depart xs (by simpa using longueur)

def distingue (a b : Machine) (xs : List Observation) : Prop :=
  accepte a 1 xs = true ∧ accepte b 1 xs = false

theorem echec (a b : Machine) (xs : List Observation) (h : distingue a b xs) :
    ¬ inclusion a b := by
  intro inc
  have := inc xs h.1
  simp [h.2] at this

end Traces

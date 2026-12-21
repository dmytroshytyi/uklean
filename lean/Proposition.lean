-- Author : Dmytro Shytyi , date 21:12:2026
import Std

namespace Ages

-- Les deux familles comparent l'âge d'une personne à des dates distinctes.
inductive Probleme where
  | doublePasse (nom : String) (passe futur : Nat)
  | tripleFutur (nom : String) (delai ageFutur : Nat)

def annees (n : Nat) : String :=
  if 11 ≤ n % 100 ∧ n % 100 ≤ 14 then "років"
  else if n % 10 = 1 then "рік"
  else if 2 ≤ n % 10 ∧ n % 10 ≤ 4 then "роки"
  else "років"

def question : Probleme → String
  | .doublePasse nom x y =>
    s!"{nom} вдвічі старший, ніж він був {x} {annees x} тому. Скільки років буде {nom} через {y} {annees y}?"
  | .tripleFutur nom x y =>
    s!"Через {x} {annees x} {nom} буде {y} {annees y}. Через скільки років її вік буде втричі більшим за її теперішній вік?"

def calcul : Probleme → String
  | .doublePasse _ x y => s!"Обчисли 2 * {x} + {y}."
  | .tripleFutur _ x y => s!"Обчисли ({y} - {x}) * 2."

def admissible : Probleme → Bool
  | .doublePasse _ x y => 0 < x && 0 < y
  | .tripleFutur _ x y => 0 < x && x < y

def modele (p : Probleme) (age reponse : Nat) : Prop :=
  match p with
  | .doublePasse _ x y => x ≤ age ∧ age = 2 * (age - x) ∧ reponse = age + y
  | .tripleFutur _ x y => age + x = y ∧ age + reponse = 3 * age

def resultat : Probleme → Nat
  | .doublePasse _ x y => 2 * x + y
  | .tripleFutur _ x y => (y - x) * 2

theorem solution (p : Probleme) (h : admissible p = true) (r : Nat) :
    (∃ age, modele p age r) ↔ r = resultat p := by
  cases p with
  | doublePasse _ x y =>
    simp only [modele, resultat]
    constructor
    · rintro ⟨age, h⟩
      omega
    · intro hr
      exact ⟨2 * x, by omega⟩
  | tripleFutur _ x y =>
    simp [admissible] at h
    simp only [modele, resultat]
    constructor
    · rintro ⟨age, ha⟩
      omega
    · intro hr
      exact ⟨y - x, by omega⟩

def conforme (original proposition : List UInt8) (p : Probleme) : Bool :=
  admissible p && original == (question p).toUTF8.data.toList &&
  proposition == (calcul p).toUTF8.data.toList

theorem certifier (original proposition : List UInt8) (p : Probleme)
    (h : conforme original proposition p = true) (valeur : Int)
    (hv : valeur = (resultat p : Int)) :
    original = (question p).toUTF8.data.toList ∧
    proposition = (calcul p).toUTF8.data.toList ∧
    ∀ r : Nat, (∃ age, modele p age r) ↔ (r : Int) = valeur := by
  simp only [conforme, Bool.and_eq_true, beq_iff_eq] at h
  refine ⟨h.1.2, h.2, fun r => ?_⟩
  rw [solution p h.1.1, hv]
  omega

end Ages

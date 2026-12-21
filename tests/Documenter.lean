-- Author : Dmytro Shytyi , date 21:12:2026
import Documenter

theorem croissance (x y : Nat) (h : x < y) : x + 1 ≤ y := h
def notice := documenter% croissance
example : notice.arbre.sens [] = (∀ x y : Nat, x < y → x + 1 ≤ y) := notice.fidele
#eval IO.println notice.textes

theorem ecart (x y : Nat) : x ≤ y ↔ ∃ z, x + z = y := by
  constructor
  · intro h
    exact ⟨y - x, by omega⟩
  · rintro ⟨z, h⟩
    omega
def traduction := documenter% ecart
#eval IO.println traduction.textes

theorem produit (x : Nat) : x ≠ 0 → x * 2 > x ∧ (x - 1 < x ∨ x = 0) := by omega
def exemple := documenter% produit
#eval IO.println exemple.textes

theorem horsGrammaire (xs : List Nat) : xs.reverse.reverse = xs := by simp
/-- error: Théorème hors du fragment arithmétique. -/
#guard_msgs in
#check documenter% horsGrammaire

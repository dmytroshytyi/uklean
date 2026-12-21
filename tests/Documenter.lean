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

open Documenter
example : lectures exemple.arbre = [some exemple.arbre, some exemple.arbre, some exemple.arbre] :=
  exemple.relu
example : relire .fr "Pour tout x1 ∈ ℕ, (x1 ne dépasse pas x1)." =
    some (.tout (.auPlus (.var 0) (.var 0))) := by decide +kernel
example : relire .uk "Для кожного x1 ∈ ℕ, (x2 дорівнює x1)." = none := by decide +kernel
example : relire .en "1 equals 01." = none := by decide +kernel
example : relire .en "1 equals 1. extra" = none := by decide +kernel
example : relire .uk "1 equals 1." = none := by decide +kernel
example : relire .fr "1 est inférieur à 2." ≠ relire .fr "1 ne dépasse pas 2." := by decide +kernel

theorem identite (x : Nat) : x = x := rfl
theorem somme (x y : Nat) : y + x = x + y := Nat.add_comm _ _
def premier := documenter% identite
def second := documenter% somme
example : relire .uk (rediger premier.arbre .uk) = some premier.arbre := by decide +kernel
example : relire .en (rediger second.arbre .en) = some second.arbre := by decide +kernel

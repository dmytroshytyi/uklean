-- Author : Dmytro Shytyi , date 21:12:2026
import Std

namespace Coherence

-- 120. Une même date de revalorisation laisse le taux de Laila libre.
def salaires (hausse : Rat) : Rat :=
  40000 * (1 + 40 / 100) + (40000 / (1 + 30 / 100)) * (1 + hausse / 100)

theorem deuxHausses : salaires 10 ≠ salaires 40 := by decide +kernel

-- 183. Les trois indications sur les âges ne peuvent être vraies ensemble.
theorem ages : ¬ ∃ j m : Int, j = 30 ∧ j = m + 2 ∧ 2 * (m - 2 - 5) = j - 2 := by
  omega

-- 256. Parmi les huit enclos choisis, combien étaient occupés au départ ?
def vaches (occupes : Nat) : Nat := 20 * occupes + 8 * (40 / 20)
theorem deuxChoix : vaches 0 = 16 ∧ vaches 8 = 176 := by decide

-- 291. Le sens du rapport est imposé par la phrase ukrainienne.
theorem medailles : ¬ ∃ n : Nat, 10 * n = 22 + (22 - 5) := by
  omega

-- 513. La longueur d'un tour fait varier la quantité d'eau.
def eau (metres : Nat) : Nat := 60 * 8 * metres / 1000
theorem deuxPistes : eau 250 = 120 ∧ eau 400 = 192 := by decide

-- 975. Le salaire horaire manque dans la question.
def salaire (taux heures : Nat) : Prop := taux * heures + 14 = 18 + 13 + 8
theorem deuxDurees : salaire 5 5 ∧ salaire 1 25 := by
  unfold salaire
  decide

-- 1310. Chaque supplément s'ajoute au don de la bonne personne.
theorem dons : (430 + (430 + 320) + 300 + (300 + 400) : Nat) = 2180 := by decide

end Coherence

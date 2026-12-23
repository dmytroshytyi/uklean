-- Author : Dmytro Shytyi , date 23:12:2026
import Std
namespace Pareto
abbrev Point := List Rat × List Rat

def libre (domine : Point → Point → Bool) (l : List Point) (p : Point) : Bool :=
  !l.any (fun q => domine q p)

-- Un point éliminé est dominé par un point retenu. Chaque point retenu
-- résiste à tous les points admissibles. Les égalités conservent les ex æquo.
theorem certifier (domine : Point → Point → Bool) (l r : List Point)
    (couvre : l.filter (libre domine r) = r)
    (intact : r.all (libre domine l) = true) :
    l.filter (libre domine l) = r := by
  have inclus : ∀ p ∈ r, p ∈ l := by
    intro p hp
    rw [← couvre] at hp
    exact (List.mem_filter.mp hp).1
  refine Eq.trans (List.filter_congr ?_) couvre
  intro p hp
  apply Bool.eq_iff_iff.mpr
  constructor
  · intro h
    simp only [libre, Bool.not_eq_true', List.any_eq_false] at h ⊢
    exact fun q hq => h q (inclus q hq)
  · intro h
    have hr := List.mem_filter.mpr (And.intro hp h)
    rw [couvre] at hr
    exact List.all_eq_true.mp intact p hr

def suite (v : List Rat) := String.intercalate " " (v.map toString)
def rendre (l : List Point) : String :=
  if l.isEmpty then "[]" else String.intercalate "\n" (l.map fun p =>
    if p.1.isEmpty then suite p.2 else suite p.1 ++ " | " ++ suite p.2)
end Pareto

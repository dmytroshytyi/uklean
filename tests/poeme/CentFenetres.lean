-- Author : Dmytro Shytyi , date 20:12:2026
/-
Арифметика вечора

У будинку навпроти
вечір учився лічити.

Засвітив одне вікно.
Тоді ще три.
Ще п’ять.
Ще сім.

Світло йшло вгору
і щоразу повертало ліворуч,
наче згадувало дорогу до тебе.

Десять на десять.
Я нарахував сто вікон.

Ти підійшла до свого.

Я полічив знову.

Одне.


L’arithmétique du soir

Dans l’immeuble d’en face,
le soir apprenait à compter.

Il alluma une fenêtre.
Puis trois de plus.
Puis cinq.
Puis sept.

La lumière montait
et tournait chaque fois à gauche,
comme si elle se souvenait
du chemin qui menait à toi.

Dix rangées de dix.
J’ai compté cent fenêtres.

Tu t’es approchée de la tienne.

J’ai recompté.

Une seule.


The Arithmetic of Dusk

Across the street,
evening was learning to count.

It lit one window.
Then three more.
Five more.
Seven more.

The light climbed,
always turning left,
as if it remembered
the way to you.

Ten rows of ten.
I counted a hundred windows.

You came to yours.

I counted again.

One.

Les trois formulations contrôlées de la règle du coin figurent dans Angle.txt.
uklean produit les espaces Uklean et Miroir. La partie Fenetres étend cette
règle par récurrence. Le dernier vers traduit le choix explicite d’une fenêtre.
-/
import Std

namespace Uklean

-- Les trois langues utilisent la même signature.
set_option linter.unusedVariables false

def hypothesesUK (x y z : Nat) : Prop := (x + 1 = y) ∧ (x + x = z)
def conclusionUK (x y z : Nat) : Prop := (x + y = z + 1)

def hypothesesFR (x y z : Nat) : Prop := (x + 1 = y) ∧ (x + x = z)
def conclusionFR (x y z : Nat) : Prop := (x + y = z + 1)

def hypothesesEN (x y z : Nat) : Prop := (y = x + 1) ∧ (z = x + x)
def conclusionEN (x y z : Nat) : Prop := (z + 1 = y + x)

theorem accord_hypotheses_FR (x y z : Nat) :
    hypothesesUK x y z ↔ hypothesesFR x y z := by
  unfold hypothesesUK hypothesesFR
  first | rfl | omega

theorem accord_conclusion_FR (x y z : Nat) :
    conclusionUK x y z ↔ conclusionFR x y z := by
  unfold conclusionUK conclusionFR
  first | rfl | omega

theorem accord_hypotheses_EN (x y z : Nat) :
    hypothesesUK x y z ↔ hypothesesEN x y z := by
  unfold hypothesesUK hypothesesEN
  first | rfl | omega

theorem accord_conclusion_EN (x y z : Nat) :
    conclusionUK x y z ↔ conclusionEN x y z := by
  unfold conclusionUK conclusionEN
  first | rfl | omega

-- Vérifier directement les hypothèses et la conclusion pour ce triplet.
theorem cas_concret : hypothesesUK 0 1 0 ∧ conclusionUK 0 1 0 := by
  unfold hypothesesUK conclusionUK
  decide

theorem temoin : ∃ x y z, hypothesesUK x y z :=
  ⟨_, _, _, cas_concret.left⟩

-- Le même triplet réfute la règle dont on a nié la conclusion.
theorem contre_exemple : ¬ (∀ x y z, hypothesesUK x y z → ¬ conclusionUK x y z) := by
  intro inverse
  exact inverse _ _ _ cas_concret.left cas_concret.right

-- Le cas concret ne suffit pas pour prouver la règle générale.
theorem valide (x y z : Nat) : hypothesesUK x y z → conclusionUK x y z := by
  unfold hypothesesUK conclusionUK
  omega

end Uklean
namespace Miroir

-- Chaque mot conserve son nom et reçoit un numéro de composante.
def sommets : List (String × Nat) := [
  ("якщо", 9),
  ("число", 7),
  ("плюс", 5),
  ("дорівнювати", 3),
  ("і", 1),
  ("то", 0),
  ("Implication", 10),
  ("Nat", 8),
  ("Nat_add", 6),
  ("Eq", 4),
  ("And", 2)
]

def relations : List (String × String × String) := [
  ("якщо", "prémisse", "Implication"),
  ("число", "type", "Nat"),
  ("плюс", "opération", "Nat_add"),
  ("дорівнювати", "comparaison", "Eq"),
  ("і", "connecteur", "And"),
  ("то", "conclusion", "Implication")
]

-- Seuls les liens entre composantes figurent dans ce graphe.
def arcs : List (Nat × Nat) := [
  (9, 10),
  (7, 8),
  (5, 6),
  (3, 4),
  (1, 2),
  (0, 10)
]

set_option maxRecDepth 4096 in
theorem ordre : arcs.all (fun e => decide (e.1 < e.2)) = true := by decide

-- Un chemin contient au moins un arc.
inductive Chemin : Nat → Nat → Prop where
  | arc {i j : Nat} : (i, j) ∈ arcs → Chemin i j
  | suite {i j k : Nat} : Chemin i j → Chemin j k → Chemin i k

theorem croissant {i j : Nat} (h : Chemin i j) : i < j := by
  induction h with
  | arc h => exact of_decide_eq_true (List.all_eq_true.mp ordre _ h)
  | suite _ _ a b => exact Nat.lt_trans a b

theorem acyclique (i : Nat) : ¬ Chemin i i := by
  intro h
  exact Nat.lt_irrefl i (croissant h)

def lemmes : List String := ["якщо", "число", "плюс", "дорівнювати", "і", "то"]

def projeter (r : String × String × String) : Option (Nat × Nat) := do
  let a ← sommets.lookup r.1
  let b ← sommets.lookup r.2.2
  return (a, b)

-- Vérifier les noms, les liens, les arcs et les groupes non triviaux.
theorem certificat :
    (sommets.map Prod.fst).Nodup ∧
    lemmes.all (fun l => (sommets.lookup l).isSome) = true ∧
    relations.all (fun r => (projeter r).isSome) = true ∧
    ((relations.filterMap projeter).filter fun e => e.1 != e.2).eraseDups = arcs ∧
    sommets.all (fun a => sommets.all fun b =>
      a.1 == b.1 || a.2 != b.2 || relations.contains (a.1, "inverse", b.1)) = true := by decide

end Miroir

namespace Fenetres

-- Chaque agrandissement ajoute un nombre impair de fenêtres.
def lumieres : Nat → Nat
  | 0 => 0
  | n + 1 => lumieres n + (n + n + 1)

-- Un côté de n fenêtres et un côté de n + 1 comptent le coin une seule fois.
theorem angle (n : Nat) : n + (n + 1) = n + n + 1 :=
  Uklean.valide n (n + 1) (n + n) ⟨rfl, rfl⟩

-- La somme des n premiers nombres impairs est le carré de n.
theorem carre (n : Nat) : lumieres n = n ^ 2 := by
  induction n with
  | zero => rfl
  | succ n ih =>
    rw [lumieres, ih, ← angle n, Nat.pow_two, Nat.pow_two,
        Nat.succ_mul, Nat.mul_succ, Nat.add_assoc]

theorem cent_fenetres : lumieres 10 = 100 := by
  rw [carre]


-- Les lumières restent allumées. Le regard sélectionne une fenêtre.
theorem fenetre_unique {m k : Nat} (h : k < m) :
    (List.range m).filter (fun i => i == k) = [k] := by
  simp [List.filter_beq, List.count_range, h]

-- Les deux comptes portent sur la même façade.
theorem dernier_vers (k : Fin 100) :
    (List.range (lumieres 10)).length = 100 ∧
    ((List.range (lumieres 10)).filter (fun i => i == k.val)).length = 1 := by
  rw [cent_fenetres, List.length_range, fenetre_unique k.isLt]
  exact ⟨rfl, rfl⟩

end Fenetres

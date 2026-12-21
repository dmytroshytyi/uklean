-- Author : Dmytro Shytyi , date 20:12:2026
import Std

namespace Deduction

-- Chaque ligne contient l'action, l'objet et la valeur.
-- Un tiret reprend l'objet initial. Une action sans nombre porte zéro.
abbrev Evenement := String × String × Nat

def ukrainien : List Evenement := [
  ("debut", "fenetre", 1),
  ("ajout", "-", 3),
  ("ajout", "-", 5),
  ("ajout", "-", 7),
  ("carre", "-", 10),
  ("total", "fenetre", 100),
  ("cible", "fenetre", 0),
  ("reprise", "-", 0),
  ("resultat", "fenetre", 1)]
def francais : List Evenement := [
  ("debut", "fenetre", 1),
  ("ajout", "-", 3),
  ("ajout", "-", 5),
  ("ajout", "-", 7),
  ("carre", "-", 10),
  ("total", "fenetre", 100),
  ("cible", "fenetre", 0),
  ("reprise", "-", 0),
  ("resultat", "fenetre", 1)]
def anglais : List Evenement := [
  ("debut", "fenetre", 1),
  ("ajout", "-", 3),
  ("ajout", "-", 5),
  ("ajout", "-", 7),
  ("carre", "-", 10),
  ("total", "fenetre", 100),
  ("cible", "fenetre", 0),
  ("reprise", "-", 0),
  ("resultat", "fenetre", 1)]

theorem accord_fr : francais = ukrainien := rfl
theorem accord_en : anglais = ukrainien := rfl

-- a désigne le premier terme, d le pas et i l'indice à partir de zéro.
def ajout (a d i : Nat) := a + d * i

def cumul (a d : Nat) : Nat → Nat
  | 0 => 0
  | n + 1 => cumul a d n + ajout a d n

-- Chaque ajout observé doit respecter la progression.
theorem observation_1 : ajout 1 2 0 = 1 := by decide
theorem observation_2 : ajout 1 2 1 = 3 := by decide
theorem observation_3 : ajout 1 2 2 = 5 := by decide
theorem observation_4 : ajout 1 2 3 = 7 := by decide

-- La formule du double de la somme évite la division entière.
theorem somme (a d n : Nat) : 2 * cumul a d n + d * n = n * (2 * a + d * n) := by
  induction n <;> grind [cumul, ajout]

-- La somme des n premiers impairs vaut le carré de n.
theorem carre (n : Nat) : cumul 1 2 n = n ^ 2 := by
  induction n <;> grind [cumul, ajout]

-- Les dimensions annoncées donnent le même total.
theorem dimensions : 10 * 10 = 100 := by decide

-- Le cumul doit correspondre au total annoncé.
def quantite := cumul 1 2 10

theorem total : quantite = 100 := by
  unfold quantite
  have h := somme 1 2 10
  omega

-- Le décompte initial porte sur tous les indices.
theorem effectif : (List.range quantite).length = 100 := by
  rw [List.length_range, total]

-- Au moins un indice peut désigner la cible.
theorem cible_possible : Nonempty (Fin 100) := ⟨⟨0, by decide⟩⟩

inductive Portee where
  | tout
  | un

def selection {m : Nat} (k : Fin m) : Portee → List Nat
  | .tout => List.range m
  | .un => (List.range m).filter (fun i => i == k.val)

-- Le premier choix conserve tous les indices.
theorem tous {m : Nat} (k : Fin m) : (selection k .tout).length = m := by
  simp [selection]

-- Le second conserve exactement une occurrence de la cible.
theorem unique {m : Nat} (k : Fin m) : (selection k .un).length = 1 := by
  simp [selection, List.filter_beq, List.count_range, k.isLt]

def decompte (k : Fin 100) := (selection k .un).length

theorem resultat (k : Fin 100) : decompte k = 1 := by
  unfold decompte
  rw [unique]

-- Une seule des deux portées explique le résultat observé.
theorem portee_unique (k : Fin 100) (p : Portee) :
    (selection k p).length = 1 ↔ p = .un := by
  cases p <;> simp [tous, unique]


-- Remplacer les reprises implicites par le nom de l'objet.
def objet := "fenetre"
def expliciter (e : Evenement) : Evenement :=
  if e.2.1 = "-" then (e.1, objet, e.2.2) else e

theorem interpretation (k : Fin 100) : ukrainien.map expliciter = [
  ("debut", objet, ajout 1 2 0),
  ("ajout", objet, ajout 1 2 1),
  ("ajout", objet, ajout 1 2 2),
  ("ajout", objet, ajout 1 2 3),
  ("carre", objet, 10),
  ("total", objet, quantite),
  ("cible", objet, 0),
  ("reprise", objet, 0),
  ("resultat", objet, decompte k)] := by
  rw [total]
  rw [resultat]
  all_goals rfl

end Deduction

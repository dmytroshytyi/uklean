-- Author : Dmytro Shytyi , date 23:12:2026
-- Ce fragment est ajouté après le modèle Continu, sans dépendance externe.
namespace Variation
open Continu
def Ecart (x y d : Rat) := -(d) ≤ x-y ∧ x-y ≤ d
def taille (a : I) := max (-a.bas) a.haut

structure Regle where
  f : Formule
  lip : Boite → Rat
  preuve : ∀ b x y r, Dans x b → Dans y b → 0 ≤ r →
    (∀ i, Ecart (x i) (y i) r) → (f.image b).ok →
    Ecart (f.valeur x) (f.valeur y) (lip b * r)

def nombre (q : Rat) : Regle :=
  ⟨constante q, fun _ => 0, by simp [Ecart, constante]; grind⟩
def variableI (i : Nat) : Regle :=
  ⟨axe i, fun _ => 1, by
    intro b x y r _ _ _ h _
    simpa [axe] using h i⟩
def fixeUn (u : Regle) : Regle :=
  ⟨un u.f, fun _ => 0, by simp [un, unaire, Ecart]; grind⟩
def annule (u : Regle) : Regle :=
  ⟨differenceIdentique u.f, fun _ => 0, by simp [differenceIdentique, unaire, Ecart]; grind⟩

def neg (u : Regle) : Regle :=
  ⟨oppose u.f, u.lip, by
    intro b x y r hx hy hr h ok
    have hu := u.preuve b x y r hx hy hr h (Bool.and_eq_true_iff.mp ok).1
    change Ecart (-u.f.valeur x) (-u.f.valeur y) _
    unfold Ecart at *
    grind⟩

def absolu (u : Regle) : Regle :=
  ⟨Continu.module u.f, u.lip, by
    intro b x y r hx hy hr h ok
    have hu := u.preuve b x y r hx hy hr h (Bool.and_eq_true_iff.mp ok).1
    change Ecart (max (u.f.valeur x) (-u.f.valeur x)) (max (u.f.valeur y) (-u.f.valeur y)) _
    unfold Ecart at *
    grind⟩

def somme (u v : Regle) : Regle :=
  ⟨plus u.f v.f, fun b => u.lip b + v.lip b, by
    intro b x y r hx hy hr h ok
    have hu := u.preuve b x y r hx hy hr h (Bool.and_eq_true_iff.mp ok).1
    have hv := v.preuve b x y r hx hy hr h (Bool.and_eq_true_iff.mp ok).2
    change Ecart (u.f.valeur x + v.f.valeur x) (u.f.valeur y + v.f.valeur y) _
    unfold Ecart at *
    grind⟩

theorem facteur {x y d a m : Rat} (h : Ecart x y d) (ha : -m ≤ a ∧ a ≤ m) :
    Ecart (x*a) (y*a) (d*m) := by
  unfold Ecart at *
  have hd : 0 ≤ d := by grind
  have haut := Rat.mul_le_mul_of_nonneg_left ha.2 hd
  have bas := Rat.mul_le_mul_of_nonneg_left ha.1 hd
  have hh := extremites h.1 h.2 a
  grind

theorem ample {a : I} {x : Rat} (h : a.contient x) : -taille a ≤ x ∧ x ≤ taille a := by
  unfold taille
  unfold I.contient at h
  grind

def produit (u v : Regle) : Regle :=
  ⟨fois u.f v.f, fun b => u.lip b * taille (v.f.image b) + v.lip b * taille (u.f.image b), by
    intro b x y r hx hy hr h ok
    obtain ⟨ou,ov⟩ := Bool.and_eq_true_iff.mp ok
    have hu := u.preuve b x y r hx hy hr h ou
    have hv := v.preuve b x y r hx hy hr h ov
    have d := facteur hu (ample (v.f.borne b x hx ov))
    have e := facteur hv (ample (u.f.borne b y hy ou))
    change Ecart (u.f.valeur x * v.f.valeur x) (u.f.valeur y * v.f.valeur y) _
    unfold Ecart at *
    grind⟩

theorem ecartsMax {x y u v l k r : Rat} (h : Ecart x y (l*r)) (g : Ecart u v (k*r))
    (hr : 0 ≤ r) : Ecart (min x u) (min y v) (max l k * r) ∧
                   Ecart (max x u) (max y v) (max l k * r) := by
  have := Rat.mul_le_mul_of_nonneg_right (show l ≤ max l k by grind) hr
  have := Rat.mul_le_mul_of_nonneg_right (show k ≤ max l k by grind) hr
  unfold Ecart at *
  grind

def petitR (u v : Regle) : Regle :=
  ⟨petit u.f v.f, fun b => max (u.lip b) (v.lip b), by
    intro b x y r hx hy hr h ok
    obtain ⟨ou,ov⟩ := Bool.and_eq_true_iff.mp ok
    exact (ecartsMax (u.preuve b x y r hx hy hr h ou) (v.preuve b x y r hx hy hr h ov) hr).1⟩

def grandR (u v : Regle) : Regle :=
  ⟨grand u.f v.f, fun b => max (u.lip b) (v.lip b), by
    intro b x y r hx hy hr h ok
    obtain ⟨ou,ov⟩ := Bool.and_eq_true_iff.mp ok
    exact (ecartsMax (u.preuve b x y r hx hy hr h ou) (v.preuve b x y r hx hy hr h ov) hr).2⟩

theorem inverseEcart {x y m l r : Rat} (h : Ecart x y (l*r)) (hx : x ≠ 0) (hy : y ≠ 0)
    (ax : -m ≤ x⁻¹ ∧ x⁻¹ ≤ m) (ay : -m ≤ y⁻¹ ∧ y⁻¹ ≤ m) :
    Ecart x⁻¹ y⁻¹ (l*m*m*r) := by
  have d := facteur (facteur h ax) ay
  rw [Rat.mul_inv_cancel x hx, Rat.one_mul, Rat.mul_comm y, Rat.mul_assoc,
      Rat.mul_inv_cancel y hy, Rat.mul_one] at d
  unfold Ecart at *
  grind

def reciproque (u : Regle) : Regle :=
  ⟨inverse u.f, fun b => u.lip b * taille ((inverse u.f).image b) * taille ((inverse u.f).image b), by
    intro b x y r hx hy hr h ok
    have ou : (u.f.image b).ok := (Bool.and_eq_true_iff.mp ok).1
    have lx := u.f.borne b x hx ou
    have ly := u.f.borne b y hy ou
    have sep : 0 < (u.f.image b).bas ∨ (u.f.image b).haut < 0 :=
      of_decide_eq_true (Bool.and_eq_true_iff.mp ok).2
    unfold I.contient at lx ly
    exact inverseEcart (u.preuve b x y r hx hy hr h ou) (by grind) (by grind)
      (ample ((inverse u.f).borne b x hx ok)) (ample ((inverse u.f).borne b y hy ok))⟩

def exposant (u : Regle) (n : Nat) : Regle :=
  let v := if n % 2 = 0 then absolu u else u
  Nat.rec (motive := fun _ => Regle) (fixeUn u) (fun _ z => produit z v) n

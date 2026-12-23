-- Author : Dmytro Shytyi , date 23:12:2026
import Std
namespace Continu

structure I where
  bas : Rat
  haut : Rat
  ok : Bool := true

def fixe (r : Rat) : I := ⟨r,r,true⟩
def I.contient (a : I) (x : Rat) : Prop := a.bas ≤ x ∧ x ≤ a.haut
abbrev Boite := Nat → I
abbrev Position := Nat → Rat
def Dans (x : Position) (b : Boite) := ∀ i, (b i).contient (x i)

-- Le même terme porte sa valeur, son extension aux intervalles et la preuve
-- que cette extension couvre chaque point de la boîte.
structure Formule where
  valeur : Position → Rat
  image : Boite → I
  borne : ∀ b x, Dans x b → (image b).ok → (image b).contient (valeur x)

def constante (r : Rat) : Formule :=
  ⟨fun _ => r, fun _ => fixe r, by intros; exact ⟨Rat.le_refl, Rat.le_refl⟩⟩
def axe (i : Nat) : Formule :=
  ⟨fun x => x i, fun b => b i, by intro b x h _; exact h i⟩

def unaire (f : Rat → Rat) (g : I → I)
    (preuve : ∀ a x, a.contient x → (g a).ok → (g a).contient (f x)) (u : Formule) : Formule :=
  ⟨fun x => f (u.valeur x), fun b => { g (u.image b) with ok := (u.image b).ok && (g (u.image b)).ok },
    by
      intro b x hx h
      obtain ⟨h₁,h₂⟩ := Bool.and_eq_true_iff.mp h
      exact preuve _ _ (u.borne b x hx h₁) h₂⟩

def binaire (f : Rat → Rat → Rat) (g : I → I → I)
    (preuve : ∀ a b x y, a.contient x → b.contient y → (g a b).contient (f x y))
    (u v : Formule) : Formule :=
  ⟨fun x => f (u.valeur x) (v.valeur x),
   fun b => { g (u.image b) (v.image b) with ok := (u.image b).ok && (v.image b).ok },
   by
     intro b x hx h
     obtain ⟨hu,hv⟩ := Bool.and_eq_true_iff.mp h
     exact preuve _ _ _ _ (u.borne b x hx hu) (v.borne b x hx hv)⟩

def plus := binaire (· + ·) (fun a b => ⟨a.bas+b.bas, a.haut+b.haut, true⟩)
  (by simp only [I.contient]; grind)
def oppose := unaire (-·) (fun a => ⟨-a.haut,-a.bas,true⟩)
  (by simp only [I.contient]; grind)
def petit := binaire min (fun a b => ⟨min a.bas b.bas, min a.haut b.haut, true⟩)
  (by simp only [I.contient]; grind)
def grand := binaire max (fun a b => ⟨max a.bas b.bas, max a.haut b.haut, true⟩)
  (by simp only [I.contient]; grind)
def module := unaire (fun x => max x (-x))
  (fun a => ⟨max 0 (max a.bas (-a.haut)), max (-a.bas) a.haut, true⟩)
  (by simp only [I.contient]; grind)

theorem extremites {l h x : Rat} (hl : l ≤ x) (hh : x ≤ h) (t : Rat) :
    min (l*t) (h*t) ≤ x*t ∧ x*t ≤ max (l*t) (h*t) := by
  rcases (Rat.le_total : 0 ≤ t ∨ t ≤ 0) with hp|hn
  · have := Rat.mul_le_mul_of_nonneg_right hl hp
    have := Rat.mul_le_mul_of_nonneg_right hh hp
    grind
  · have hp : 0 ≤ -t := by grind
    have := Rat.mul_le_mul_of_nonneg_right hl hp
    have := Rat.mul_le_mul_of_nonneg_right hh hp
    grind

def fois := binaire (· * ·) (fun a b =>
  ⟨min (min (a.bas*b.bas) (a.haut*b.bas)) (min (a.bas*b.haut) (a.haut*b.haut)),
   max (max (a.bas*b.bas) (a.haut*b.bas)) (max (a.bas*b.haut) (a.haut*b.haut)), true⟩)
  (by
    intro a b x y hx hy
    have h₁ := extremites hx.1 hx.2 b.bas
    have h₂ := extremites hx.1 hx.2 b.haut
    have h₃ := extremites hy.1 hy.2 x
    rw [Rat.mul_comm b.bas, Rat.mul_comm b.haut, Rat.mul_comm y] at h₃
    simp only [I.contient]
    grind)

theorem renverser {a b : Rat} (h : a ≤ b) (s : 0 < a ∨ b < 0) : b⁻¹ ≤ a⁻¹ := by
  have ha : a ≠ 0 := by grind
  have hb : b ≠ 0 := by grind
  have hp : 0 < a*b := by
    rcases s with h₁|h₂
    · exact Rat.mul_pos h₁ (by grind)
    · have := Rat.mul_pos (a := -a) (b := -b) (by grind) (by grind)
      grind
  apply Rat.le_of_mul_le_mul_left _ hp
  rw [Rat.mul_assoc, Rat.mul_inv_cancel b hb, Rat.mul_comm a b, Rat.mul_assoc, Rat.mul_inv_cancel a ha]
  grind

def inverse := unaire (fun x => x⁻¹)
  (fun a => ⟨a.haut⁻¹, a.bas⁻¹, decide (0 < a.bas ∨ a.haut < 0)⟩)
  (by
    simp only [I.contient, decide_eq_true_eq]
    intro a x h s
    exact ⟨renverser h.2 (by grind), renverser h.1 (by grind)⟩)

def differenceIdentique := unaire (fun x => x - x) (fun _ => fixe 0)
  (by simp only [fixe, I.contient]; grind)

def un := unaire (fun _ => 1) (fun _ => fixe 1)
  (by intros; exact ⟨Rat.le_refl, Rat.le_refl⟩)

def puissance (u : Formule) (n : Nat) : Formule :=
  let v := if n % 2 = 0 then module u else u
  Nat.rec (motive := fun _ => Formule) (un u) (fun _ z => fois z v) n

-- La boîte est coupée en deux moitiés fermées, sans supprimer leur frontière.
inductive Plan where
  | fin
  | coupe (axe : Nat) (gauche droite : Plan)

def moitie (b : Boite) (i : Nat) (gauche : Bool) : Boite := fun j =>
  if j = i then
    let a := b i
    let m := (a.bas + a.haut) / 2
    if gauche then ⟨a.bas,m,true⟩ else ⟨m,a.haut,true⟩
  else b j

def couverture (f : Formule) (borne : Rat) (b : Boite) : Plan → Bool
  | .fin => (f.image b).ok && decide (borne ≤ (f.image b).bas)
  | .coupe i g d =>
    couverture f borne (moitie b i true) g && couverture f borne (moitie b i false) d

theorem partout {f : Formule} {q : Rat} {b : Boite} {x : Position} {p : Plan}
    (h : couverture f q b p) (hx : Dans x b) : q ≤ f.valeur x := by
  induction p generalizing b with
  | fin =>
    simp only [couverture, Bool.and_eq_true, decide_eq_true_eq] at h
    exact Rat.le_trans h.2 (f.borne b x hx h.1).1
  | coupe i g d ihg ihd =>
    simp only [couverture, Bool.and_eq_true] at h
    rcases (Rat.le_total : x i ≤ ((b i).bas+(b i).haut)/2 ∨ _ ≤ x i) with hg|hd
    · apply ihg h.1
      intro j
      by_cases hj : j = i
      · subst j
        simpa [moitie, I.contient] using And.intro (hx i).1 hg
      · simpa [moitie, hj] using hx j
    · apply ihd h.2
      intro j
      by_cases hj : j = i
      · subst j
        simpa [moitie, I.contient] using And.intro hd (hx i).2
      · simpa [moitie, hj] using hx j

def boite : List I → Boite
  | [], _ => fixe 0
  | a::_, 0 => a
  | _::s, n+1 => boite s n

def coord : List Rat → Position
  | [], _ => 0
  | a::_, 0 => a
  | _::s, n+1 => coord s n

def membre : List I → List Rat → Bool
  | [], [] => true
  | a::s, x::t => decide (a.bas ≤ x ∧ x ≤ a.haut) && membre s t
  | _, _ => false

theorem inclus {d : List I} {w : List Rat} (h : membre d w) : Dans (coord w) (boite d) := by
  induction d generalizing w with
  | nil =>
    cases w with
    | nil => intro i; simp [coord, boite, I.contient, fixe]
    | cons => contradiction
  | cons a s ih =>
    cases w with
    | nil => contradiction
    | cons z zs =>
      simp only [membre, Bool.and_eq_true, decide_eq_true_eq] at h
      intro i
      cases i with
      | zero => exact h.1
      | succ j => exact ih h.2 j

theorem maximum {f : Formule} {q : Rat} {b : Boite} {x : Position} {p : Plan}
    (h : couverture (oppose f) (-q) b p) (hx : Dans x b) : f.valeur x ≤ q := by
  have h₁ : -q ≤ -f.valeur x := partout h hx
  grind

-- Un réel de l'adhérence de l'image est représenté par une suite qui
-- approche les valeurs rationnelles à toute précision positive. Toute
-- extension continue sur la boîte fermée fournit une telle approximation.
def Approche (b : Boite) (f : Formule) (v : Nat → Rat) : Prop :=
  ∀ e : Rat, 0 < e → ∃ k : Nat, ∀ n ≥ k, ∃ x, Dans x b ∧
    f.valeur x - e ≤ v n ∧ v n ≤ f.valeur x + e

theorem limiteInf {b : Boite} {f : Formule} {q : Rat}
    (h : ∀ x, Dans x b → q ≤ f.valeur x) (v : Nat → Rat) (hv : Approche b f v) :
    ∀ e : Rat, 0 < e → ∃ k : Nat, ∀ n ≥ k, q - e ≤ v n := by
  intro e he
  obtain ⟨k, hk⟩ := hv e he
  refine ⟨k, ?_⟩
  intro n hn
  obtain ⟨x, hx, h₁, _⟩ := hk n hn
  have := h x hx
  grind

theorem limiteSup {b : Boite} {f : Formule} {q : Rat}
    (h : ∀ x, Dans x b → f.valeur x ≤ q) (v : Nat → Rat) (hv : Approche b f v) :
    ∀ e : Rat, 0 < e → ∃ k : Nat, ∀ n ≥ k, v n ≤ q + e := by
  intro e he
  obtain ⟨k, hk⟩ := hv e he
  refine ⟨k, ?_⟩
  intro n hn
  obtain ⟨x, hx, _, h₂⟩ := hk n hn
  have := h x hx
  grind

abbrev Point := List Rat × List Rat
def suite (v : List Rat) := String.intercalate " " (v.map toString)
def rendre (l : List Point) : String := String.intercalate "\n" (l.map fun p =>
  suite p.1 ++ " | " ++ suite p.2)
end Continu

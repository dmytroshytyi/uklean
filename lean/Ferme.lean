-- Author : Dmytro Shytyi , date 21:12:2026
import Std

namespace Ferme

-- Convention du domaine scolaire. Un bipède compte deux pattes et un
-- quadrupède en compte quatre. Une observation médicale sort de ce modèle.
inductive Espece where
  | poule | oie | cane | vache | lapin | chevre
  deriving DecidableEq

def Espece.formes : Espece → String × String × String
  | .poule => ("кури", "курей", "курми")
  | .oie => ("гуси", "гусей", "гусьми")
  | .cane => ("качки", "качок", "качками")
  | .vache => ("корови", "корів", "коровами")
  | .lapin => ("кролі", "кролів", "кролями")
  | .chevre => ("кози", "кіз", "козами")

def Espece.bipede : Espece → Bool
  | .poule | .oie | .cane => true
  | _ => false

inductive Donnee where
  | pattes (nombre : Nat) (cible : Espece)
  | double (premiere : Bool)
  | triple (premiere : Bool)

structure Probleme where
  nom : String
  reprise : Bool
  a : Espece
  b : Espece
  total : Nat
  fait : Donnee

def rapport (p : Probleme) (premiere : Bool) (mot : String) : String :=
  let (x, y) := if premiere then (p.a, p.b) else (p.b, p.a)
  s!"У нього {mot} більше {x.formes.2.1}, ніж {y.formes.2.1}. Скільки ніг у тварин разом?"

def source (p : Probleme) : String :=
  let debut := if p.nom.isEmpty then s!"На фермі є {p.total} тварин"
    else s!"Фермер {p.nom} має {p.total} тварин на своїй фермі"
  let tous := if p.reprise then "всі вони" else "всі"
  let fin := match p.fait with
    | .pattes n e => s!"Вони мають у цілому {n} ніг. Скільки з цих тварин є {e.formes.2.2}?"
    | .double a => rapport p a "вдвічі"
    | .triple a => rapport p a "втричі"
  s!"{debut}, {tous} або {p.a.formes.1}, або {p.b.formes.1}. {fin}"

def premiereBipede (p : Probleme) (premiere : Bool) := p.a.bipede == premiere

-- La reformulation contient les deux classes, les données et la cible.
def consigne (p : Probleme) : String :=
  let debut := s!"{p.a.formes.1} + {p.b.formes.1} = {p.total}. "
  let suite := match p.fait with
    | .pattes n e => s!"Ніг = {n}. Знайди кількість {e.formes.2.1}."
    | .double a => if a then s!"{p.a.formes.1} = 2 * {p.b.formes.1}. Знайди кількість ніг."
                   else s!"{p.b.formes.1} = 2 * {p.a.formes.1}. Знайди кількість ніг."
    | .triple a => if a then s!"{p.a.formes.1} = 3 * {p.b.formes.1}. Знайди кількість ніг."
                   else s!"{p.b.formes.1} = 3 * {p.a.formes.1}. Знайди кількість ніг."
  debut ++ suite

def modele (p : Probleme) (x y : Nat) : Prop :=
  x + y = p.total ∧ match p.fait with
    | .pattes n _ => 2*x + 4*y = n
    | .double a => if premiereBipede p a then x = 2*y else y = 2*x
    | .triple a => if premiereBipede p a then x = 3*y else y = 3*x

def resultat (p : Probleme) (x y : Nat) : Nat :=
  match p.fait with
  | .pattes _ e => if e.bipede then x else y
  | _ => 2*x + 4*y

theorem unique (p : Probleme) (x y u v : Nat) (h : modele p x y) (k : modele p u v) :
    x = u ∧ y = v := by
  unfold modele at h k
  cases e : p.fait <;> simp only [e] at h k
  · omega
  · split at h <;> rename_i cond <;> simp [cond] at k <;> omega
  · split at h <;> rename_i cond <;> simp [cond] at k <;> omega

def verifier (original candidat : List UInt8) (p : Probleme) : Bool :=
  original == (source p).toUTF8.data.toList && candidat == (consigne p).toUTF8.data.toList &&
  p.a.bipede != p.b.bipede &&
  match p.fait with
  | .pattes _ e => decide (e = p.a ∨ e = p.b)
  | _ => !p.nom.isEmpty

theorem certifier (original candidat : List UInt8) (p : Probleme)
    (h : verifier original candidat p = true) (x y : Nat) (solution : modele p x y) :
    original = (source p).toUTF8.data.toList ∧ candidat = (consigne p).toUTF8.data.toList ∧
    ∀ n : Nat, (∃ u v, modele p u v ∧ resultat p u v = n) ↔ n = resultat p x y := by
  simp only [verifier, Bool.and_eq_true, beq_iff_eq] at h
  refine ⟨h.1.1.1, h.1.1.2, fun n => ⟨?_, ?_⟩⟩
  · rintro ⟨u,v,k,rfl⟩
    obtain ⟨rfl,rfl⟩ := unique p x y u v solution k
    rfl
  · rintro rfl
    exact ⟨x,y,solution,rfl⟩

end Ferme

-- Author : Dmytro Shytyi , date 21:12:2026
import Lean

namespace Documenter

-- Les indices de de Bruijn ne dépendent pas du nom choisi par l'auteur.
inductive Terme where
  | var (indice : Nat)
  | lit (n : Nat)
  | plus (x y : Terme)
  | moins (x y : Terme)
  | fois (x y : Terme)
  deriving Lean.ToExpr

inductive Formule where
  | egal (x y : Terme)
  | inf (x y : Terme)
  | auPlus (x y : Terme)
  | neg (p : Formule)
  | et (p q : Formule)
  | ou (p q : Formule)
  | implique (p q : Formule)
  | equiv (p q : Formule)
  | tout (p : Formule)
  | existe (p : Formule)
  deriving Lean.ToExpr

def Terme.valeur (env : List Nat) : Terme → Nat
  | .var i => env[i]?.getD 0
  | .lit n => n
  | .plus x y => x.valeur env + y.valeur env
  | .moins x y => x.valeur env - y.valeur env
  | .fois x y => x.valeur env * y.valeur env

def Formule.sens (env : List Nat) : Formule → Prop
  | .egal x y => x.valeur env = y.valeur env
  | .inf x y => x.valeur env < y.valeur env
  | .auPlus x y => x.valeur env ≤ y.valeur env
  | .neg p => ¬ p.sens env
  | .et p q => p.sens env ∧ q.sens env
  | .ou p q => p.sens env ∨ q.sens env
  | .implique p q => p.sens env → q.sens env
  | .equiv p q => p.sens env ↔ q.sens env
  | .tout p => ∀ n : Nat, p.sens (n :: env)
  | .existe p => ∃ n : Nat, p.sens (n :: env)

structure Document (enonce : Prop) where
  arbre : Formule
  fidele : arbre.sens [] = enonce

inductive Langue where | uk | fr | en

def Langue.choix (l : Langue) (uk fr en : String) : String :=
  match l with
  | .uk => uk
  | .fr => fr
  | .en => en

def Terme.texte (n : Nat) : Terme → String
  | .var i => s!"x{n-i}"
  | .lit k => toString k
  | .plus x y => s!"({x.texte n} + {y.texte n})"
  | .moins x y => s!"({x.texte n} ∸ {y.texte n})"
  | .fois x y => s!"({x.texte n} × {y.texte n})"

def Formule.texte (l : Langue) (n : Nat) : Formule → String
  | .egal x y => x.texte n ++ l.choix " дорівнює " " est égal à " " equals " ++ y.texte n
  | .inf x y => x.texte n ++ l.choix " менше за " " est inférieur à " " is less than " ++ y.texte n
  | .auPlus x y => x.texte n ++ l.choix " не перевищує " " ne dépasse pas " " is at most " ++ y.texte n
  | .neg p => l.choix "Неправда, що " "Il est faux que " "It is false that " ++ s!"({p.texte l n})"
  | .et p q => s!"({p.texte l n})" ++ l.choix " і " " et " " and " ++ s!"({q.texte l n})"
  | .ou p q => s!"({p.texte l n})" ++ l.choix " або " " ou " " or " ++ s!"({q.texte l n})"
  | .implique p q => l.choix "Якщо " "Si " "If " ++ s!"({p.texte l n})" ++
      l.choix ", то " ", alors " ", then " ++ s!"({q.texte l n})"
  | .equiv p q => s!"({p.texte l n})" ++
      l.choix " тоді й лише тоді, коли " " si et seulement si " " if and only if " ++ s!"({q.texte l n})"
  | .tout p => l.choix "Для кожного " "Pour tout " "For every " ++ s!"x{n+1} ∈ ℕ, ({p.texte l (n+1)})"
  | .existe p => l.choix "Існує " "Il existe " "There exists " ++ s!"x{n+1} ∈ ℕ" ++
      l.choix ", для якого " " tel que " " such that " ++ s!"({p.texte l (n+1)})"

def Document.textes {p : Prop} (d : Document p) : String :=
  String.intercalate "\n" ([Langue.uk, .fr, .en].map fun l => d.arbre.texte l 0 ++ ".")

open Lean Elab

-- Lire le type élaboré d'une déclaration déjà présente dans Lean. Le
-- constructeur Document.mk exige en plus une égalité vérifiée par le noyau.
private def terme : Nat → Expr → Option Terme
  | 0, _ => none
  | k+1, e => do
    let e := e.consumeMData
    if let .bvar i := e then return .var i
    if let .lit (.natVal n) := e then return .lit n
    let args := e.getAppArgs
    if e.isAppOfArity ``OfNat.ofNat 3 then return ← terme k args[1]!
    if e.isAppOfArity ``Nat.succ 1 then return .plus (← terme k args[0]!) (.lit 1)
    guard (args.size ≥ 2)
    let x ← terme k args[args.size-2]!
    let y ← terme k args[args.size-1]!
    match e.getAppFn.constName? with
    | some ``HAdd.hAdd | some ``Nat.add => return .plus x y
    | some ``HSub.hSub | some ``Nat.sub => return .moins x y
    | some ``HMul.hMul | some ``Nat.mul => return .fois x y
    | _ => none

private def formule : Nat → Expr → Option Formule
  | 0, _ => none
  | k+1, e => do
    let e := e.consumeMData
    if let .forallE _ a b _ := e then
      if a.isConstOf ``Nat then return .tout (← formule k b)
      guard (!b.hasLooseBVar 0)
      return .implique (← formule k a) (← formule k (b.instantiate1 (mkConst ``True.intro)))
    if e.isAppOfArity ``Not 1 then return .neg (← formule k e.appArg!)
    if e.isAppOfArity ``Exists 2 then
      let .lam _ a b _ := e.appArg! | none
      guard (a.isConstOf ``Nat)
      return .existe (← formule k b)
    let args := e.getAppArgs
    guard (args.size ≥ 2)
    let x := args[args.size-2]!
    let y := args[args.size-1]!
    match e.getAppFn.constName? with
    | some ``And => return .et (← formule k x) (← formule k y)
    | some ``Or => return .ou (← formule k x) (← formule k y)
    | some ``Iff => return .equiv (← formule k x) (← formule k y)
    | some ``Eq => return .egal (← terme k x) (← terme k y)
    | some ``Ne => return .neg (.egal (← terme k x) (← terme k y))
    | some ``LT.lt => return .inf (← terme k x) (← terme k y)
    | some ``LE.le => return .auPlus (← terme k x) (← terme k y)
    | some ``GT.gt => return .inf (← terme k y) (← terme k x)
    | some ``GE.ge => return .auPlus (← terme k y) (← terme k x)
    | _ => none

elab "documenter% " id:ident : term => do
  let nom ← realizeGlobalConstNoOverloadWithInfo id
  let info ← getConstInfo nom
  let .thmInfo thm := info | throwError "Théorème attendu."
  let some f := formule 128 thm.type | throwError "Théorème hors du fragment arithmétique."
  let doc := mkApp3 (mkConst ``Document.mk) thm.type (toExpr f) (← Meta.mkEqRefl thm.type)
  Meta.check doc
  return doc

end Documenter

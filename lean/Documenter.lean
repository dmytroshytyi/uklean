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
  deriving Lean.ToExpr, DecidableEq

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
  deriving Lean.ToExpr, DecidableEq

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

-- Le lecteur connaît uniquement la langue et le nombre de variables liées.
-- Les parenthèses rendent explicites la portée et l'ordre des opérations.
private abbrev Lecture (α : Type) := List Char → Option (α × List Char)

private def retirer (s : List Char) (mot : String) : Option (List Char) := do
  let cs := mot.toList
  guard (s.take cs.length == cs)
  return s.drop cs.length

private def entier : Lecture Nat := fun s => do
  let (cs, fin) := s.span Char.isDigit
  guard (!cs.isEmpty && (cs.length == 1 || cs.head? != some '0'))
  return (cs.foldl (fun x c => 10*x + (c.toNat - 48)) 0, fin)

private def lireTerme : Nat → Nat → Lecture Terme
  | 0, _, _ => none
  | _+1, n, 'x' :: s => do
    let (i, fin) ← entier s
    guard (0 < i && i ≤ n)
    return (.var (n-i), fin)
  | k+1, n, '(' :: s => do
    let (a, s) ← lireTerme k n s
    let ' ' :: op :: ' ' :: s := s | none
    let (b, ')' :: fin) ← lireTerme k n s | none
    match op with
    | '+' => return (.plus a b, fin)
    | '∸' => return (.moins a b, fin)
    | '×' => return (.fois a b, fin)
    | _ => none
  | _+1, _, s => do
    let (i, fin) ← entier s
    return (.lit i, fin)

private def operateur {α : Type} (s : List Char) (choix : List (String × α)) :
    Option (α × List Char) :=
  choix.findSome? fun (mot, op) => (retirer s mot).map (op, ·)

private def lireFormule (l : Langue) : Nat → Nat → Lecture Formule
  | 0, _, _ => none
  | k+1, n, s => do
    let mot := l.choix
    if let some (a, suite) := lireTerme 128 n s then
      let (op, suite) ← operateur suite [
        (mot " дорівнює " " est égal à " " equals ", Formule.egal),
        (mot " менше за " " est inférieur à " " is less than ", Formule.inf),
        (mot " не перевищує " " ne dépasse pas " " is at most ", Formule.auPlus)]
      let (b, fin) ← lireTerme 128 n suite
      return (op a b, fin)
    if let some suite := retirer s (mot "Неправда, що (" "Il est faux que (" "It is false that (") then
      let (a, ')' :: fin) ← lireFormule l k n suite | none
      return (.neg a, fin)
    if let some (tout, suite) := operateur s [
        (mot "Для кожного " "Pour tout " "For every ", true),
        (mot "Існує " "Il existe " "There exists ", false)] then
      let suite ← retirer suite s!"x{n+1} ∈ ℕ"
      let suite ← retirer suite (if tout then ", (" else
        mot ", для якого (" " tel que (" " such that (")
      let (a, ')' :: fin) ← lireFormule l k (n+1) suite | none
      return (if tout then .tout a else .existe a, fin)
    let (condition, suite) ← operateur s [(mot "Якщо (" "Si (" "If (", true), ("(", false)]
    let (a, ')' :: suite) ← lireFormule l k n suite | none
    let (op, suite) ← operateur suite (if condition then
        [(mot ", то (" ", alors (" ", then (", Formule.implique)]
      else
        [(mot " і (" " et (" " and (", Formule.et),
         (mot " або (" " ou (" " or (", Formule.ou),
         (mot " тоді й лише тоді, коли (" " si et seulement si (" " if and only if (", Formule.equiv)])
    let (b, ')' :: fin) ← lireFormule l k n suite | none
    return (op a b, fin)

def relire (l : Langue) (s : String) : Option Formule := do
  let (f, ['.']) ← lireFormule l 128 0 s.toList | none
  return f

def rediger (f : Formule) (l : Langue) := f.texte l 0 ++ "."

def lectures (f : Formule) : List (Option Formule) :=
  [Langue.uk, .fr, .en].map fun l => relire l (rediger f l)

structure Document (enonce : Prop) where
  arbre : Formule
  fidele : arbre.sens [] = enonce
  relu : lectures arbre = [some arbre, some arbre, some arbre]

def Document.textes {p : Prop} (d : Document p) : String :=
  String.intercalate "\n" ([Langue.uk, .fr, .en].map (rediger d.arbre))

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
  let arbre := toExpr f
  let retour ← Meta.mkEqRefl (toExpr [some f, some f, some f])
  let doc := mkApp4 (mkConst ``Document.mk) thm.type arbre (← Meta.mkEqRefl thm.type) retour
  Meta.check doc
  return doc

end Documenter

-- Author : Dmytro Shytyi , date 23:12:2026
import Relations

namespace Relations

-- Explorer toutes les parties du domaine annoncé, y compris le texte seul.
-- Le numéro d'une question est toujours celui du texte initial.
def fermee (p : Phrase) := p.question && !p.conclusion.mots.any (·.startsWith "$")

def signe (fs : List Motif) (m : Motif) : Nat :=
  (if fs.contains m then 1 else 0) + (if fs.contains (contraire m) then 2 else 0)

def cibles (ps : List Phrase) (fs : List Motif) (mode : Nat) : List (Motif × Nat) :=
  ps.zipIdx.foldl (fun vus (p,i) =>
    if fermee p && signe fs p.conclusion == mode &&
       !vus.any (fun x => x.1.mots == p.conclusion.mots)
    then vus ++ [(p.conclusion,i+1)] else vus) []

-- Un bit par combinaison locale. La colonne i alterne des blocs de 2^i
-- zéros et de 2^i uns. Les groupes ne partagent aucune opération.
structure Lot where
  indices : List Nat
  plein : Nat
  colonnes : List Nat
  deriving Inhabited

def colonne (n i : Nat) : Nat := Id.run do
  let k := 1 <<< i
  let mut v := ((1 <<< k) - 1) <<< k
  for j in [i+1:n] do v := v ||| (v <<< (1 <<< j))
  return v

def lot (ids : List Nat) : Lot :=
  let n := ids.length
  ⟨ids, (1 <<< (1 <<< n)) - 1, (List.range n).map (colonne n)⟩

def deplier (indices : List Nat) (m : Nat) : Nat :=
  indices.zipIdx.foldl (fun x (i,j) => if m.testBit j then x ||| (1 <<< i) else x) 0

def projeter (indices : List Nat) (m : Nat) : Nat :=
  indices.zipIdx.foldl (fun x (i,j) => if m.testBit i then x ||| (1 <<< j) else x) 0

structure Instance where
  but : Nat
  filtre : Nat
  appuis : List Nat

-- Reconstruire les substitutions sur la clôture maximale. Chaque
-- implication et chaque paire de signes doivent rester dans leur groupe.
-- Un fait de départ est invariant lorsque les seules opérations sont des ajouts.
def compilerLots (ps : List Phrase) (u fixes : List Motif) (variables : List Nat)
    (retrait : Bool) (origines groupes : Array Nat) (lots : Array Lot) :
    Option (List Instance) := do
  let mut regles := []
  for (m,j) in u.zipIdx do
    let k := u.idxOf (contraire m)
    guard (k == u.length || groupes[j]! == groupes[k]!)
  for (p,i) in ps.zipIdx do
    if p.question then continue
    for e in joindre u p.conditions [] do
      let m := remplacer e p.conclusion
      if fixes.contains m then continue
      let but := u.idxOf m
      let g := groupes[but]!
      let l := lots[g]!
      let v := variables.idxOf i
      let mut filtre := l.plein
      if v < variables.length then
        guard (origines[v]! == g)
        let bit := l.colonnes[l.indices.idxOf v]!
        filtre := if retrait then l.plein ^^^ bit else bit
      let mut appuis := []
      for q in p.conditions do
        let a := remplacer e q
        if fixes.contains a then continue
        let k := u.idxOf a
        guard (k < u.length && groupes[k]! == g)
        appuis := k :: appuis
      regles := ⟨but,filtre,appuis⟩ :: regles
  return regles.reverse

def tableaux (u fixes : List Motif) (groupes : Array Nat) (lots : Array Lot)
    (regles : List Instance) : Option (Array Nat) := do
  let mut t := (u.zipIdx.map fun (m,i) =>
    if fixes.contains m then lots[groupes[i]!]!.plein else 0).toArray
  for _ in [0:u.length+1] do
    let mut change := false
    for r in regles do
      let mut v := r.filtre
      for j in r.appuis do v := v &&& t[j]!
      let avant := t[r.but]!
      let apres := avant ||| v
      if avant != apres then
        change := true
        t := t.set! r.but apres
    if !change then return t
  failure

structure Cible where
  groupe : Nat
  pour : Nat
  contre : Nat
  deriving Inhabited

def situer (u : List Motif) (groupes t : Array Nat) (m : Motif) : Cible :=
  let a := u.idxOf m
  let b := u.idxOf (contraire m)
  ⟨groupes[min a b]?.getD 0, t[a]?.getD 0, t[b]?.getD 0⟩

-- classes[k] est l'ensemble des lignes qui satisfont exactement k tests.
def classes (admis : Nat) (tests : List Nat) : Array Nat := Id.run do
  let mut lignes := #[admis]
  for test in tests do
    let mut suite := #[]
    let mut precedent := 0
    for v in lignes do
      let oui := v &&& test
      suite := suite.push ((v ^^^ oui) ||| precedent)
      precedent := oui
    lignes := suite.push precedent
  return lignes

-- Compter les bits en regroupant deux à deux les blocs de même taille.
def compter (l : Lot) (x : Nat) : Nat := Id.run do
  if x == 0 then return 0
  let mut v := x
  for (col,i) in l.colonnes.zipIdx do
    let bas := l.plein ^^^ col
    v := (v &&& bas) + ((v >>> (1 <<< i)) &&& bas)
  return v

def premierBit (x : Nat) := (x ^^^ (x-1)).log2

def premiers (l : Lot) (x : Nat) : List Nat := Id.run do
  let mut v := x
  let mut resultat := []
  for _ in [0:64] do
    if v == 0 then break
    resultat := deplier l.indices (premierBit v) :: resultat
    v := v &&& (v-1)
  return resultat.reverse

structure Variante where
  masque : Nat
  cout : Nat
  gain : Nat
  deriving Inhabited
def domineOuEgale (x y : Variante) : Bool :=
  x.gain > y.gain || (x.gain == y.gain && x.cout <= y.cout)

def meilleures (xs : List Variante) :=
  xs.filter fun x => x.gain > 0 && xs.all (domineOuEgale x)

theorem choixOptimal {xs : List Variante} {x : Variante} (hx : x ∈ meilleures xs)
    {y : Variante} (hy : y ∈ xs) :
    y.gain < x.gain ∨ (x.gain = y.gain ∧ x.cout ≤ y.cout) := by
  simp only [meilleures, List.mem_filter, Bool.and_eq_true] at hx
  have h := List.all_eq_true.mp hx.2.2 y hy
  simpa [domineOuEgale] using h

structure Profil where
  front : List Variante
  gagnants : Nat
  total : Nat
  deriving Inhabited

-- Deux optimums indépendants donnent un optimum du produit lorsque les
-- gains et les coûts sont additifs. Une égalité conserve les deux coûts.
theorem optimumProduit (a b x y : Variante) (ha : domineOuEgale a x = true)
    (hb : domineOuEgale b y = true) :
    x.gain + y.gain < a.gain + b.gain ∨
    (a.gain + b.gain = x.gain + y.gain ∧ a.cout + b.cout ≤ x.cout + y.cout) := by
  simp [domineOuEgale] at ha hb
  omega

-- Pour chaque coût, prendre le premier masque au gain maximal. Un
-- palier dominé ne peut devenir utile en ajoutant un groupe indépendant.
def frontiere (xs : List Variante) : List Variante := Id.run do
  let mut front := []
  let mut gain := 0
  for x in xs do
    if x.gain > gain || x.cout == 0 then
      front := x :: front
      gain := x.gain
  return front.reverse

def profil (l : Lot) (admis : Nat) (buts : List Cible) : Profil := Id.run do
  let couts := classes admis l.colonnes
  let gains := classes admis (buts.map fun x => x.pour ^^^ x.contre)
  let mut xs : List Variante := []
  for (v,k) in couts.toList.zipIdx do
    for j in [0:gains.size] do
      let g := gains.size - 1 - j
      let choix := v &&& gains[g]!
      if choix != 0 then
        xs := ⟨deplier l.indices (premierBit choix), k, g⟩ :: xs
        break
  let front := frontiere xs.reverse
  let opt := (meilleures front).headD default
  let gagnants := couts[opt.cout]! &&& gains[opt.gain]!
  return ⟨front, gagnants, compter l gagnants⟩

def combiner (a b : List Variante) : List Variante :=
  let xs := a.flatMap fun x => b.map fun y =>
    Variante.mk (x.masque ||| y.masque) (x.cout+y.cout) (x.gain+y.gain)
  frontiere (xs.mergeSort fun x y =>
    x.cout < y.cout || (x.cout == y.cout && (x.gain > y.gain ||
      (x.gain == y.gain && x.masque <= y.masque))))

-- Les statistiques utilisent tous les gagnants, même quand les exemples
-- imprimés sont limités aux 64 premiers masques.
def bilanLots (lots : Array Lot) (groupes : List Nat) (profils : Array Profil)
    (buts : List Cible) (obs : List (Option Cible)) (questions : List Nat)
    (couverture : List Nat) (annonce paliers : List (List Nat)) : Bool := Id.run do
  let mut front : List Variante := [default]
  let mut total := 1
  let mut lignes := 0
  let mut exemples := [0]
  let mut commun := 0
  for i in groupes do
    let p := profils[i]!
    let l := lots[i]!
    front := combiner front p.front
    total := total * p.total
    lignes := lignes + (1 <<< l.indices.length)
    let locaux := premiers l p.gagnants
    exemples := ((exemples.flatMap fun a => locaux.map (a ||| ·)).mergeSort).take 64
    for (j,col) in l.indices.zip l.colonnes do
      if p.gagnants &&& col == p.gagnants then commun := commun ||| (1 <<< j)
  let opt := front.getLast!
  let stables := buts.map fun q =>
    let w := profils[q.groupe]!.gagnants
    let a := w &&& q.pour
    let b := w &&& q.contre
    if (a != 0 && a != w) || (b != 0 && b != w) then 0 else
      (if a == w then 1 else 0) + (if b == w then 2 else 0)
  if couverture != (1 <<< obs.length) :: lignes ::
      (if opt.gain == 0 then 0 else total) :: stables then return false
  let mut precision := [0,0,0]
  let mut garanti := 0
  for (m,i) in obs.zipIdx do
    let some q := m | continue
    let l := lots[q.groupe]!
    let p := profils[q.groupe]!
    let un := p.gagnants &&& (q.pour ^^^ q.contre)
    let oui := compter l (un &&& q.pour) * (total / p.total)
    let non := compter l (un &&& q.contre) * (total / p.total)
    if min oui non > garanti then
      garanti := min oui non
      precision := [i+1,total-non,total-oui]
  let reponses := fun m => buts.map fun q =>
    let indice := projeter lots[q.groupe]!.indices m
    (if q.pour.testBit indice then 1 else 0) + (if q.contre.testBit indice then 2 else 0)
  let attentes := (front.drop 1).dropLast.map fun x =>
    x.gain :: x.cout :: x.masque :: reponses x.masque
  let solutions := if opt.gain == 0 then [] else exemples.map fun m => m :: reponses m
  return paliers == attentes &&
    annonce == ([opt.gain,opt.cout,commun] ++ precision) :: questions :: solutions

def verifierBilan (ps : List Phrase) (fs : List Motif) (options : List (Phrase × Origine))
    (retraits : List Nat) (tours : Nat) (origines groupes : List Nat)
    (libelles : List String) (couverture : List Nat) (annonce paliers : List (List Nat)) : Bool := Id.run do
  let n := options.length + retraits.length
  if n == 0 || n > 52 || origines.length != n || tours > 1024 ||
      ps.length + options.length > 256 || options.isEmpty == retraits.isEmpty then return false
  let ajouts := options.map Prod.fst
  if !(options.all fun (p,o) => bienFormee p && !p.question && origineValide ps fs p o)
    then return false
  if !(retraits.all fun i => match ps[i]? with
    | none => false
    | some p => !p.question && p.conditions.isEmpty && p.conclusion.mots.head? != some "Аналогія")
    then return false
  let noms := (ajouts.map fun p =>
    ((String.intercalate " " (restituer p)).replace " ," ",").replace " ." ".") ++
    retraits.map fun i => toString (i+1)
  if noms != libelles || noms.eraseDups.length != n then return false
  let texte := ps ++ ajouts
  let u := calcul texte tours
  if !sature texte u || u.length != groupes.length then return false
  let retrait := !retraits.isEmpty
  let variables := if retrait then retraits else (List.range n).map (ps.length + ·)
  let ids := origines.eraseDups
  if ids.head? != some 0 || !ids.all (· < n) || !groupes.all ids.contains then return false
  let mut lots := Array.replicate n (lot [])
  for g in ids do
    let is := (List.range n).filter fun i => origines[i]? == some g
    if is.length > 22 then return false
    lots := lots.set! g (lot is)
  let fixes := if retrait then [] else fs
  let some regles := compilerLots texte u fixes variables retrait origines.toArray groupes.toArray lots
    | return false
  let some t := tableaux u fixes groupes.toArray lots regles | return false
  let lieu := situer u groupes.toArray t
  let ciblesInitiales := cibles ps fs (if retrait then 3 else 0)
  let buts := ciblesInitiales.map fun q => lieu q.1
  let obs := if retrait then List.replicate n none else
    ajouts.map fun p => if p.conditions.isEmpty then some (lieu {p.conclusion with negatif := false}) else none
  let mut valides := lots.map Lot.plein
  if retrait then
    for p in ps do
      if !fermee p || signe fs p.conclusion == 0 then continue
      let q := lieu p.conclusion
      valides := valides.set! q.groupe (valides[q.groupe]! &&& (q.pour ||| q.contre))
  else
    for m in u do
      if fs.contains m then continue
      let q := lieu m
      let v := valides[q.groupe]!
      valides := valides.set! q.groupe (v ^^^ (v &&& q.pour &&& q.contre))
  let mut profils := Array.replicate n (default : Profil)
  for g in ids do
    if !(valides[g]!).testBit 0 then return false
    let p := profil lots[g]! valides[g]! (buts.filter (·.groupe == g))
    profils := profils.set! g p
  return bilanLots lots ids profils buts obs (ciblesInitiales.map Prod.snd) couverture annonce paliers

end Relations

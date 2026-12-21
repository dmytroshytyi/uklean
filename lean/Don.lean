-- Author : Dmytro Shytyi , date 21:12:2026
import Std

namespace Don

-- Le stock initial appartient à une seule personne. Le sens du mouvement
-- dépend des deux rôles et non de leur ordre dans la phrase.
structure Passage where
  donneur : String
  destinataire : String
  objet : String
  quantite : Nat
  deriving DecidableEq

def solde (p : Passage) (titulaire objet : String) (avant : Nat) : Option Nat :=
  if p.donneur = p.destinataire ∨ objet ≠ p.objet then none
  else if titulaire = p.destinataire then some (avant + p.quantite)
  else if titulaire = p.donneur ∧ p.quantite ≤ avant then some (avant - p.quantite)
  else none

-- Le compte de l'autre personne peut être inconnu. Pour toute paire
-- de soldes réalisables, la somme des deux comptes reste constante.
theorem conservation (p : Passage) (a b : Nat)
    (distincts : p.donneur ≠ p.destinataire) (disponible : p.quantite ≤ a) :
    solde p p.donneur p.objet a = some (a - p.quantite) ∧
    solde p p.destinataire p.objet b = some (b + p.quantite) ∧
    a - p.quantite + (b + p.quantite) = a + b := by
  simp [solde, distincts, disponible]
  omega

-- Ce lexique contient les lectures VESUM avant toute attribution des rôles.
-- Une même forme peut figurer dans plusieurs cas ou avoir plusieurs lemmes.
inductive Cas where
  | nominatif | genitif | datif | masculin | feminin | un | deux | cinq
  deriving DecidableEq

abbrev Lexique := List (Cas × String × String)

def lemmes (lex : Lexique) (cas : Cas) (mot : String) : List String :=
  lex.filterMap fun (c, forme, lemme) =>
    if c = cas ∧ forme = mot then some lemme else none

-- Seuls les séparateurs déclarés disparaissent. Un caractère inconnu
-- reste dans le mot et empêche son identification.
def minuscule (c : Char) : Char :=
  match c with
  | 'І' => 'і' | 'Ї' => 'ї' | 'Є' => 'є' | 'Ґ' => 'ґ'
  | '’' | 'ʼ' => '\''
  | _ => if 'А' ≤ c ∧ c ≤ 'Я' then Char.ofNat (c.toNat + 32) else c

def decouper (texte : String) : List String :=
  let chars := texte.toList.flatMap fun c =>
    match c with
    | ' ' | '\t' | '\r' | '\n' | '\u00a0' | '\u202f' => [' ']
    | '.' | '?' => [' ', c, ' ']
    | _ => [minuscule c]
  ((chars.splitOn ' ').map String.ofList).filter fun m => !m.isEmpty

-- Chaque rang apparaît au plus une fois. Le cardinal doit être lu en entier.
def petit (mot : String) : Option Nat :=
  match mot with
  | "одна" | "одну" | "одне" | "одно" => some 1
  | "дві" => some 2
  | _ => ["нуль", "один", "два", "три", "чотири", "п'ять", "шість", "сім",
          "вісім", "дев'ять", "десять", "одинадцять", "дванадцять", "тринадцять",
          "чотирнадцять", "п'ятнадцять", "шістнадцять", "сімнадцять",
          "вісімнадцять", "дев'ятнадцять"].idxOf? mot

def rang (n : Nat) (formes mots : List String) : Nat × List String :=
  match mots with
  | [] => (0, [])
  | m :: suite => match formes.idxOf? m with
    | some i => (n + i, suite)
    | none => (0, mots)

def milliers : List String → Nat × List String
  | "тисяча" :: suite | "тисячу" :: suite
  | "одна" :: "тисяча" :: suite | "одну" :: "тисячу" :: suite => (1, suite)
  | "дві" :: "тисячі" :: suite => (2, suite)
  | m :: f :: suite =>
    let n := (petit m).getD 0
    if (3 ≤ n ∧ n ≤ 4 ∧ f = "тисячі") ∨ (5 ≤ n ∧ n ≤ 9 ∧ f = "тисяч") then
      (n, suite)
    else (0, m :: f :: suite)
  | mots => (0, mots)

def nombre (mots : List String) : Option Nat := do
  if let [s] := mots then
    let cs := s.toList
    if cs.all Char.isDigit then
      guard (cs ≠ [] ∧ cs.length ≤ 4 ∧ (cs.length = 1 ∨ cs.head? ≠ some '0'))
      return cs.foldl (fun n c => 10*n + (c.toNat - 48)) 0
    if s = "нуль" then return 0
  let (m, suite) := milliers mots
  let (c, suite) := rang 1 ["сто", "двісті", "триста", "чотириста", "п'ятсот",
    "шістсот", "сімсот", "вісімсот", "дев'ятсот"] suite
  let (d, suite) := rang 2 ["двадцять", "тридцять", "сорок", "п'ятдесят",
    "шістдесят", "сімдесят", "вісімдесят", "дев'яносто"] suite
  let u ← match suite with
    | [] => some 0
    | [s] => (petit s).filter fun v => v > 0 && (d == 0 || v < 10)
    | _ => none
  let n := 1000*m + 100*c + 10*d + u
  guard (n > 0)
  return n

def accord (n : Nat) : Cas :=
  if 11 ≤ n % 100 ∧ n % 100 ≤ 14 then .cinq
  else if n % 10 = 1 then .un
  else if 2 ≤ n % 10 ∧ n % 10 ≤ 4 then .deux
  else .cinq

def lot (lex : Lexique) (mots : List String) : Option (Nat × String) := do
  let forme ← mots.getLast?
  let n ← nombre mots.dropLast
  let [objet] := lemmes lex (accord n) forme | none
  return (n, objet)

def possession (lex : Lexique) (titulaire : String) (mots : List String) :
    Option (Nat × String) := do
  let a :: b :: suite := mots | none
  if ["в", "у"].contains a then
    guard ((lemmes lex .genitif b).contains titulaire)
    if let v :: reste := suite then
      if ["було", "є", "була", "був", "були"].contains v then return ← lot lex reste
    lot lex suite
  else
    guard (lemmes lex .nominatif a = [titulaire] ∧ ["має", "мав", "мала"].contains b)
    lot lex suite

def question (lex : Lexique) (mots : List String) : Option (String × String) := do
  let "скільки" :: forme :: suite := mots | none
  let [objet] := lemmes lex .cinq forme | none
  let fin := match suite with
    | "тепер" :: reste | "зараз" :: reste => reste
    | _ => suite
  let cas ← match fin with
    | ["має", nom] => some (Cas.nominatif, nom)
    | [p, nom] | ["залишилося", p, nom] | ["залишилось", p, nom] =>
      if p = "у" ∨ p = "в" then some (Cas.genitif, nom) else none
    | _ => none
  let [cible] := lemmes lex cas.1 cas.2 | none
  return (cible, objet)

def verbe (mot : String) : Bool :=
  ["дав", "дала", "дає", "давав", "давала", "віддав", "віддала", "віддає",
   "віддавав", "віддавала", "передав", "передала", "передає", "передавав",
   "передавала", "подарував", "подарувала", "дарує", "дарував", "дарувала",
   "переслав", "переслала"].contains mot

structure Etape where
  mots : List String
  datif : String × String
  passage : Passage
  candidats : List String
  deriving DecidableEq

structure Lecture where
  titulaire : String
  initial : Nat
  objet : String
  etapes : List Etape
  cible : String
  deriving DecidableEq

-- Le lot est le seul groupe de plusieurs mots. Les trois autres groupes
-- se placent librement. Chaque mot doit servir une seule fois.
def mouvement (lex : Lexique) (mots : List String) :
    Option (String × String × Nat × String) := do
  let [v] := mots.filter verbe | none
  let (avant, suite) := mots.span fun s => (nombre [s]).isNone
  let (cardinal, reste) := suite.span fun s => (nombre [s]).isSome || s == "тисячі" || s == "тисяч"
  let forme :: apres := reste | none
  let (n, objet) ← lot lex (cardinal ++ [forme])
  let autres := avant ++ apres
  guard (autres.contains v)
  let [a, b] := autres.erase v | none
  let roles := [(a,b), (b,a)].filterMap fun (x,y) => do
    let [nom] := lemmes lex .nominatif x | none
    if !["дає", "віддає", "передає", "дарує"].contains v then
      let genre := if v.toList.getLast? = some 'а' then Cas.feminin else Cas.masculin
      guard ((lemmes lex genre x).contains nom)
    guard (!(lemmes lex .datif y).isEmpty)
    return (nom, y)
  let [(donneur, datif)] := roles | none
  return (donneur, datif, n, objet)

def lireEtape (lex : Lexique) (cible objet : String) (mots : List String) : Option Etape := do
  let (donneur, forme, n, article) ← mouvement lex mots
  guard (article = objet)
  let noms := lemmes lex .datif forme
  let (dest, candidats) := if noms.contains cible then (cible, []) else
    match noms with
    | [nom] => (nom, [])
    | _ => (forme, noms)
  return ⟨mots, (forme, dest), ⟨donneur, dest, objet, n⟩, candidats⟩

def lire (original : String) (lex : Lexique) : Option Lecture := do
  let texte := decouper original
  guard (!texte.contains "не")
  let recit := if texte.getLast? = some "?" ∨ texte.getLast? = some "." then texte.dropLast else texte
  let debut :: suite := recit.splitOn "." | none
  let fin ← suite.getLast?
  let (cible, objet) ← question lex fin
  let (initial, stock) ← possession lex cible debut
  guard (stock = objet ∧ !suite.dropLast.isEmpty)
  let etapes ← suite.dropLast.mapM (lireEtape lex cible objet)
  return ⟨cible, initial, objet, etapes, cible⟩

-- Chaque prénom possible doit donner le même solde à cette étape.
def appliquer (cible objet : String) (avant : Option Nat) (e : Etape) : Option Nat := do
  let a ← avant
  let b ← solde e.passage cible objet a
  guard (e.candidats.all fun nom =>
    solde { e.passage with destinataire := nom } cible objet a == some b)
  return b

def evaluer (c : Lecture) : Option Nat :=
  c.etapes.foldl (appliquer c.cible c.objet) (some c.initial)

-- La trace inclut le stock de départ et tous les soldes successifs.
def trace (c : Lecture) : List (Option Nat) :=
  c.etapes.scanl (appliquer c.cible c.objet) (some c.initial)

-- Une preuve de parcours fournit un solde intermédiaire pour chaque don.
inductive Parcours (cible objet : String) : Nat → List Etape → Nat → Prop where
  | fin (a) : Parcours cible objet a [] a
  | pas {a b n e suite} (principal : solde e.passage cible objet a = some b)
      (autres : ∀ nom ∈ e.candidats,
        solde { e.passage with destinataire := nom } cible objet a = some b)
      (reste : Parcours cible objet b suite n) : Parcours cible objet a (e :: suite) n

-- Un crédit ultérieur ne peut pas réparer un retrait impossible.
theorem refusPersistant (cible objet : String) (es : List Etape) :
    es.foldl (appliquer cible objet) none = none := by
  induction es with
  | nil => rfl
  | cons _ _ ih => exact ih

theorem parcours {cible objet : String} {es : List Etape} {a n : Nat}
    (h : es.foldl (appliquer cible objet) (some a) = some n) :
    Parcours cible objet a es n := by
  induction es generalizing a with
  | nil =>
    have egal : a = n := Option.some.inj h
    exact egal ▸ Parcours.fin a
  | cons e suite ih =>
    rw [List.foldl_cons] at h
    cases pas : appliquer cible objet (some a) e with
    | none => rw [pas, refusPersistant] at h; contradiction
    | some b =>
      rw [pas] at h
      simp [appliquer, guard, Option.bind_eq_some_iff] at pas
      exact .pas pas.1 pas.2 (ih h)

def verifier (original : String) (lex : Lexique) (c : Lecture) : Option Nat :=
  if lire original lex = some c then evaluer c else none

-- Même un certificat produit par un autre analyseur doit coïncider avec
-- la lecture de référence et donner le solde de cette lecture.
theorem certifier {original : String} {lex : Lexique} {c : Lecture} {n : Nat}
    (h : verifier original lex c = some n) :
    lire original lex = some c ∧ (lire original lex).bind evaluer = some n := by
  unfold verifier at h
  split at h
  · rename_i lecture
    exact ⟨lecture, by rw [lecture]; exact h⟩
  · contradiction

theorem suiteCertifiee {original : String} {lex : Lexique} {c : Lecture} {n : Nat}
    (h : verifier original lex c = some n) :
    lire original lex = some c ∧ Parcours c.cible c.objet c.initial c.etapes n := by
  obtain ⟨lecture, calcul⟩ := certifier h
  rw [lecture] at calcul
  exact ⟨lecture, parcours calcul⟩

theorem unique {texte : String} {lex : Lexique} {a b : Lecture} {n m : Nat}
    (ha : verifier texte lex a = some n) (hb : verifier texte lex b = some m) :
    a = b ∧ n = m := by
  obtain ⟨ra, va⟩ := certifier ha
  obtain ⟨rb, vb⟩ := certifier hb
  exact ⟨Option.some.inj (ra.symm.trans rb), Option.some.inj (va.symm.trans vb)⟩

-- La négation bloque tout certificat, quel que soit le lexique fourni.
theorem refusNegation {texte : String} (lex : Lexique) (c : Lecture)
    (h : "не" ∈ decouper texte) : verifier texte lex c = none := by
  have refus : lire texte lex = none := by simp [lire, guard, h]
  simp [verifier, refus]

end Don

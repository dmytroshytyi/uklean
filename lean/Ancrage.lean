-- Author : Dmytro Shytyi , date 21:12:2026
import Std

namespace Ancrage

inductive Concept where
  | serrure | chateau | mecanisme | batiment | construction
  | poisson | animal | vivant | paquet | message | instrument | appareil | objet

abbrev Inclusion := Concept × Concept
abbrev Regle := Inclusion × Inclusion × Inclusion

-- Le vocabulaire de contrôle est indépendant des tables et des indices du C.
structure Formes where
  sujet : String
  attribut : String
  francais : String
  articleFr : String
  anglais : String
  articleEn : String

def formes : Concept → Formes
  | .serrure => ⟨"кожен дверний замок", "дверним замком", "serrure de porte", "une", "door lock", "a"⟩
  | .chateau => ⟨"кожен феодальний замок", "феодальним замком", "château féodal", "un", "feudal castle", "a"⟩
  | .mecanisme => ⟨"кожен механізм", "механізмом", "mécanisme", "un", "mechanism", "a"⟩
  | .batiment => ⟨"кожна будівля", "будівлею", "bâtiment", "un", "building", "a"⟩
  | .construction => ⟨"кожна споруда", "спорудою", "construction", "une", "structure", "a"⟩
  | .poisson => ⟨"кожна риба", "рибою", "poisson", "un", "fish", "a"⟩
  | .animal => ⟨"кожна тварина", "твариною", "animal", "un", "animal", "an"⟩
  | .vivant => ⟨"кожна істота", "істотою", "être vivant", "un", "living being", "a"⟩
  | .paquet => ⟨"кожен пакет", "пакетом", "paquet", "un", "packet", "a"⟩
  | .message => ⟨"кожне повідомлення", "повідомленням", "message", "un", "message", "a"⟩
  | .instrument => ⟨"кожен прилад", "приладом", "instrument", "un", "instrument", "an"⟩
  | .appareil => ⟨"кожен пристрій", "пристроєм", "appareil", "un", "device", "a"⟩
  | .objet => ⟨"кожен предмет", "предметом", "objet", "un", "object", "an"⟩

def ukrainien (i : Inclusion) (inverse : Bool) : String :=
  let a := (formes i.1).sujet
  let b := (formes i.2).attribut
  if inverse then b ++ " є " ++ a else a ++ " є " ++ b

def francais (i : Inclusion) : String :=
  let b := formes i.2
  s!"chaque {(formes i.1).francais} est {b.articleFr} {b.francais}"

def anglais (i : Inclusion) : String :=
  let b := formes i.2
  s!"every {(formes i.1).anglais} is {b.articleEn} {b.anglais}"

def rendreUK (r : Regle) (ordre : Bool × Bool × Bool) : String :=
  let a := ukrainien r.1 ordre.1
  let b := ukrainien r.2.1 ordre.2.1
  let c := ukrainien r.2.2 ordre.2.2
  s!"якщо {a} і {b} , то {c} ."

def rendreFR (r : Regle) : String :=
  s!"si {francais r.1} et {francais r.2.1} , alors {francais r.2.2} ."

def rendreEN (r : Regle) : String :=
  s!"if {anglais r.1} and {anglais r.2.1} , then {anglais r.2.2} ."

def minuscule (c : Char) : Char :=
  match c with
  | 'І' => 'і' | 'Ї' => 'ї' | 'Є' => 'є' | 'Ґ' => 'ґ'
  | 'É' => 'é' | 'Ê' => 'ê' | 'Â' => 'â' | 'À' => 'à'
  | _ => if 'А' ≤ c ∧ c ≤ 'Я' then Char.ofNat (c.toNat + 32) else c.toLower

-- Le point et la virgule restent des mots distincts. Aucune autre
-- ponctuation ne disparaît. Chaque ligne conserve sa forme originale.
def normaliser (texte : String) : String :=
  let chars := texte.toList.flatMap fun c =>
    match c with
    | ' ' | '\t' => [' ']
    | ',' | '.' => [' ', c, ' ']
    | _ => [minuscule c]
  let mots := ((chars.splitOn (' ')).map String.ofList).filter fun m => !m.isEmpty
  String.intercalate " " (mots.map fun m => if m == "кожний" then "кожен" else m)

def inclut {α : Type} (m : Concept → α → Prop) (i : Inclusion) : Prop :=
  ∀ x, m i.1 x → m i.2 x

def sens {α : Type} (m : Concept → α → Prop) (r : Regle) : Prop :=
  inclut m r.1 → inclut m r.2.1 → inclut m r.2.2

end Ancrage

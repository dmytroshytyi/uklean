-- Author : Dmytro Shytyi , date 21:12:2026
import Std

structure Politique where
  ttlMin : Nat
  ttlMax : Nat
  longueurMin : Nat
  longueurMax : Nat
  deriving DecidableEq, Repr

def accepte (p : Politique) (ttl longueur : Nat) : Prop :=
  p.ttlMin ≤ ttl ∧ ttl ≤ p.ttlMax ∧ p.longueurMin ≤ longueur ∧ longueur ≤ p.longueurMax

instance (p : Politique) (ttl longueur : Nat) : Decidable (accepte p ttl longueur) := by
  unfold accepte
  infer_instance

def ukrainien (p : Politique) : String :=
  s!"Прийняти пакет IPv4, якщо TTL від {p.ttlMin} до {p.ttlMax} і довжина від {p.longueurMin} до {p.longueurMax} байтів."

def francais (p : Politique) : String :=
  s!"Accepter le paquet IPv4 si le TTL est compris entre {p.ttlMin} et {p.ttlMax} et la longueur entre {p.longueurMin} et {p.longueurMax} octets."

def anglais (p : Politique) : String :=
  s!"Accept the IPv4 packet if the TTL is between {p.ttlMin} and {p.ttlMax} and the length is between {p.longueurMin} and {p.longueurMax} bytes."

namespace Grammaire

def octets (s : String) : List UInt8 := s.toUTF8.data.toList

-- Consommer le texte fixe sans normaliser les espaces ou les caractères.
private def consommer (source : List UInt8) (texte : String) : Option (List UInt8) := do
  let attendus := octets texte
  guard (source.take attendus.length == attendus)
  return source.drop attendus.length

-- Seuls les chiffres ASCII sont admis. Une borne occupe au plus cinq chiffres.
private def borne (source : List UInt8) (texte : String) : Option (Nat × List UInt8) := do
  let reste ← consommer source texte
  let chiffres := (reste.take 6).takeWhile (fun c => 48 ≤ c && c ≤ 57)
  guard (0 < chiffres.length && chiffres.length ≤ 5)
  guard (chiffres.length == 1 || chiffres.head? != some 48)
  let n := chiffres.foldl (fun x c => 10 * x + (c.toNat - 48)) 0
  return (n, reste.drop chiffres.length)

-- Le lecteur reconstruit les quatre nombres sans connaître les valeurs proposées.
private def analyser (source : List UInt8) (a b c d fin : String) : Option Politique := do
  let (tMin, s) ← borne source a
  let (tMax, s) ← borne s b
  let (lMin, s) ← borne s c
  let (lMax, s) ← borne s d
  guard (s == octets fin)
  return ⟨tMin, tMax, lMin, lMax⟩

-- Les deux intervalles sont fermés, non vides et représentables dans IPv4.
private def lire (source : List UInt8) (a b c d fin : String) : Option Politique := do
  let p ← analyser source a b c d fin
  guard (p.ttlMin ≤ p.ttlMax ∧ p.ttlMax ≤ 255 ∧
         p.longueurMin ≤ p.longueurMax ∧ p.longueurMax ≤ 65535)
  return p

def lireUkrainien (source : List UInt8) : Option Politique :=
  lire source "Прийняти пакет IPv4, якщо TTL від " " до " " і довжина від " " до " " байтів."

def lireFrancais (source : List UInt8) : Option Politique :=
  lire source "Accepter le paquet IPv4 si le TTL est compris entre " " et " " et la longueur entre " " et " " octets."

def lireAnglais (source : List UInt8) : Option Politique :=
  lire source "Accept the IPv4 packet if the TTL is between " " and " " and the length is between " " and " " bytes."

end Grammaire

open Grammaire in
-- L'égalité des octets impose aussi le retour exact au texte ukrainien initial.
def verifier (source : List UInt8) (p : Politique) : Bool :=
  source == octets (ukrainien p) &&
  lireUkrainien source == some p &&
  lireFrancais (octets (francais p)) == some p &&
  lireAnglais (octets (anglais p)) == some p

open Grammaire in
theorem certificatLectures (source : List UInt8) (p : Politique)
    (h : verifier source p = true) :
    source = octets (ukrainien p) ∧
    lireUkrainien source = some p ∧
    lireFrancais (octets (francais p)) = some p ∧
    lireAnglais (octets (anglais p)) = some p := by
  simpa only [verifier, Bool.and_eq_true, beq_iff_eq, and_assoc] using h

open Grammaire in
-- Chaque politique certifiée respecte la taille des champs IPv4.
theorem certificatBornes (source : List UInt8) (p : Politique)
    (h : verifier source p = true) :
    p.ttlMin ≤ p.ttlMax ∧ p.ttlMax ≤ 255 ∧
    p.longueurMin ≤ p.longueurMax ∧ p.longueurMax ≤ 65535 := by
  have lu := (certificatLectures source p h).2.1
  simp [lireUkrainien, lire, guard, Option.bind_eq_some_iff, and_assoc] at lu
  obtain ⟨_, _, ht, mt, hl, ml, rfl⟩ := lu
  exact ⟨ht, mt, hl, ml⟩

-- Un même texte ne peut certifier deux arbres différents.
theorem certificatUnique (source : List UInt8) (p q : Politique)
    (hp : verifier source p = true) (hq : verifier source q = true) : p = q := by
  have a := (certificatLectures source p hp).2.1
  have b := (certificatLectures source q hq).2.1
  exact Option.some.inj (a.symm.trans b)

-- Projection des quatre entrées de VESUM nécessaires à la grammaire.
-- La provenance de cet extrait relève de la construction du dictionnaire.
def lexiqueAttendu : List (String × String × String) :=
  [("прийняти", "прийняти", "v"), ("пакет", "пакет", "z"),
   ("довжина", "довжина", "q"), ("байтів", "байт", "m")]

-- Séparer les mots directement sur le code ASCII de l’espace.
private def separer : List UInt8 → List (List UInt8)
  | [] => [[]]
  | c :: suite =>
    let reste := separer suite
    if c == 32 then [] :: reste else (c :: reste.headD []) :: reste.tail

open Grammaire in
def verifierLexique (source : List UInt8) (lexique : List (String × String × String)) : Bool :=
  let mots := separer source
  lexique == lexiqueAttendu &&
    mots[0]? == some (octets "Прийняти") && mots[1]? == some (octets "пакет") &&
    mots[10]? == some (octets "довжина") && mots[15]? == some (octets "байтів.")

def litteral (p : Politique) : String :=
  s!"def politique : Politique := ⟨{p.ttlMin}, {p.ttlMax}, {p.longueurMin}, {p.longueurMax}⟩"

namespace Grammaire

def lireLean (source : List UInt8) : Option Politique :=
  lire source "def politique : Politique := ⟨" ", " ", " ", " "⟩"

-- Le choix du lecteur n'autorise jamais à exécuter un texte fourni.
def relire (langue : Nat) (source : List UInt8) : Option Politique :=
  match langue with
  | 0 => lireUkrainien source
  | 1 => lireFrancais source
  | 2 => lireAnglais source
  | 3 => lireLean source
  | _ => none

end Grammaire

-- Relier les deux contrôles à la proposition qui gouverne le filtre.
def analyserAvecLexique (source : List UInt8) (lexique : List (String × String × String))
    (t l : Nat) : Prop :=
  verifierLexique source lexique = true ∧
  ∃ p, Grammaire.lireUkrainien source = some p ∧ accepte p t l

theorem sensCertifie (source : List UInt8) (p : Politique) (lexique : List (String × String × String))
    (h : verifier source p = true) (hlex : verifierLexique source lexique = true) (t l : Nat) :
    analyserAvecLexique source lexique t l ↔ accepte p t l := by
  simp [analyserAvecLexique, hlex, (certificatLectures source p h).2.1]

def traductions (p : Politique) : String :=
  String.intercalate "\n" [ukrainien p, francais p, anglais p, litteral p]

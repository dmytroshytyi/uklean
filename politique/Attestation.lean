-- Author : Dmytro Shytyi , date 21:12:2026
-- Le module commence par la grammaire de Certificat.lean.
namespace Attestation
open Grammaire

-- L'indice est celui du mot dans la ligne, à partir de zéro.
abbrev Analyse := Nat × String × String × String

def dictionnaire : List Analyse :=
  [(0, "прийняти", "прийняти", "verb:perf:inf"),
   (1, "пакет", "пакет", "noun:inanim:m:v_zna"),
   (10, "довжина", "довжина", "noun:inanim:f:v_naz"),
   (15, "байтів", "байт", "noun:inanim:p:v_rod")]

-- Conserver les octets du transport, puis retirer une seule fin de ligne.
def ligne (brut : List UInt8) : List UInt8 :=
  match brut.reverse with
  | 10 :: 13 :: suite => suite.reverse
  | 10 :: suite => suite.reverse
  | _ => brut

def occurrences (source : List UInt8) (analyses : List Analyse) : Bool :=
  let mots := separer source
  analyses.all fun (i, forme, _, _) =>
    let attendu := if i == 0 then "Прийняти" else if i == 15 then forme ++ "." else forme
    mots[i]? == some (octets attendu)

def lire (brut : List UInt8) (analyses : List Analyse) : Option Politique := do
  guard (analyses == dictionnaire && occurrences (ligne brut) analyses)
  lireUkrainien (ligne brut)

def sens (brut : List UInt8) (analyses : List Analyse) (t l : Nat) : Prop :=
  ∃ p, lire brut analyses = some p ∧ accepte p t l

theorem exactitude (brut : List UInt8) (analyses : List Analyse) (p : Politique)
    (h : lire brut analyses = some p) :
    analyses = dictionnaire ∧ occurrences (ligne brut) analyses = true ∧
    lireUkrainien (ligne brut) = some p ∧
    ∀ t l, sens brut analyses t l ↔ accepte p t l := by
  have lu := h
  simp [lire, guard, Option.bind_eq_some_iff] at lu
  exact ⟨lu.1.1, lu.1.2, lu.2, fun t l => by simp [sens, h]⟩

end Attestation

namespace Attestation

-- Le destinataire reconstruit ces lignes depuis son propre original.
-- La fin de ligne appartient à la source, y compris le retour chariot.
def donnees (brut : List UInt8) (analyses : List Analyse) (p : Politique) : String :=
  let fin := match brut.reverse with
    | 10 :: 13 :: _ => "CRLF"
    | 10 :: _ => "LF"
    | _ => "sans"
  let roles := analyses.map fun (i,forme,lemme,traits) =>
    s!"{i}\t{forme}\t{lemme}\t{traits}"
  String.intercalate "\n" (["uklean/vesum/1",fin,ukrainien p,francais p,anglais p] ++ roles) ++ "\n"

end Attestation

-- Author : Dmytro Shytyi , date 22:12:2026
-- Ce fragment suit la grammaire et l’attestation VESUM dans le même module.
namespace Accord
open Grammaire

-- Les deux lectures diffèrent uniquement à la borne supérieure de longueur.
def stricte (p : Politique) : Politique :=
  {p with longueurMax := p.longueurMax - 1}

def temoin (p : Politique) : Nat × Nat := (p.ttlMin, p.longueurMax)

theorem distinction (p : Politique) (ht : p.ttlMin ≤ p.ttlMax)
    (hl : p.longueurMin < p.longueurMax) :
    accepte p (temoin p).1 (temoin p).2 ∧
    ¬ accepte (stricte p) (temoin p).1 (temoin p).2 ∧
    ∀ t l, ¬ (accepte p t l ↔ accepte (stricte p) t l) →
      (temoin p).1 < t ∨ ((temoin p).1 = t ∧ (temoin p).2 ≤ l) := by
  dsimp only [temoin, stricte, accepte]
  constructor
  · omega
  constructor
  · omega
  intro t l
  omega

-- Reconstituer le reçu entier. Une réponse seule ne suffit pas.
def recu (s : List UInt8) (p : Politique) (oui : Bool) : List UInt8 :=
  let w := temoin p
  octets "uklean/1\n" ++ s ++ octets "\n" ++ octets (ukrainien p) ++
  octets "\n" ++ octets (ukrainien (stricte p)) ++
  octets s!"\n{w.1} {w.2}\n" ++ octets (if oui then "oui\n" else "non\n")

-- Le lecteur ignore le candidat. Il analyse tous les octets de la consigne.
def consigne (s : List UInt8) : Option (Politique × Bool) := do
  if let some p := lireUkrainien s then return (p, false)
  let (t, reste) ← borne s "Пропусти пакет IPv4, якщо TTL > " <|>
                    borne s "Прийняти пакет IPv4, якщо TTL > "
  let (a, reste) ← borne reste " і довжина від "
  let (b, reste) ← borne reste " до "
  guard (t < 255 ∧ a ≤ b ∧ b ≤ 65535)
  let p : Politique := ⟨t+1, 255, a, b⟩
  if reste == octets " байтів включно." || reste == octets " байтів включно" then
    return (p, false)
  guard (a < b)
  guard (reste == octets " байтів." || reste == octets " байтів")
  return (p, true)

-- Deux réponses indépendantes, dans l’ordre longueur puis TTL.
def choix (p : Politique) (longueur ttl : Bool) : Politique :=
  {p with longueurMax := if longueur then p.longueurMax else p.longueurMax - 1
          ttlMax := if ttl then p.ttlMax else p.ttlMax - 1}

theorem independance (p : Politique) (ht : p.ttlMin < p.ttlMax)
    (hl : p.longueurMin < p.longueurMax) (l t : Bool) :
    (accepte (choix p l t) p.ttlMin p.longueurMax ↔ l = true) ∧
    (accepte (choix p l t) p.ttlMax p.longueurMin ↔ t = true) := by
  cases l <;> cases t <;> simp [choix, accepte] <;> omega

theorem premierTTL (p : Politique) (t l : Nat)
    (h : ¬ (accepte p t l ↔ accepte (choix p true false) t l)) :
    p.ttlMax < t ∨ (p.ttlMax = t ∧ p.longueurMin ≤ l) := by
  simp [choix, accepte] at h
  omega

-- La syntaxe canonique reste fermée. Seule cette autre construction
-- déclenche les deux questions. Chaque branche doit rester non vide.
def deuxBornes (s decision : List UInt8) : Option Politique := do
  let (t, reste) ← borne s "Прийми пакет IPv4 з TTL від "
  let (u, reste) ← borne reste " до "
  let (a, reste) ← borne reste " та довжиною від "
  let (b, reste) ← borne reste " до "
  guard (reste == octets " байтів." || reste == octets " байтів")
  guard (t < u ∧ u ≤ 255 ∧ a < b ∧ b ≤ 65535)
  let p : Politique := ⟨t, u, a, b⟩
  let prefixe := octets "uklean/2\n" ++ s ++ octets "\n" ++
    octets (ukrainien p) ++ octets "\n" ++
    octets (ukrainien (choix p false true)) ++ octets "\n" ++
    octets (ukrainien (choix p true false)) ++ octets "\n" ++
    octets (ukrainien (choix p false false)) ++ octets s!"\n{t} {b}\n{u} {a}\n"
  guard (decision.take prefixe.length == prefixe)
  let reponses := decision.drop prefixe.length
  if reponses == octets "oui,oui\n" then return p
  if reponses == octets "non,oui\n" then return choix p false true
  if reponses == octets "oui,non\n" then return choix p true false
  guard (reponses == octets "non,non\n")
  return choix p false false

def lire (brut decision : List UInt8) : Option Politique := do
  let s := Attestation.ligne brut
  let some (p, ambigu) := consigne s | deuxBornes s decision
  if !ambigu then
    guard decision.isEmpty
    return p
  if decision == recu s p true then return p
  guard (decision == recu s p false)
  return stricte p

def sens (brut decision : List UInt8) (t l : Nat) : Prop :=
  ∃ p, lire brut decision = some p ∧ accepte p t l

theorem unicite (brut decision : List UInt8) (p q : Politique)
    (hp : lire brut decision = some p) (hq : lire brut decision = some q) : p = q :=
  Option.some.inj (hp.symm.trans hq)

-- Vérifier un seul arbre pour la demande, le reçu éventuel et la proposition.
theorem accord (brut decision candidat : List UInt8) (analyses : List Attestation.Analyse)
    (p : Politique) (h : lire brut decision = some p)
    (c : Attestation.lire candidat analyses = some p) (t l : Nat) :
    sens brut decision t l ↔ Attestation.sens candidat analyses t l := by
  rw [(Attestation.exactitude _ _ _ c).2.2.2]
  simp [sens, h]

end Accord

theorem demandeCertifiee : Accord.lire demande decision = some politique := by decide +kernel

theorem memeSens (t l : Nat) :
    Accord.sens demande decision t l ↔ Attestation.sens fichier analyses t l :=
  Accord.accord _ _ _ _ _ demandeCertifiee analyseComplete t l

-- Rejouer les octets avec les fichiers que le destinataire possède.
def main (args : List String) : IO Unit := do
  let source :: candidat :: reste := args
    | throw (IO.userError "Consigne, candidat et décision éventuelle attendus.")
  unless (← IO.FS.readBinFile source).data.toList == demande do
    throw (IO.userError "Consigne différente.")
  unless (← IO.FS.readBinFile candidat).data.toList == fichier do
    throw (IO.userError "Proposition différente.")
  match reste with
  | [] => unless decision.isEmpty do throw (IO.userError "Décision manquante.")
  | [chemin] =>
    unless !decision.isEmpty && (← IO.FS.readBinFile chemin).data.toList == decision do
      throw (IO.userError "Décision différente.")
  | _ => throw (IO.userError "Trop de fichiers.")
  IO.println "Consigne et proposition vérifiées."

-- Author : Dmytro Shytyi , date 21:12:2026
import Std

/- IPv4, RFC 791 §3.1 et RFC 1071 §1.
   Un paquet complet, sans options ni fragmentation. Un saut consomme
   une unité de TTL. Le choix de la route et les messages ICMP sont
   hors du modèle. Toutes les fonctions sont pures. -/
namespace IPv4

structure Adresse where
  a : UInt8
  b : UInt8
  c : UInt8
  d : UInt8
  deriving Repr, DecidableEq

structure Entete where
  service : UInt8
  identification : UInt16
  df : Bool
  ttl : UInt8
  protocole : UInt8
  source : Adresse
  destination : Adresse
  deriving Repr, DecidableEq

structure Datagramme where
  entete : Entete
  donnees : List UInt8
  deriving Repr, DecidableEq

-- L'octet de poids fort vient en premier sur le réseau.
def mot (haut bas : UInt8) : Nat := 256 * haut.toNat + bas.toNat

def octets (n : Nat) : List UInt8 :=
  [UInt8.ofNat (n / 256), UInt8.ofNat n]

def Adresse.octets (ip : Adresse) : List UInt8 := [ip.a, ip.b, ip.c, ip.d]

-- La retenue du bit 16 est réinjectée dans le bit 0 à chaque addition.
private def ajouter (x y : Nat) : Nat :=
  (x + y) % 65536 + (x + y) / 65536

private def somme : List UInt8 → Nat
  | [] => 0
  | [x] => mot x 0
  | x :: y :: suite => ajouter (mot x y) (somme suite)

def controle (xs : List UInt8) : Nat := 65535 - somme xs

-- 0x45 encode la version 4 et les cinq mots de 32 bits de l'en-tête.
-- La longueur totale et la somme de contrôle sont des champs calculés.
private def enteteBrute (h : Entete) (longueur verification : Nat) : List UInt8 :=
  [0x45, h.service] ++ octets longueur ++ octets h.identification.toNat ++
  [if h.df then 0x40 else 0, 0, h.ttl, h.protocole] ++ octets verification ++
  h.source.octets ++ h.destination.octets

def encoder (d : Datagramme) : Option (List UInt8) := do
  let n := 20 + d.donnees.length
  guard (n ≤ 65535 ∧ d.entete.ttl ≠ 0)
  let verification := controle (enteteBrute d.entete n 0)
  return enteteBrute d.entete n verification ++ d.donnees

-- Le filtrage impose au moins vingt octets avant tout accès aux champs.
-- Seul le bit DF est admis dans les deux octets de fragmentation.
def decoder (xs : List UInt8) : Option Datagramme := do
  let v :: service :: lh :: lb :: ih :: ib :: drapeaux :: position ::
      ttl :: protocole :: _ :: _ :: a :: b :: c :: d :: e :: f :: g :: h ::
      donnees := xs | none
  guard (v = 0x45 ∧ (drapeaux = 0 ∨ drapeaux = 0x40) ∧ position = 0)
  guard (ttl ≠ 0 ∧ mot lh lb = xs.length ∧ controle (xs.take 20) = 0)
  let entete : Entete :=
    ⟨service, UInt16.ofNat (mot ih ib), drapeaux == 0x40, ttl, protocole,
     ⟨a, b, c, d⟩, ⟨e, f, g, h⟩⟩
  return ⟨entete, donnees⟩

def saut (d : Datagramme) : Option Datagramme :=
  if d.entete.ttl ≤ 1 then none
  else some { d with entete := { d.entete with ttl := d.entete.ttl - 1 } }

-- La sérialisation recalcule la somme après le changement du TTL.
def transmettre (xs : List UInt8) : Option (List UInt8) :=
  (decoder xs >>= saut) >>= encoder

theorem expiration (d : Datagramme) (h : d.entete.ttl ≤ 1) : saut d = none := by
  simp [saut, h]

theorem un_saut (d s : Datagramme) (h : saut d = some s) :
    s.entete.ttl.toNat + 1 = d.entete.ttl.toNat ∧
    s.donnees = d.donnees ∧ s.entete.source = d.entete.source ∧
    s.entete.destination = d.entete.destination := by
  unfold saut at h
  split at h
  · contradiction
  · rename_i ok
    cases h
    refine ⟨?_, rfl, rfl, rfl⟩
    change (d.entete.ttl - 1).toNat + 1 = d.entete.ttl.toNat
    change ¬d.entete.ttl.toNat ≤ 1 at ok
    have borne : 1 ≤ d.entete.ttl := by
      change 1 ≤ d.entete.ttl.toNat
      omega
    rw [UInt8.toNat_sub_of_le _ _ borne, UInt8.toNat_one]
    omega

theorem rejet (xs : List UInt8) (h : decoder xs = none) : transmettre xs = none := by
  simp [transmettre, h]

-- Les mots de 16 bits sont lus dans le même ordre qu'à l'écriture.
theorem ordre_reseau (n : Nat) (h : n < 65536) :
    mot (UInt8.ofNat (n / 256)) (UInt8.ofNat n) = n := by
  change 256 * (n / 256 % 256) + n % 256 = n
  omega

-- Toute sérialisation réussie conserve les données octet par octet.
theorem donnees_intactes (d : Datagramme) (xs : List UInt8)
    (h : encoder d = some xs) : xs.drop 20 = d.donnees := by
  have longueur (n v : Nat) : (enteteBrute d.entete n v).length = 20 := by
    simp [enteteBrute, octets, Adresse.octets]
  unfold encoder at h
  by_cases ok : 20 + d.donnees.length ≤ 65535 ∧ d.entete.ttl ≠ 0
  · simp [guard, ok] at h
    subst xs
    rw [← longueur (20 + d.donnees.length) (controle (enteteBrute d.entete (20 + d.donnees.length) 0))]
    exact List.drop_left
  · simp [guard, ok] at h
    contradiction

-- RFC 1071 §3. La somme avant complément vaut 0xddf2.
example : controle [0, 1, 0xf2, 3, 0xf4, 0xf5, 0xf6, 0xf7] = 0x220d := by
  decide +kernel

-- En-tête de référence de l'exemple « Internet checksum ».
-- https://en.wikipedia.org/wiki/Internet_checksum
-- Les 95 octets de données sont libres et exclus du calcul.
def exemple : Datagramme :=
  ⟨⟨0, 0, true, 64, 17, ⟨192, 168, 0, 1⟩, ⟨192, 168, 0, 199⟩⟩,
    List.range 95 |>.map UInt8.ofNat⟩

def vecteur : List UInt8 :=
  [0x45, 0, 0, 0x73, 0, 0, 0x40, 0, 64, 17, 0xb8, 0x61,
   192, 168, 0, 1, 192, 168, 0, 199] ++ exemple.donnees

theorem codage : encoder exemple = some vecteur := by decide +kernel
theorem decodage : decoder vecteur = some exemple := by decide +kernel

-- Un saut change le TTL de 64 à 63 et la somme de 0xb861 à 0xb961.
theorem transfert :
    transmettre vecteur = some ((vecteur.set 8 63).set 10 0xb9) := by decide +kernel

-- Un octet de données modifié est conservé sans invalider l'en-tête.
example : decoder (vecteur.set 20 255) =
    some { exemple with donnees := exemple.donnees.set 0 255 } := by decide +kernel

example : decoder (vecteur.take 19) = none := by decide +kernel
example : decoder (vecteur.take 114) = none := by decide +kernel
example : decoder (vecteur.set 8 63) = none := by decide +kernel
-- Les sommes suivantes sont valides. Chaque refus isole un seul champ.
example : decoder ((vecteur.set 0 0x65).set 10 0x98) = none := by decide +kernel
example : decoder ((vecteur.set 0 0x46).set 10 0xb7) = none := by decide +kernel
example : decoder ((vecteur.set 6 0x80).set 10 0x78) = none := by decide +kernel
example : decoder ((vecteur.set 6 0x20).set 10 0xd8) = none := by decide +kernel
example : decoder ((vecteur.set 7 1).set 11 0x60) = none := by decide +kernel
example : decoder ((vecteur.set 8 0).set 10 0xf8) = none := by decide +kernel
example : transmettre ((vecteur.set 8 1).set 10 0xf7) = none := by decide +kernel

-- Le paramètre représente le TTL du paquet avant le saut.
def essai (ttl : UInt8) : Option UInt8 := do
  let entree ← encoder { exemple with entete := { exemple.entete with ttl } }
  let sortie ← transmettre entree
  let d ← decoder sortie
  return d.entete.ttl

-- Un résultat nul à l’affichage signale un paquet expiré.
def demonstration := essai 64
theorem resultat : demonstration = some 63 := by decide +kernel
#eval demonstration.getD 0

end IPv4

-- Author : Dmytro Shytyi , date 21:12:2026
import Std

/- IPv4, RFC 791 §3.1 et RFC 1071 §1.
   Un saut consomme une unité de TTL. Les options sont vérifiées et
   transportées, sans exécuter leurs instructions propres. Le choix
   de la route et les messages ICMP sont hors du modèle. -/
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
  options : List UInt8 := []  -- bourrage compris
  mf : Bool := false          -- d'autres fragments suivent
  decalage : Nat := 0         -- unités de huit octets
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

-- Le bourrage complète le dernier mot de 32 bits par des zéros.
def aligner (xs : List UInt8) : List UInt8 :=
  xs ++ List.replicate ((4 - xs.length % 4) % 4) 0

def Entete.longueur (h : Entete) : Nat := 20 + h.options.length

-- Lire les options et extraire celles dont le bit de copie est actif.
-- Chaque étape consomme au moins un octet sur les 40 possibles.
private def lireOptions (suite : Bool) : Nat → List UInt8 → Option (List UInt8)
  | _, [] => some []
  | 0, _ => none
  | k+1, t :: reste => do
    if t = 0 then                 -- Fin de liste (EOL)
      guard (reste.all (· == 0))
      return []
    if t = 1 then return ← lireOptions suite k reste  -- Aucune opération (NOP)
    let n :: corps := reste | none
    guard (2 ≤ n.toNat ∧ n.toNat ≤ corps.length + 2)
    let copie := t.toNat ≥ 128
    guard (!suite || decide copie)
    let (valeur, apres) := corps.splitAt (n.toNat - 2)
    let autres ← lireOptions suite k apres
    return if copie then t :: n :: (valeur ++ autres) else autres

def Entete.optionsCopiees (h : Entete) : Option (List UInt8) := do
  guard (h.options.length ≤ 40 ∧ h.options.length % 4 = 0)
  return aligner (← lireOptions (h.decalage != 0) 40 h.options)

-- Un fragment non final transporte un nombre entier de blocs de huit
-- octets. L'ensemble doit pouvoir tenir dans un datagramme de 65 535 octets.
def valide (d : Datagramme) : Bool :=
  let h := d.entete
  let n := d.donnees.length
  h.ttl != 0 && h.optionsCopiees.isSome && h.decalage < 8192 &&
  h.longueur + 8 * h.decalage + n ≤ 65535 &&
  (!h.mf || n % 8 == 0) &&
  ((!h.mf && h.decalage == 0) || (!h.df && n > 0))

private def enteteBrute (h : Entete) (longueur verification : Nat) : List UInt8 :=
  let indicateurs := (if h.df then 16384 else 0) + (if h.mf then 8192 else 0)
  [UInt8.ofNat (64 + h.longueur / 4), h.service] ++ octets longueur ++
  octets h.identification.toNat ++ octets (indicateurs + h.decalage) ++
  [h.ttl, h.protocole] ++ octets verification ++
  h.source.octets ++ h.destination.octets ++ h.options

def encoder (d : Datagramme) : Option (List UInt8) := do
  guard (valide d)
  let n := d.entete.longueur + d.donnees.length
  let verification := controle (enteteBrute d.entete n 0)
  return enteteBrute d.entete n verification ++ d.donnees

-- IHL mesure la longueur de l'en-tête en mots de 32 bits.
def decoder (xs : List UInt8) : Option Datagramme := do
  let v :: service :: lh :: lb :: ih :: ib :: drapeaux :: position ::
      ttl :: protocole :: _ :: _ :: a :: b :: c :: d :: e :: f :: g :: h ::
      reste := xs | none
  let longueur := 4 * (v.toNat % 16)
  let champ := mot drapeaux position
  guard (v.toNat / 16 = 4 ∧ 20 ≤ longueur ∧ longueur ≤ xs.length)
  guard (champ < 32768 ∧ mot lh lb = xs.length ∧ controle (xs.take longueur) = 0)
  let (options, donnees) := reste.splitAt (longueur - 20)
  let entete : Entete :=
    ⟨service, UInt16.ofNat (mot ih ib), champ / 16384 == 1, ttl, protocole,
     ⟨a, b, c, d⟩, ⟨e, f, g, h⟩, options, champ / 8192 % 2 == 1, champ % 8192⟩
  let paquet := Datagramme.mk entete donnees
  guard (valide paquet)
  return paquet

def saut (d : Datagramme) : Option Datagramme :=
  if d.entete.ttl ≤ 1 then none
  else some { d with entete := { d.entete with ttl := d.entete.ttl - 1 } }

-- La sérialisation recalcule la somme après le changement du TTL.
def transmettre (xs : List UInt8) : Option (List UInt8) :=
  (decoder xs >>= saut) >>= encoder

-- RFC 791 §3.2. Chaque découpe consomme au moins huit octets.
-- Le dernier morceau hérite du bit MF du fragment d'entrée.
private def decouper (mtu : Nat) (copie : List UInt8) :
    Nat → Datagramme → Nat → List Datagramme → Option (List Datagramme)
  | 0, _, _, _ => none
  | k+1, d, n, acc =>
    let h := d.entete
    if h.longueur + n ≤ mtu then some (d :: acc).reverse
    else
      let blocs := (mtu - h.longueur) / 8
      if h.df || blocs == 0 then none
      else
        let (avant, apres) := d.donnees.splitAt (8 * blocs)
        let premier : Datagramme := ⟨{ h with mf := true }, avant⟩
        let suivant := { h with options := copie, decalage := h.decalage + blocs }
        decouper mtu copie k ⟨suivant, apres⟩ (n - 8 * blocs) (premier :: acc)

def respecte (mtu : Nat) (d : Datagramme) : Bool :=
  valide d && d.entete.longueur + d.donnees.length ≤ mtu

def fragmenter (mtu : Nat) (d : Datagramme) : Option (List Datagramme) := do
  guard (valide d)
  let copie ← d.entete.optionsCopiees
  let n := d.donnees.length
  let morceaux ← decouper mtu copie (n / 8 + 1) d n []
  guard (morceaux.all (respecte mtu))
  return morceaux

-- La clé de réassemblage associe les deux adresses, le protocole et l'ID.
def Entete.cle (h : Entete) := (h.source, h.destination, h.protocole, h.identification)

-- Après tri, le prochain octet doit commencer exactement à la fin du
-- précédent. Un trou, un doublon ou un chevauchement invalide le lot.
private def contigus (initial : Entete) : Nat → List Datagramme → Bool
  | _, [] => true
  | position, d :: suite =>
    let h := d.entete
    valide d && h.cle == initial.cle && h.optionsCopiees == initial.optionsCopiees &&
    h.decalage * 8 == position && h.mf == !suite.isEmpty &&
    contigus initial (position + d.donnees.length) suite

-- Un lot complet contient au plus 8190 morceaux pour 65515 octets utiles.
def reassembler (fragments : List Datagramme) : Option Datagramme := do
  guard (fragments.drop 8190).isEmpty
  -- Tri stable par les 13 bits du décalage, du plus faible au plus fort.
  let tries := (List.range 13).foldl (fun (xs : List Datagramme) i =>
    let (a, b) := xs.partition (fun d => d.entete.decalage / (2 ^ i) % 2 == 0)
    a ++ b) fragments
  let premier :: _ := tries | none
  guard (contigus premier.entete 0 tries)
  let d := Datagramme.mk { premier.entete with mf := false } (tries.flatMap (·.donnees))
  guard (valide d)
  return d

def transmettreMTU (mtu : Nat) (xs : List UInt8) : Option (List (List UInt8)) := do
  let d ← decoder xs >>= saut
  let fragments ← fragmenter mtu d
  fragments.mapM encoder

def reassemblerOctets (paquets : List (List UInt8)) : Option (List UInt8) := do
  guard (paquets.drop 8190).isEmpty
  let fragments ← paquets.mapM decoder
  encoder (← reassembler fragments)

-- L'accumulateur stocke les fragments déjà formés en ordre inverse.
private theorem decoupe_exacte (mtu : Nat) (copie : List UInt8)
    (k : Nat) (d : Datagramme) (n : Nat) (acc fs : List Datagramme)
    (h : decouper mtu copie k d n acc = some fs) :
    fs.flatMap Datagramme.donnees = acc.reverse.flatMap Datagramme.donnees ++ d.donnees := by
  induction k generalizing d n acc with
  | zero => contradiction
  | succ k ih =>
    rw [decouper] at h
    dsimp only at h
    split at h
    · cases h
      simp
    · split at h
      · contradiction
      · rw [List.splitAt_eq] at h
        rw [ih _ _ _ h]
        simp

theorem fragmentation_exacte (mtu : Nat) (d : Datagramme) (fs : List Datagramme)
    (h : fragmenter mtu d = some fs) :
    fs.flatMap Datagramme.donnees = d.donnees ∧
    ∀ f ∈ fs, valide f = true ∧ f.entete.longueur + f.donnees.length ≤ mtu := by
  unfold fragmenter at h
  obtain ⟨_, _, h⟩ := Option.bind_eq_some_iff.mp h
  obtain ⟨copie, _, h⟩ := Option.bind_eq_some_iff.mp h
  obtain ⟨xs, coupe, h⟩ := Option.bind_eq_some_iff.mp h
  by_cases ok : xs.all (respecte mtu)
  · simp [guard, ok] at h
    subst fs
    exact ⟨by simpa using decoupe_exacte _ _ _ _ _ _ _ coupe,
      by simpa [List.all_eq_true, respecte] using ok⟩
  · simp [guard, ok] at h
    contradiction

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

-- Toute sérialisation réussie conserve les données après les options.
theorem donnees_intactes (d : Datagramme) (xs : List UInt8)
    (h : encoder d = some xs) : xs.drop d.entete.longueur = d.donnees := by
  have longueur (n v : Nat) : (enteteBrute d.entete n v).length = d.entete.longueur := by
    simp [enteteBrute, octets, Adresse.octets, Entete.longueur]
    omega
  unfold encoder at h
  by_cases ok : valide d
  · simp [guard, ok] at h
    subst xs
    let n := d.entete.longueur + d.donnees.length
    simpa only [longueur] using (List.drop_left
      (l₁ := enteteBrute d.entete n (controle (enteteBrute d.entete n 0)))
      (l₂ := d.donnees))
  · simp [guard, ok] at h
    contradiction

-- RFC 1071 §3. La somme avant complément vaut 0xddf2.
example : controle [0, 1, 0xf2, 3, 0xf4, 0xf5, 0xf6, 0xf7] = 0x220d := by
  decide +kernel

-- En-tête de référence de l'exemple « Internet checksum ».
-- https://en.wikipedia.org/wiki/Internet_checksum
-- Les 95 octets de données sont libres et exclus du calcul.
def exemple : Datagramme :=
  ⟨⟨0, 0, true, 64, 17, ⟨192, 168, 0, 1⟩, ⟨192, 168, 0, 199⟩, [], false, 0⟩,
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
example : decoder ((vecteur.set 0 0x44).set 10 0xb9) = none := by decide +kernel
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

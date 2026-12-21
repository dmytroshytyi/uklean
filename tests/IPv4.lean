-- Author : Dmytro Shytyi , date 21:12:2026
-- Ce fichier complète le module émis par le compilateur.
open IPv4

-- Vérifier les 255 valeurs de TTL sur un datagramme complet.
#eval show IO Unit from do
  for i in [1:256] do
    let recu := essai (UInt8.ofNat i)
    let attendu := if i = 1 then none else some (UInt8.ofNat (i-1))
    unless recu == attendu do
      throw <| IO.userError s!"TTL incorrect pour {i}"
  for n in [0, 1, 2, 255, 256, 1500, 65515, 65516] do
    let original := { exemple with donnees := List.replicate n 0xaa }
    let octets := encoder original
    if n > 65515 then
      unless octets.isNone do
        throw <| IO.userError "Longueur excessive acceptée"
    else
      unless (octets >>= decoder) == some original do
        throw <| IO.userError s!"Décodage différent pour {n} octets"
  for i in [0:20] do
    for bit in [0:8] do
      let faux := vecteur.set i (vecteur[i]! ^^^ (1 <<< UInt8.ofNat bit))
      unless (transmettre faux).isNone do
        throw <| IO.userError s!"Altération ignorée dans l’octet {i}"

namespace VerificationIPv4

-- Les options, les indicateurs et le décalage sont conservés à chaque saut.
theorem entete_conservee (d s : Datagramme) (h : saut d = some s) :
    s.entete = { d.entete with ttl := d.entete.ttl - 1 } := by
  unfold saut at h
  split at h
  · contradiction
  · cases h
    rfl

-- Vecteurs calculés indépendamment, en mots de 16 bits en ordre réseau.
-- L'en-tête porte NOP, Router Alert, Record Route, EOL et trois zéros.
-- Seule l'option Router Alert (0x94) a son bit de copie à 1.
def options : List UInt8 := [1, 0x94, 4, 0, 0, 7, 3, 4, 0, 0, 0, 0]
def original : Datagramme :=
  ⟨{ exemple.entete with df := false, identification := 0x1234, options },
   (List.range 29).map UInt8.ofNat⟩

def adresses : List UInt8 := [192, 168, 0, 1, 192, 168, 0, 199]

def entree : List UInt8 :=
  [0x48, 0, 0, 61, 0x12, 0x34, 0, 0, 64, 17, 0xda, 0xc4] ++
    adresses ++ options ++ original.donnees

def premier : List UInt8 :=
  [0x48, 0, 0, 48, 0x12, 0x34, 0x20, 0, 63, 17, 0xbb, 0xd1] ++
    adresses ++ options ++ original.donnees.take 16

def dernier : List UInt8 :=
  [0x46, 0, 0, 37, 0x12, 0x34, 0, 2, 63, 17, 0x52, 0x75] ++
    adresses ++ [0x94, 4, 0, 0] ++ original.donnees.drop 16

def sortie := (entree.set 8 63).set 10 0xdb

example : encoder original = some entree := by decide +kernel
example : decoder entree = some original := by decide +kernel
example : transmettre entree = some sortie := by decide +kernel
example : transmettreMTU 48 entree = some [premier, dernier] := by decide +kernel
example : transmettreMTU 61 entree = some [sortie] := by decide +kernel
example : transmettreMTU 39 entree = none := by decide +kernel
example : transmettreMTU 68 vecteur = none := by decide +kernel
example : reassemblerOctets [dernier, premier] = some sortie := by decide +kernel
example : reassemblerOctets [entree] = some entree := by decide +kernel
example : reassemblerOctets [] = none := by decide +kernel
example : reassemblerOctets [premier] = none := by decide +kernel
example : reassemblerOctets [dernier] = none := by decide +kernel
example : reassemblerOctets [premier, premier, dernier] = none := by decide +kernel

-- Un second saut sur chaque morceau conserve les champs de fragmentation.
example : transmettre premier = some ((premier.set 8 62).set 10 0xbc) := by decide +kernel
example : transmettre dernier = some ((dernier.set 8 62).set 10 0x53) := by decide +kernel

-- La somme de chaque en-tête mal formé reste valide.
def invalide (xs : List UInt8) : Prop := controle xs = 0 ∧ decoder xs = none
instance (xs : List UInt8) : Decidable (invalide xs) := by unfold invalide; infer_instance

def court (verification : Nat) (opts : List UInt8) :=
  [0x46, 0, 0, 24, 0x12, 0x34, 0, 0, 64, 17] ++ octets verification ++ adresses ++ opts

-- Longueur absente, octet non nul après EOL, tailles 0, 1 et excessive.
example : invalide (court 0xe385 [1, 1, 1, 2]) := by decide +kernel
example : invalide (court 0xe488 [0, 0, 1, 0]) := by decide +kernel
example : invalide (court 0xde88 [7, 0, 0, 0]) := by decide +kernel
example : invalide (court 0xde87 [7, 1, 0, 0]) := by decide +kernel
example : invalide (court 0xda83 [7, 5, 4, 0]) := by decide +kernel
example : decoder ((vecteur.set 0 0x46).set 10 0xb7) = none := by decide +kernel
example : decoder (entree.set 22 5) = none := by decide +kernel
example : encoder { original with entete.options := [1] } = none := by decide +kernel
example : encoder { original with entete.options := List.replicate 44 1 } = none := by decide +kernel

-- Le premier fragment transporte sept octets au lieu d'un multiple de huit.
example : decoder ([0x45, 0, 0, 27, 0x12, 0x34, 0x20, 0, 64, 17, 0xc6, 0x85] ++
    adresses ++ List.replicate 7 0) = none := by decide +kernel
-- Fragment vide et décalage incompatible avec la longueur maximale.
example : decoder ([0x45, 0, 0, 20, 0x12, 0x34, 0, 1, 64, 17, 0xe6, 0x8b] ++
    adresses) = none := by decide +kernel
example : decoder ([0x45, 0, 0, 22, 0x12, 0x34, 0x1f, 0xff, 64, 17, 0xc6, 0x8b] ++
    adresses ++ [0, 0]) = none := by decide +kernel
-- Une option non copiable est interdite sur un fragment de décalage positif.
example : decoder ([0x46, 0, 0, 32, 0x12, 0x34, 0, 1, 64, 17, 0xda, 0x7c] ++
    adresses ++ [7, 3, 4, 0] ++ List.replicate 8 0) = none := by decide +kernel

def debut : Datagramme :=
  ⟨{ original.entete with ttl := 63, mf := true }, original.donnees.take 16⟩
def fin : Datagramme :=
  ⟨{ original.entete with ttl := 63, decalage := 2, options := [0x94, 4, 0, 0] },
   original.donnees.drop 16⟩

example : decoder premier = some debut := by decide +kernel
example : decoder dernier = some fin := by decide +kernel
example : reassembler [fin, debut] = saut original := by decide +kernel
example : reassembler [debut, { fin with entete.decalage := 1 }] = none := by decide +kernel
example : reassembler [debut, { fin with entete.decalage := 3 }] = none := by decide +kernel
example : reassembler [debut, { fin with entete.identification := 27 }] = none := by decide +kernel
example : reassembler [debut, { fin with entete.protocole := 1 }] = none := by decide +kernel
example : reassembler [debut, { fin with entete.source := ⟨192, 0, 2, 1⟩ }] = none := by decide +kernel
example : reassembler [debut, { fin with entete.destination := ⟨192, 0, 2, 2⟩ }] = none := by decide +kernel
example : reassembler [debut, { fin with entete.options := [] }] = none := by decide +kernel
example : reassembler [debut, { fin with entete.mf := true }] = none := by decide +kernel
example : reassembler [{ debut with entete.mf := false }, fin] = none := by decide +kernel
example : encoder { debut with entete.df := true } = none := by decide +kernel
example : encoder { fin with entete.df := true } = none := by decide +kernel
example : encoder { fin with entete.decalage := 8192 } = none := by decide +kernel
example : aligner [1, 7, 3, 4, 1] = [1, 7, 3, 4, 1, 0, 0, 0] := by decide +kernel
example : aligner options = options := by decide +kernel

-- Un second découpage ne doit pas perdre les bits MF ni les décalages.
example : ((fragmenter 40 debut).map fun fs =>
    fs.map fun f => (f.entete.decalage, f.entete.mf)) = some [(0, true), (1, true)] := by
  decide +kernel
example : ((fragmenter 32 fin).map fun fs =>
    fs.map fun f => (f.entete.decalage, f.entete.mf)) = some [(2, true), (3, false)] := by
  decide +kernel

-- Toutes les valeurs autorisées d'IHL, y compris les quarante NOP.
#eval show IO Unit from do
  for i in [0:11] do
    let d := { original with entete.options := List.replicate (4*i) 1 }
    let some paquet := encoder d | throw <| IO.userError "Options refusées"
    unless paquet.head? == some (UInt8.ofNat (0x45+i)) && decoder paquet == some d do
      throw <| IO.userError s!"IHL incorrect pour {4*i} octets d’options"
    for j in [20:20+4*i] do
      let faux := paquet.set j (paquet[j]! ^^^ 1)
      unless (decoder faux).isNone do
        throw <| IO.userError "Option altérée acceptée"
  let limite := { original with
    entete.options := List.replicate 40 1, donnees := List.replicate 65475 0 }
  unless (encoder limite >>= decoder) == some limite do
    throw <| IO.userError "Limite de 65535 octets refusée"
  unless (encoder { limite with donnees := 0 :: limite.donnees }).isNone do
    throw <| IO.userError "Limite de 65535 octets dépassée"

-- Les longueurs choisies encadrent les frontières des blocs de huit octets.
#eval show IO Unit from do
  for n in [0, 1, 7, 8, 9, 15, 16, 17, 47, 95, 512, 1501, 4097] do
    let d := { original with donnees := (List.range n).map UInt8.ofNat }
    let some paquet := encoder d | throw <| IO.userError "Paquet de test refusé"
    for mtu in [40, 41, 47, 48, 56, 68, 96, 512, 1500] do
      let some fs := transmettreMTU mtu paquet | throw <| IO.userError "Découpe refusée"
      unless fs.all (fun xs => xs.length ≤ mtu) do
        throw <| IO.userError "MTU dépassée"
      unless reassemblerOctets fs.reverse == transmettre paquet do
        throw <| IO.userError s!"Réassemblage incorrect pour {n} octets et une MTU de {mtu}"

-- Cas extrême du modèle, un bloc par morceau et le dernier incomplet.
#eval show IO Unit from do
  let d := { exemple with entete.df := false, donnees := List.replicate 65515 42 }
  let some paquet := encoder d | throw <| IO.userError "Paquet maximal refusé"
  let some fs := transmettreMTU 28 paquet | throw <| IO.userError "Découpe maximale refusée"
  unless fs.length == 8190 && reassemblerOctets fs.reverse == transmettre paquet do
    throw <| IO.userError "Erreur à la frontière des 8190 fragments"
  unless (reassemblerOctets (paquet :: fs)).isNone do
    throw <| IO.userError "Lot surdimensionné accepté"

end VerificationIPv4

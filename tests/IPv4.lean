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

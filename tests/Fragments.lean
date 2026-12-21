-- Author : Dmytro Shytyi , date 21:12:2026
-- Sous les conditions de décodage de l'en-tête, les règles de
-- fragmentation du filtre et de la démonstration sont identiques.
open ExtractionC in
theorem accordFragment (d : IPv4.Datagramme) (champ : Nat)
    (reserve : champ < 32768)
    (options : d.entete.optionsCopiees.isSome = true)
    (df : d.entete.df = (champ / 16384 == 1))
    (mf : d.entete.mf = (champ / 8192 % 2 == 1))
    (pos : d.entete.decalage = champ % 8192)
    (borne : d.entete.longueur + d.donnees.length ≤ 65535) :
    fragment d.entete.ttl d.entete.longueur (d.entete.longueur + d.donnees.length) champ =
      IPv4.valide d := by
  have indice : champ % 8192 < 8192 := by omega
  have longueur : d.entete.longueur ≤ d.entete.longueur + d.donnees.length := by omega
  have place : d.entete.longueur + d.donnees.length + 8 * (champ % 8192) =
      d.entete.longueur + 8 * (champ % 8192) + d.donnees.length := by omega
  simp [fragment, IPv4.valide, reserve, borne, options, df, mf, pos, indice,
    longueur, capacite _ _ borne, place]

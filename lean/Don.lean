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

end Don

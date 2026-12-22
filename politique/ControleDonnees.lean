-- Author : Dmytro Shytyi , date 21:12:2026
namespace VerificationIndependante

lireOctets original depuis "UKLEAN_ORIGINAL"
lireOctets recu depuis "UKLEAN_CERTIFICAT"

open Attestation

-- La valeur de repli ne suffit jamais à valider une lecture manquante.
def regle := (lire original dictionnaire).getD ⟨0,0,0,0⟩

theorem lecture : lire original dictionnaire = some regle := by decide +kernel
theorem langues : verifier (ligne original) regle = true := by decide +kernel
theorem document : recu = Grammaire.octets (donnees original dictionnaire regle) := by
  decide +kernel

theorem conforme (t l : Nat) :
    recu = Grammaire.octets (donnees original dictionnaire regle) ∧
    (sens original dictionnaire t l ↔ accepte regle t l) ∧
    Grammaire.lireFrancais (Grammaire.octets (francais regle)) = some regle ∧
    Grammaire.lireAnglais (Grammaire.octets (anglais regle)) = some regle :=
  ⟨document, (exactitude _ _ _ lecture).2.2.2 t l, (certificatLectures _ _ langues).2.2⟩

end VerificationIndependante

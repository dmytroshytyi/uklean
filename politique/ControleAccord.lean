-- Author : Dmytro Shytyi , date 22:12:2026
-- Seul le fichier de décision est facultatif. Le contrôle n’exécute
-- aucune instruction issue d’un candidat ni du compilateur C.
lireOctets demande depuis "UKLEAN_DEMANDE"
lireOctets fichier depuis "UKLEAN_CANDIDAT"
lireOctets decision depuis "UKLEAN_DECISION"

def analyses := Attestation.dictionnaire
def politique := (Attestation.lire fichier analyses).getD ⟨0,0,0,0⟩

theorem analyseComplete : Attestation.lire fichier analyses = some politique := by decide +kernel
theorem langues : verifier (Attestation.ligne fichier) politique = true := by decide +kernel
theorem litteralControle :
    Grammaire.lireLean (Grammaire.octets (litteral politique)) = some politique := by decide +kernel

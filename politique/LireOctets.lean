-- Author : Dmytro Shytyi , date 21:12:2026
-- Le fichier de contrôle est construit uniquement à partir du dépôt.
-- Seuls des littéraux numériques proviennent des fichiers externes.
open Lean Elab Command in
elab "lireOctets " nom:ident " depuis " variableEnv:str : command => do
  let some chemin ← IO.getEnv variableEnv.getString
    | if variableEnv.getString == "UKLEAN_DECISION" then
        elabCommand (← `(def $nom : List UInt8 := []))
        return
      else throwError "Variable de chemin manquante."
  let octets ← IO.FS.withFile chemin .read fun fichier => do
    let bloc ← fichier.read 2048
    unless (← fichier.read 1).isEmpty do
      throw (IO.userError "Fichier trop long ou lecture incomplète.")
    pure bloc
  if octets.size == 0 || octets.size == 2048 then
    throwError "Longueur de fichier incorrecte."
  let nombres := octets.data.map fun c => Syntax.mkNumLit (toString c.toNat)
  elabCommand (← `(def $nom : List UInt8 := [$[$nombres],*]))

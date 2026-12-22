/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ressources.h"
#include "modele.h"
#include "morpho.h"
#include <string.h>

static const unsigned char attestation[] = {
#include "attestation.inc"
};

/* Le premier contrôle sélectionne les lectures dans l'export intégral.
   La grammaire Lean effectue un second contrôle sur les octets d'origine. */
int attester_vesum(FILE *f)
{
    static const char *const formes[]={"прийняти","пакет","довжина","байтів"};
    static const char *const traits[]={"verb:perf:inf","noun:inanim:m:v_zna",
                                      "noun:inanim:f:v_naz","noun:inanim:p:v_rod"};
    static const char *const lemmes[]={"прийняти","пакет","довжина","байт"};
    static const unsigned positions[]={0,1,10,15};
    Morpho *d=vesum_load(RESSOURCE("build/dict_corp_vis.txt"),formes,4);
    if (!d) return 5;
    fwrite(attestation,1,sizeof attestation,f);
    fputs("\ndef analyses : List Attestation.Analyse := [\n",f);
    int code=0;
    for (unsigned i=0;i<4;++i) {
        const char *lemme, *etiquettes;
        if (morpho_count(d,formes[i],NULL,traits[i])!=1 ||
            !morpho_candidat(d,formes[i],traits[i],0,&lemme,&etiquettes) ||
            strcmp(lemme,lemmes[i]) || strcmp(etiquettes,traits[i])) {
            code=3;
            break;
        }
        fprintf(f,"  (%u, \"%s\", \"%s\", \"%s\")%s\n",positions[i],formes[i],lemme,etiquettes,i==3?"":",");
    }
    morpho_free(d);
    if (code) return code;
    fputs("]\ntheorem analyseComplete : Attestation.lire fichier analyses = some politique := by decide +kernel\n"
          "theorem accordSource : Attestation.ligne fichier = source_politique := by decide +kernel\n"
          "theorem interpretation (t l : Nat) : Attestation.sens fichier analyses t l ↔ accepte politique t l :=\n"
          "  (Attestation.exactitude _ _ _ analyseComplete).2.2.2 t l\n"
          "\ndef main (args : List String) : IO Unit := do\n"
          "  let [chemin] := args | throw (IO.userError \"Fichier d’origine attendu.\")\n"
          "  unless (← IO.FS.readBinFile chemin).data.toList == fichier do\n"
          "    throw (IO.userError \"Source différente de la saisie certifiée.\")\n"
          "  IO.println \"Source identique octet par octet.\"\n",f);
    return ferror(f) ? 5 : 0;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_registre.h"
#include <assert.h>

int main(void)
{
    RegistreIR r={0};
    Grandeur q=ir_unite("год");
    RefIR heure=ir_nombre(&r,q);
    RefIR minutes=ir_nombre(&r,ir_unite("хвилин"));
    RefIR deux=ir_constante(&r,rat(2,1));
    RefIR duree=ir_calcul(&r,deux,'*',heure);
    RefIR n=ir_calcul(&r,duree,'/',minutes);
    RefIR inverse=ir_calcul(&r,n,'*',minutes);
    assert(ir_controle(&r,duree,'=',inverse));
    assert(ir_mouvement(&r,1,1,'=',n) && ir_mouvement(&r,2,1,'=',deux));
    assert(ir_transferer(&r,1,2,1,deux));
    RefIR solde=ir_affine(&r,minutes,ir_calcul(&r,deux,'*',minutes),duree,true);
    assert(ir_controle(&r,solde,'=',ir_solde(&r,1,1)));
    RefIR zero=ir_constante(&r,rat(0,1));
    RefIR un=ir_constante(&r,rat(1,1));
    RefIR racine=ir_resoudre(&r,deux,minutes,un,heure);
    assert(racine && rat_egal(r.noeuds[racine].q.valeur,rat(3540,1)));
    RegistreIR essai=r;
    assert(!ir_resoudre(&essai,deux,minutes,deux,heure));
    essai=r;
    assert(!ir_resoudre(&essai,deux,minutes,zero,un));
    return !ir_preuve(stdout,&r,ir_solde(&r,1,1));
}

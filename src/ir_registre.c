/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_registre.h"
#include <inttypes.h>

static bool refuser(RegistreIR *r)
{
    r->erreur=true;
    return false;
}

RefIR ir_nombre(RegistreIR *r, Grandeur q)
{
    if (r->erreur || r->n>=IR_MAX || q.valeur.d<=0) return refuser(r);
    r->noeuds[++r->n]=(CalculIR){q,r->ancre,0,0,'#'};
    return (RefIR)r->n;
}

RefIR ir_constante(RegistreIR *r, Rat x)
{
    Grandeur q={.valeur=x};
    return ir_nombre(r,q);
}

RefIR ir_calcul(RegistreIR *r, RefIR a, char op, RefIR b)
{
    if (!a || a>r->n || !b || b>r->n) return refuser(r);
    Grandeur x=r->noeuds[a].q, y=r->noeuds[b].q;
    RefIR i=ir_nombre(r,ir_operation(x,op,y));
    if (i) r->noeuds[i]=(CalculIR){r->noeuds[i].q,r->ancre,a,b,op};
    return i;
}

bool ir_controle(RegistreIR *r, RefIR a, char relation, RefIR b)
{
    if (r->erreur || !a || a>r->n || !b || b>r->n ||
        r->nb_controles==IR_CONTROLES) return refuser(r);
    Grandeur x=r->noeuds[a].q, y=r->noeuds[b].q;
    if (!ir_meme_dim(x.dim,y.dim)) return refuser(r);
    Rat d=rat_sub(x.valeur,y.valeur);
    if (!d.d || !(relation=='=' ? d.n==0 : relation=='<' ? d.n<0 :
                  relation=='L' && d.n<=0)) return refuser(r);
    r->controles[r->nb_controles++]=(ControleIR){a,b,relation};
    return true;
}

static unsigned precedent(const RegistreIR *r, unsigned agent, unsigned objet)
{
    for (unsigned i=r->nb_etats;i;--i)
        if (r->etats[i].agent==agent && r->etats[i].objet==objet) return i;
    return 0;
}

RefIR ir_solde(const RegistreIR *r, unsigned agent, unsigned objet)
{
    return r->etats[precedent(r,agent,objet)].valeur;
}

static bool enregistrer(RegistreIR *r, unsigned agent, unsigned objet, RefIR valeur)
{
    unsigned i=precedent(r,agent,objet);
    if (r->erreur || !agent || !objet || agent>UINT16_MAX || objet>UINT16_MAX ||
        !valeur || valeur>r->n || r->nb_etats==IR_ETATS ||
        r->noeuds[valeur].q.valeur.n<0) return refuser(r);
    r->etats[++r->nb_etats]=(EtatIR){agent,objet,r->etats[i].version+1,valeur,r->ancre};
    return true;
}

bool ir_mouvement(RegistreIR *r, unsigned agent, unsigned objet, char op, RefIR valeur)
{
    RefIR avant=ir_solde(r,agent,objet);
    if (!valeur || valeur>r->n || r->noeuds[valeur].q.valeur.n<0) return refuser(r);
    if (op=='=' && !avant) return enregistrer(r,agent,objet,valeur);
    if (!avant || (op!='+' && op!='-')) return refuser(r);
    return enregistrer(r,agent,objet,ir_calcul(r,avant,op,valeur));
}

bool ir_transferer(RegistreIR *r, unsigned de, unsigned vers, unsigned objet, RefIR montant)
{
    RefIR a=ir_solde(r,de,objet), b=ir_solde(r,vers,objet);
    if (!a || !b || de==vers || !montant || montant>r->n ||
        r->noeuds[montant].q.valeur.n<=0 || r->nb_etats+2>IR_ETATS) return refuser(r);
    RefIR x=ir_calcul(r,a,'-',montant);
    RefIR y=ir_calcul(r,b,'+',montant);
    if (!x || !y || r->noeuds[x].q.valeur.n<0) return refuser(r);
    RefIR avant=ir_calcul(r,a,'+',b);
    RefIR apres=ir_calcul(r,x,'+',y);
    return ir_controle(r,avant,'=',apres) && enregistrer(r,de,objet,x) &&
           enregistrer(r,vers,objet,y);
}

static void litteral(FILE *f, Rat x)
{
    fprintf(f,"((%" PRId64 " : Rat) / %" PRId64 ")",x.n,x.d);
}

bool ir_preuve(FILE *f, const RegistreIR *r, RefIR cible)
{
    if (!f || r->erreur || !cible || cible>r->n) return false;
    fputs("-- Author : Dmytro Shytyi , date 21:12:2026\nimport Std\n\nnamespace Registre\n",f);
    for (unsigned i=1;i<=r->n;++i) {
        const CalculIR *t=r->noeuds+i;
        fprintf(f,"-- Octets %u %u\ndef q%u : Rat := ",t->ancre.debut,t->ancre.fin,i);
        if (t->op=='#') litteral(f,t->q.valeur);
        else fprintf(f,"q%u %c q%u",t->a,t->op,t->b);
        fputc('\n',f);
        if (t->op=='/')
            fprintf(f,"theorem diviseur%u : q%u ≠ 0 := by decide +kernel\n",i,t->b);
    }
    for (unsigned i=1;i<=r->nb_etats;++i) {
        const EtatIR *e=r->etats+i;
        fprintf(f,"def compte_%u_%u_v%u : Rat := q%u\n",e->agent,e->objet,e->version,e->valeur);
        fprintf(f,"theorem solde%u : 0 ≤ compte_%u_%u_v%u := by decide +kernel\n",
                i,e->agent,e->objet,e->version);
    }
    for (unsigned i=0;i<r->nb_controles;++i) {
        const ControleIR *c=r->controles+i;
        fprintf(f,"theorem controle%u : q%u %s q%u := by decide +kernel\n",i+1,c->gauche,
                c->relation=='L'?"≤":c->relation=='<'?"<":"=",c->droite);
    }
    fprintf(f,"def modele (x : Rat) : Prop := x = q%u\ndef solution : Rat := ",cible);
    litteral(f,r->noeuds[cible].q.valeur);
    fputs("\ntheorem resultat : modele solution := by unfold modele; decide +kernel\n"
          "theorem reponseUnique : ∃ x, modele x ∧ ∀ y, modele y → y = x :=\n"
          "  ⟨solution, resultat, fun _ h => Eq.trans h (Eq.symm resultat)⟩\n"
          "#eval IO.println (toString solution)\nend Registre\n",f);
    return !ferror(f);
}

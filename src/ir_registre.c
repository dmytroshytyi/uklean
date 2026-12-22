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

/* Les deux mesures ont la même dimension. Le nombre de lots est sans
   dimension. Vérifier la borne demandée et celle de l'entier voisin. */
RefIR ir_lots(RegistreIR *g, RefIR besoin, RefIR taille, RefIR zero, RefIR un, bool plafond)
{
    if (!ir_controle(g,zero,'L',besoin) || !ir_controle(g,zero,'<',taille)) return 0;
    Rat t=rat_div(g->noeuds[besoin].q.valeur,g->noeuds[taille].q.valeur);
    if (!t.d) return 0;
    int64_t n=t.n/t.d;
    if (plafond && t.n%t.d) ++n;
    RefIR k=ir_constante(g,rat(n,1));
    RefIR quantite=ir_calcul(g,k,'*',taille);
    if (plafond) {
        if (!ir_controle(g,besoin,'L',quantite)) return 0;
        if (!n) return k;
        RefIR avant=ir_calcul(g,k,'-',un);
        if (!ir_controle(g,ir_calcul(g,avant,'*',taille),'<',besoin)) return 0;
    } else {
        if (!ir_controle(g,quantite,'L',besoin)) return 0;
        RefIR apres=ir_calcul(g,k,'+',un);
        if (!ir_controle(g,besoin,'<',ir_calcul(g,apres,'*',taille))) return 0;
    }
    return k;
}

/* Résoudre x * coefficient + fixe = total, puis substituer le résultat.
   Une pente nulle ne détermine jamais une solution unique. */
RefIR ir_affine(RegistreIR *r, RefIR coefficient, RefIR fixe, RefIR total, bool entier)
{
    if (r->racine || !coefficient || coefficient>r->n ||
        !r->noeuds[coefficient].q.valeur.n) return refuser(r);
    RefIR reste=ir_calcul(r,total,'-',fixe);
    RefIR x=ir_calcul(r,reste,'/',coefficient);
    if (!x || (entier && r->noeuds[x].q.valeur.d!=1)) return refuser(r);
    Grandeur zero=r->noeuds[x].q;
    zero.valeur=rat(0,1);
    if (!ir_controle(r,ir_nombre(r,zero),'L',x)) return 0;
    RefIR produit=ir_calcul(r,x,'*',coefficient);
    if (!ir_controle(r,ir_calcul(r,produit,'+',fixe),'=',total)) return 0;
    r->coefficient=coefficient;
    r->fixe=fixe;
    r->total=total;
    r->racine=x;
    return x;
}

RefIR ir_resoudre(RegistreIR *r, RefIR a, RefIR b, RefIR c, RefIR d)
{
    if (!a || a>r->n || !b || b>r->n || !c || c>r->n || !d || d>r->n ||
        r->nb_relations==IR_CONTROLES || !ir_meme_dim(r->noeuds[a].q.dim,(Dim){0}) ||
        !ir_meme_dim(r->noeuds[c].q.dim,(Dim){0})) return refuser(r);
    RefIR pente=ir_calcul(r,a,'-',c);
    RefIR ecart=ir_calcul(r,d,'-',b);
    RefIR x=ir_calcul(r,ecart,'/',pente);
    if (!x) return 0;
    RefIR ax=ir_calcul(r,a,'*',x);
    RefIR cx=ir_calcul(r,c,'*',x);
    RefIR gauche=ir_calcul(r,ax,'+',b);
    RefIR droite=ir_calcul(r,cx,'+',d);
    if (!ir_controle(r,gauche,'=',droite)) return 0;
    r->relations[r->nb_relations++]=(RelationIR){a,b,c,d,x};
    return x;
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

static void graphe(FILE *f, const RegistreIR *r)
{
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
    if (r->racine) {
        fprintf(f,"def equation (x : Rat) : Prop := x * q%u + q%u = q%u\n"
                  "theorem substitution : equation q%u := by unfold equation; decide +kernel\n"
                  "theorem identite (x : Rat) (h : equation x) : x = q%u := by\n"
                  "  have h0 : q%u ≠ 0 := by decide +kernel\n"
                  "  have h1 := substitution\n"
                  "  unfold equation at h h1\n"
                  "  have eq := Rat.add_right_cancel q%u (h.trans h1.symm)\n"
                  "  have d := congrArg (fun y : Rat => y / q%u) eq\n"
                  "  simpa only [Rat.mul_div_cancel h0] using d\n",
                  r->coefficient,r->fixe,r->total,r->racine,r->racine,
                  r->coefficient,r->fixe,r->coefficient);
    }
    if (r->nb_relations) fputs(
          "theorem racineUnique (a b c d x y : Rat) (h : a ≠ c)\n"
          "    (hx : a*x + b = c*x + d) (hy : a*y + b = c*y + d) : x = y := by\n"
          "  have produit : (a-c)*(x-y) = 0 := by grind\n"
          "  have nonnul : a-c ≠ 0 := by grind\n"
          "  have nul := (Rat.mul_eq_zero.mp produit).resolve_left nonnul\n"
          "  grind\n",f);
    for (unsigned i=0;i<r->nb_relations;++i) {
        const RelationIR *u=&r->relations[i];
        fprintf(f,"def relation%u (x : Rat) : Prop := q%u*x + q%u = q%u*x + q%u\n",
                i,u->a,u->b,u->c,u->d);
        fprintf(f,"theorem resolution%u : relation%u q%u ∧ ∀ y, relation%u y → y = q%u := by\n"
                "  have h : relation%u q%u := by unfold relation%u; decide +kernel\n"
                "  exact ⟨h, fun y hy => racineUnique q%u q%u q%u q%u y q%u (by decide +kernel) hy h⟩\n",
                i,i,u->x,i,u->x,i,u->x,i,u->a,u->b,u->c,u->d,u->x);
    }
}

static bool conclure(FILE *f, const RegistreIR *r, RefIR cible)
{
    fprintf(f,"def modele (x : Rat) : Prop := x = q%u\ndef solution : Rat := ",cible);
    litteral(f,r->noeuds[cible].q.valeur);
    fputs("\ntheorem resultat : modele solution := by unfold modele; decide +kernel\n"
          "theorem reponseUnique : ∃ x, modele x ∧ ∀ y, modele y → y = x :=\n"
          "  ⟨solution, resultat, fun _ h => Eq.trans h (Eq.symm resultat)⟩\n"
          "#eval IO.println (toString solution)\nend Registre\n",f);
    return !ferror(f);
}

bool ir_preuve(FILE *f, const RegistreIR *r, RefIR cible)
{
    if (!f || r->erreur || !cible || cible>r->n) return false;
    graphe(f,r);
    if (r->optimum) {
        fputs("def admissible (x : Rat) : Prop := 0 ≤ x",f);
        for (unsigned i=0;i<r->nb_limites;++i) {
            LimiteIR l=r->limites[i];
            if (r->plafond) fprintf(f," ∧ q%u ≤ x * q%u",l.borne,l.cout);
            else fprintf(f," ∧ x * q%u ≤ q%u",l.cout,l.borne);
        }
        fprintf(f,"\ntheorem optimalite : admissible q%u ∧ ¬ admissible (q%u %c 1)"
                  " := by unfold admissible; decide +kernel\n",r->optimum,r->optimum,r->plafond?'-':'+');
    }
    if (r->decision) {
        fputs("def compatible : Bool := decide (",f);
        for (unsigned i=0;i<r->nb_limites;++i) {
            LimiteIR l=r->limites[i];
            fprintf(f,"%sq%u ≤ q%u",i?" ∧ ":"",l.cout,l.borne);
        }
        fprintf(f,")\ntheorem controle : compatible = %s := by decide +kernel\n"
                  "theorem reponseUnique : ∃ x : Bool, x = compatible ∧ ∀ y, y = compatible → y = x :=\n"
                  "  ⟨compatible, rfl, fun _ h => h⟩\n"
                  "#eval compatible\nend Registre\n",
                  r->noeuds[cible].q.valeur.n?"true":"false");
        return !ferror(f);
    }
    return conclure(f,r,cible);
}

/* Exposer les deux montants sans publier de solution avant le choix.
   Le noyau vérifie les valeurs rendues et leur différence. */
bool ir_alternative(FILE *f, const RegistreIR *r, RefIR a, RefIR b, RefIR choix,
                    NatureChoix mode, const char *question)
{
    if (!f || r->erreur || !a || !b || a>r->n || b>r->n ||
        (choix && choix!=a && choix!=b)) return false;
    const char *premier, *second;
    switch (mode) {
    case BASE_TERRAIN: premier="initiale"; second="solde"; break;
    case NOMBRE_SEMAINES: premier="quatre"; second="cinq"; break;
    case HYPOTHESE:
        if (!question) return false;
        premier="premiere"; second="seconde"; break;
    default: return false;
    }
    graphe(f,r);
    if (mode==HYPOTHESE) fprintf(f,"-- Question. %s\n",question);
    fprintf(f,"def %s : Rat := q%u\ndef %s : Rat := q%u\n",premier,a,second,b);
    fprintf(f,"theorem distinction : %s ≠ %s := by decide +kernel\n"
              "theorem montants : %s = ",premier,second,premier);
    litteral(f,r->noeuds[a].q.valeur);
    fprintf(f," ∧ %s = ",second);
    litteral(f,r->noeuds[b].q.valeur);
    fputs(" := by decide +kernel\n",f);
    if (!choix) {
        fprintf(f,"#eval IO.println (toString %s)\n#eval IO.println (toString %s)\n"
                  "end Registre\n",premier,second);
        return !ferror(f);
    }
    if (mode==HYPOTHESE) fprintf(f,"-- Réponse retenue. %s\n",choix==a?"Oui.":"Non.");
    else if (mode==NOMBRE_SEMAINES) fprintf(f,"-- Nombre de périodes retenu par le lecteur : %u.\n",choix==a?4u:5u);
    else fprintf(f,"-- Le calcul utilise la %s.\n",choix==a?"surface initiale":"surface restante");
    if (!conclure(f,r,choix)) return false;
    fprintf(f,"theorem lecture : Registre.solution = Registre.%s := by decide +kernel\n",
            choix==a?premier:second);
    return !ferror(f);
}

/* Le candidat ne devient une solution qu'après accord explicite.
   La preuve porte sur les calculs faits sous la convention indiquée. */
bool ir_condition(FILE *f, const RegistreIR *r, RefIR candidat, const char *question, bool accepte, const char *convention)
{
    if (!f || r->erreur || !candidat || candidat>r->n || !question) return false;
    graphe(f,r);
    fprintf(f,"-- Question. %s\ndef candidat : Rat := q%u\ntheorem proposition : candidat = ",
            question,candidat);
    litteral(f,r->noeuds[candidat].q.valeur);
    fputs(" := by decide +kernel\n",f);
    if (!accepte) {
        fputs("#eval IO.println (toString candidat)\nend Registre\n",f);
        return !ferror(f);
    }
    if (convention) fprintf(f,"-- Convention scolaire. %s\n",convention);
    else fputs("-- Hypothèse acceptée explicitement.\n",f);
    if (!conclure(f,r,candidat)) return false;
    fputs("theorem lecture : Registre.solution = Registre.candidat := by decide +kernel\n",f);
    return !ferror(f);
}

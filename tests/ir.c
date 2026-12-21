/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_rat.h"
#include "ir_unites.h"
#include "ir_registre.h"
#include "ir_commerce.h"
#include "ir_parts.h"
#include "ir_taux.h"
#include "ir_comparer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void rationnels(void)
{
    assert(rat_egal(rat_lire("1,25",4),rat(5,4)));
    assert(rat_egal(rat_lire("0.125",5),rat(1,8)));
    assert(rat_egal(rat_lire("-9223372036854775808",20),rat(INT64_MIN,1)));
    assert(!rat_lire("9223372036854775808",19).d);
    assert(!rat_lire("0,2.1",5).d && !rat_lire("2,",2).d);
    assert(!rat_lire("0e1",3).d && !rat_lire("+,2",3).d);
    assert(!rat_div(rat(0,1),rat(0,1)).d);
    assert(!rat_add(rat(INT64_MAX,1),rat(1,1)).d);
    assert(!rat_sub(rat(INT64_MIN,1),rat(1,1)).d);
    assert(!rat_mul(rat(INT64_MIN,1),rat(-1,1)).d);
    assert(rat_egal(rat_add(rat(1,INT64_MAX),rat(2,INT64_MAX)),rat(3,INT64_MAX)));
    assert(rat_egal(rat_mul(rat(INT64_MAX,17),rat(17,INT64_MAX)),rat(1,1)));
    assert(!rat_mul((Rat){0},rat(1,1)).d);
}

static void unites(void)
{
    Grandeur h=ir_unite("год"), m=ir_unite("хвилин"), kg=ir_unite("кг");
    Grandeur deux={rat(2,1),{{0},0,0}}, minutes={rat(120,1),{{0},0,0}};
    Grandeur duree=ir_operation(deux,'*',h);
    assert(rat_egal(duree.valeur,ir_operation(minutes,'*',m).valeur));
    Grandeur prix=ir_unite("грн"), taux=ir_operation(prix,'/',h);
    assert(ir_lier(taux,duree,prix.dim)=='*');
    assert(ir_lier(prix,taux,h.dim)=='/');
    assert(!ir_lier(prix,kg,h.dim));
    assert(!ir_operation(prix,'+',ir_unite("€")).valeur.d);
    assert(!ir_operation(prix,'+',duree).valeur.d);
    assert(!ir_operation(prix,'/',ir_unite("$")).valeur.d);
    assert(!ir_unite("місяць").valeur.d);
    Grandeur x={rat(1,1),ir_dimension(COMPTE_IR,1,0)};
    Grandeur y={rat(1,1),ir_dimension(COMPTE_IR,2,0)};
    assert(!ir_operation(x,'+',y).valeur.d);
}

static void mouvements(void)
{
    for (unsigned i=1;i<=2;++i) {
        RegistreIR r={0};
        Grandeur x={rat(8,1),ir_dimension(COMPTE_IR,1,0)};
        RefIR huit=ir_nombre(&r,x);
        assert(ir_mouvement(&r,1,1,'=',huit) && ir_mouvement(&r,2,1,'=',huit));
        x.valeur=rat(3,1);
        assert(ir_transferer(&r,i,3-i,1,ir_nombre(&r,x)));
        assert(r.noeuds[ir_solde(&r,1,1)].q.valeur.n==(i==1?5:11));
        assert(r.noeuds[ir_solde(&r,2,1)].q.valeur.n==(i==2?5:11));
        assert(r.etats[1].valeur==huit && r.etats[4].version==2);
        assert(!ir_transferer(&r,i,3-i,1,huit) && r.nb_etats==4);
    }
}

static void commerce(void)
{
    RegistreIR r={0};
    Grandeur piece={rat(1,1),ir_dimension(COMPTE_IR,1,0)};
    RefIR unite=ir_nombre(&r,piece);
    piece.valeur=rat(5,1);
    RefIR cinq=ir_nombre(&r,piece);
    RefIR euro=ir_nombre(&r,ir_unite("€"));
    RefIR cout=ir_calcul(&r,euro,'/',unite);
    RefIR trois=ir_constante(&r,rat(3,1));
    RefIR prix=ir_calcul(&r,cout,'*',trois);
    CommerceIR a={.agent=1,.objet=1}, b={.agent=2,.objet=1};
    assert(ir_transaction(&r,&a,false,cinq,cout));
    assert(ir_transaction(&r,&b,false,cinq,prix));
    assert(ir_transaction(&r,&a,true,unite,prix));
    assert(ir_transaction(&r,&b,true,unite,prix));
    RefIR gain=ir_benefice(&r,&a);
    assert(gain && r.noeuds[gain].q.valeur.n==2);
    RefIR neutre=ir_benefice(&r,&b);
    assert(neutre && r.noeuds[neutre].q.valeur.n==0);
    assert(ir_transaction(&r,&a,false,cinq,prix));
    assert(!ir_transaction(&r,&a,true,unite,prix) && r.erreur);
}

static void partage(void)
{
    for (unsigned i=0;i<2;++i) {
        RegistreIR r={0};
        RefIR tout=ir_constante(&r,rat(24,1));
        RefIR tiers=ir_constante(&r,rat(1,3));
        RefIR moitie=ir_constante(&r,rat(1,2));
        PartageIR p={.initial=tout};
        assert(ir_partager(&r,&p,tiers,false));
        assert(ir_partager(&r,&p,moitie,i));
        assert(r.noeuds[p.reste].q.valeur.n==(i?8:4));
        assert(!ir_partager(&r,&p,moitie,false));
    }
}

static void taux(void)
{
    RegistreIR r={0};
    RefIR x=ir_constante(&r,rat(100,1));
    RefIR t=ir_constante(&r,rat(1,5));
    RefIR y=ir_varier(&r,x,x,(VariationIR){1,t,false});
    RefIR z=ir_varier(&r,x,y,(VariationIR){-1,t,false});
    RefIR w=ir_varier(&r,x,y,(VariationIR){-1,t,true});
    assert(ir_controle(&r,z,'<',x) && ir_controle(&r,w,'=',x));
    assert(r.noeuds[z].q.valeur.n==96);
}

static void comparer(void)
{
    MentionIR m[]={{1,ir_genre("іван"),false,SUJET_IR},
                   {2,ir_genre("марія"),false,INDIRECT_IR},
                   {3,ir_genre("олена"),false,INDIRECT_IR},
                   {4,0,true,DIRECT_IR}};
    assert(ir_pronom(m,4,"він")==1 && ir_pronom(m,4,"вони")==4);
    assert(!ir_pronom(m,4,"вона") && ir_pronom(m,2,"її")==2);
    m[2].rang=SUJET_IR;
    assert(ir_pronom(m,4,"вона")==3);
    MentionIR double_genre[]={{1,'b',false,SUJET_IR},{2,'f',false,SUJET_IR}};
    assert(ir_pronom(double_genre,2,"він")==1 && !ir_pronom(double_genre,2,"вона"));
    RegistreIR r={0};
    Grandeur base={rat(8,1),ir_dimension(COMPTE_IR,1,0)};
    RefIR huit=ir_nombre(&r,base);
    assert(ir_mouvement(&r,1,1,'=',huit));
    RefIR deux=ir_constante(&r,rat(2,1));
    assert(ir_comparer(&r,(ComparaisonIR){2,1,1,'*',deux}));
    assert(r.noeuds[ir_solde(&r,2,1)].q.valeur.n==4);
    assert(ir_comparer(&r,(ComparaisonIR){2,3,1,'+',huit}));
    assert(r.noeuds[ir_solde(&r,3,1)].q.valeur.n==12);
    assert(!ir_comparer(&r,(ComparaisonIR){3,1,1,'+',huit}));
}

/* Partir de la solution pour générer les données de l'équation. */
static void equations(void)
{
    for (int k=-5;k<=5;++k) {
        for (int x=0;x<=20;++x) {
            RegistreIR r={0};
            RefIR coefficient=ir_constante(&r,rat(k,1));
            RefIR fixe=ir_constante(&r,rat(7,1));
            RefIR total=ir_constante(&r,rat(x*k+7,1));
            RefIR resultat=ir_affine(&r,coefficient,fixe,total,true);
            if (!k) assert(!resultat && r.erreur);
            else {
                assert(resultat && rat_egal(r.noeuds[resultat].q.valeur,rat(x,1)));
                assert(!ir_affine(&r,coefficient,fixe,total,true));
            }
        }
    }
    for (int entier=0;entier<=1;++entier) {
        RegistreIR r={0};
        RefIR deux=ir_constante(&r,rat(2,1));
        RefIR trois=ir_constante(&r,rat(3,1));
        RefIR x=ir_affine(&r,deux,deux,trois,entier);
        if (entier) assert(!x && r.erreur);
        else assert(x && rat_egal(r.noeuds[x].q.valeur,rat(1,2)));
    }
}

int main(void)
{
    rationnels();
    equations();
    unites();
    mouvements();
    commerce();
    partage();
    taux();
    comparer();
    puts("Contrôles du modèle intermédiaire réussis.");
    return 0;
}

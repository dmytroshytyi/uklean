/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ressources.h"
#include "seuils.h"
#include "dag.h"
#include "entete.h"
#include "lexique.h"
#include "preuve.h"
#include <locale.h>
#include <stdlib.h>

/* Une version est une conjonction de règles. Chaque fait compare une
   variable à une constante. Les implications peuvent relier les axes. */
enum { MAX_REGLES=8, MAX_POINTS=1+2*2*MAX_REGLES*(HYP+1) };
typedef struct {
    const char *chemin;
    Phrase phrases[MAX_REGLES];
    Regle regles[MAX_REGLES];
    size_t n;
} Version;
typedef struct { unsigned valeurs[MAX_POINTS]; size_t n; } Axe;
typedef struct {
    Version version[2];
    Morpho *dico;
    Axe axes[3];
    bool difference[2];
    Temoin temoins[2];
    FILE *sortie;
} Comparaison;

static int lire_version(void *contexte, size_t voie)
{
    Version *v=&((Comparaison *)contexte)->version[voie];
    FILE *f=fopen(v->chemin,"rb");
    if (!f) return 5;
    int code=0;
    for (;;) {
        char ligne[LIGNE];
        size_t n=0;
        int c;
        while ((c=fgetc(f))!=EOF && c!='\n') {
            if (n==sizeof ligne) { code=2; break; }
            ligne[n++]=(char)c;
        }
        if (code || (!n && c==EOF)) break;
        if (c=='\n' && n && ligne[n-1]=='\r') --n;
        if (v->n==MAX_REGLES || !decouper_phrase(ligne,n,&v->phrases[v->n])) {
            code=2;
            break;
        }
        ++v->n;
    }
    if (ferror(f)) code=5;
    if (fclose(f)) code=5;
    return code ? code : (v->n ? 0 : 2);
}

static int lexique(void *contexte, size_t voie)
{
    (void)voie;
    Comparaison *c=contexte;
    const char *formes[2*MAX_REGLES*MOTS];
    size_t n=0;
    for (size_t j=0;j<2;++j)
        for (size_t k=0;k<c->version[j].n;++k) {
            Phrase *p=&c->version[j].phrases[k];
            for (size_t i=0;i<p->n;++i) formes[n++]=p->texte[i];
        }
    c->dico=vesum_load(RESSOURCE("build/dict_corp_vis.txt"),formes,n);
    return c->dico ? 0 : 5;
}

static int analyser(void *contexte, size_t voie)
{
    Comparaison *c=contexte;
    Version *v=&c->version[voie];
    for (size_t i=0;i<v->n;++i) {
        Lexique l;
        int code=classer(&v->phrases[i],c->dico,&l,false);
        if (!code) code=analyser_uk(&v->phrases[i],&l,&v->regles[i],false);
        if (code) return code;
        if (!bien_formee(&v->regles[i])) return 2;
    }
    return 0;
}

/* La vérité reste constante entre deux bornes successives.
   Pour une borne k, distinguer les valeurs avant k, k et après k. */
static void inserer(Axe *a, unsigned valeur)
{
    size_t i=0;
    while (i<a->n && a->valeurs[i]<valeur) ++i;
    if (i<a->n && a->valeurs[i]==valeur) return;
    for (size_t j=a->n;j>i;--j) a->valeurs[j]=a->valeurs[j-1];
    a->valeurs[i]=valeur;
    ++a->n;
}

static int partition(void *contexte, size_t voie)
{
    (void)voie;
    Comparaison *c=contexte;
    for (size_t i=0;i<3;++i) inserer(&c->axes[i],0);
    for (size_t j=0;j<2;++j)
        for (size_t k=0;k<c->version[j].n;++k) {
            const Regle *r=&c->version[j].regles[k];
            for (size_t i=0;i<=r->n;++i) {
                Fait f=i==r->n?r->alors:r->si[i];
                unsigned a=f.gauche.a, b=f.droite.a;
                if (f.gauche.somme || f.droite.somme || ((a<X)==(b<X))) return 3;
                Axe *axe=&c->axes[(a<X?b:a)-X];
                unsigned borne=a<X?a:b;
                inserer(axe,borne);
                inserer(axe,borne+1);
            }
        }
    return 0;
}

static bool admis(const Version *v, Temoin t)
{
    for (size_t i=0;i<v->n;++i) {
        const Regle *r=&v->regles[i];
        size_t j=0;
        while (j<r->n && satisfait_fait(r->si[j],t)) ++j;
        if (j==r->n && !satisfait_fait(r->alors,t)) return false;
    }
    return true;
}

static int rechercher(void *contexte, size_t voie)
{
    Comparaison *c=contexte;
    const Axe *a=c->axes;
    for (size_t i=0;i<a[0].n;++i)
        for (size_t j=0;j<a[1].n;++j)
            for (size_t k=0;k<a[2].n;++k) {
                Temoin t={{a[0].valeurs[i],a[1].valeurs[j],a[2].valeurs[k]}};
                if (admis(&c->version[voie],t) && !admis(&c->version[1-voie],t)) {
                    c->difference[voie]=true;
                    c->temoins[voie]=t;
                    return 0;
                }
            }
    return 0;
}

static void predicat(FILE *f, const Version *v, unsigned numero)
{
    fprintf(f,"def v%u (x y z : Nat) : Prop :=\n  ",numero);
    for (size_t i=0;i<v->n;++i) {
        const Regle *r=&v->regles[i];
        if (i) fputs(" ∧\n  ",f);
        fputc('(',f);
        for (size_t j=0;j<r->n;++j) {
            if (j) fputs(" ∧ ",f);
            ecrire_fait(f,r->si[j]);
        }
        if (r->n) fputs(" → ",f);
        ecrire_fait(f,r->alors);
        fputc(')',f);
    }
    fputs("\n\n",f);
}

static int certifier(void *contexte, size_t voie)
{
    (void)voie;
    Comparaison *c=contexte;
    FILE *f=c->sortie;
    fputs(ENTETE_LEAN "import Std\nnamespace Seuils\nset_option linter.unusedVariables false\n",f);
    predicat(f,&c->version[0],1);
    predicat(f,&c->version[1],2);
    for (unsigned i=0;i<2;++i) {
        unsigned a=i+1,b=2-i;
        if (!c->difference[i]) {
            fprintf(f,"theorem inclusion%u (x y z : Nat) : v%u x y z → v%u x y z := by\n"
                      "  unfold v1 v2\n  omega\n",a,a,b);
            continue;
        }
        unsigned *t=c->temoins[i].xyz;
        fprintf(f,"def ecart%u (x y z : Nat) := v%u x y z ∧ ¬ v%u x y z\n"
                  "theorem temoin%u : ecart%u %u %u %u := by\n"
                  "  unfold ecart%u v1 v2\n  decide +kernel\n",a,a,b,a,a,t[0],t[1],t[2],a);
        fprintf(f,"theorem minimum%u (x y z : Nat) (h : ecart%u x y z) :\n"
                  "    %u < x ∨ (%u = x ∧ (%u < y ∨ (%u = y ∧ %u ≤ z))) := by\n"
                  "  unfold ecart%u v1 v2 at h\n  omega\n"
                  "#eval IO.println \"v%u seule admet x = %u, y = %u, z = %u.\"\n",
                  a,a,t[0],t[0],t[1],t[1],t[2],a,a,t[0],t[1],t[2]);
    }
    if (!c->difference[0] && !c->difference[1])
        fputs("theorem accord (x y z : Nat) : v1 x y z ↔ v2 x y z :=\n"
              "  ⟨inclusion1 x y z, inclusion2 x y z⟩\n",f);
    static const char *const bilan[]={"Versions équivalentes.","v2 est un raffinement strict de v1.",
                                      "v1 est un raffinement strict de v2.","Versions incomparables."};
    fprintf(f,"#eval IO.println \"%s\"\nend Seuils\n",bilan[c->difference[0]+2*c->difference[1]]);
    return verifier(f);
}

static int publier_module(void *contexte, size_t voie)
{
    (void)voie;
    return publier(((Comparaison *)contexte)->sortie);
}

int comparer_seuils(const char *avant, const char *apres)
{
    static const Noeud graphe[]={
        {"Lecture de v1",0,lire_version,0}, {"Lecture de v2",0,lire_version,1},
        {"Dictionnaire commun",BIT(0)|BIT(1),lexique,0},
        {"Syntaxe de v1",BIT(2),analyser,0}, {"Syntaxe de v2",BIT(2),analyser,1},
        {"Seuils des trois axes",BIT(3)|BIT(4),partition,0},
        {"Différence de v1 vers v2",BIT(5),rechercher,0},
        {"Différence de v2 vers v1",BIT(5),rechercher,1},
        {"Preuve des deux sens",BIT(6)|BIT(7),certifier,0},
        {"Publication",BIT(8),publier_module,0}
    };
    if (!setlocale(LC_CTYPE,"C.UTF-8")) return 5;
    Comparaison *c=calloc(1,sizeof *c);
    if (!c) return 5;
    c->version[0].chemin=avant;
    c->version[1].chemin=apres;
    c->sortie=tmpfile();
    int code=c->sortie?executer(graphe,sizeof graphe/sizeof *graphe,c,0):5;
    if (code==2 || code==3) fputs("Chaque ligne doit comparer des variables à des seuils numériques.\n",stderr);
    if (c->sortie && fclose(c->sortie)) code=5;
    morpho_free(c->dico);
    free(c);
    return code;
}

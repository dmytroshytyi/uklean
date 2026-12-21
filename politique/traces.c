/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "modele.h"
#include "automate.h"
#include "dag.h"
#include "semantique.h"
#include "preuve.h"
#include <locale.h>
#include <stdlib.h>
#include <string.h>

static const unsigned char preuves[] = {
#include "traces.inc"
};

typedef struct {
    unsigned gauche, droite, distance, precedent, signal;
} Couple;

/* Une case par paire d’états. Chaque paire entre une seule fois dans la file. */
typedef struct {
    Couple file[ETATS*ETATS];
    bool vus[ETATS+1][ETATS+1];
    unsigned n, dernier, manque;
} Parcours;

typedef struct {
    const char *chemins[2];
    Consigne textes[2];
    Automate machines[2];
    Parcours parcours[2];
    FILE *sortie;
} Comparaison;

static int lire_version(void *ptr, size_t i)
{
    Comparaison *c=ptr;
    FILE *f=fopen(c->chemins[i],"rb");
    if (!f) return 5;
    char texte[LIGNE];
    size_t n=fread(texte,1,sizeof texte,f);
    bool erreur=ferror(f);
    if (fclose(f) || erreur) return 5;
    if (!n || n==sizeof texte || memchr(texte,0,n)) return 2;
    texte[n]=0;
    char *debut=texte;
    if (*debut=='#') {
        char *fin=strchr(texte,'\n');
        if (!fin) return 2;
        *fin=0;
        if (fin>texte && fin[-1]=='\r') fin[-1]=0;
        if (!entete_datee(texte)) return 2;
        debut=fin+1;
    }
    return lire_automate(debut,strlen(debut),&c->textes[i],&c->machines[i]);
}

static bool identique(const Automate *a, unsigned e, const Automate *b, unsigned f)
{
    return a->calcul[e]==b->calcul[f] && a->valeur[e]==b->valeur[f] &&
           !strcmp(a->evenements[e]->cle,b->evenements[f]->cle);
}

static int explorer(void *ptr, size_t i)
{
    Comparaison *c=ptr;
    const Automate *a=&c->machines[i], *b=&c->machines[1-i];
    Parcours *p=&c->parcours[i];
    p->file[p->n++]=(Couple){1,1,0,0,0};
    p->vus[1][1]=true;
    for (unsigned j=0;j<p->n;++j) {
        Couple q=p->file[j];
        for (unsigned k=0;k<a->nr;++k) {
            Transition t=a->regles[k];
            if (t.source!=q.gauche) continue;
            unsigned but=0;
            for (unsigned l=0;l<b->nr;++l) {
                Transition u=b->regles[l];
                if (u.source==q.droite && identique(a,t.evenement,b,u.evenement)) {
                    but=u.but;
                    break;
                }
            }
            if (!but) {
                p->dernier=j;
                p->manque=t.evenement;
                return 0;
            }
            if (!p->vus[t.but][but]) {
                p->vus[t.but][but]=true;
                p->file[p->n++]=(Couple){t.but,but,q.distance+1,j,t.evenement};
            }
        }
    }
    return 0;
}

/* Le lecteur limite les noms à des caractères sans échappement Lean. */
static void observation(FILE *f, const Automate *a, unsigned e)
{
    fprintf(f,"(\"%s\", ",a->evenements[e]->cle);
    if (a->calcul[e]) fprintf(f,"some (%d : Int))",a->valeur[e]);
    else fputs("none)",f);
}

static void direction(FILE *f, const Automate *a, const Parcours *p, unsigned i)
{
    unsigned j=3-i;
    unsigned n=p->manque ? p->file[p->dernier].distance+1 : 0;
    fprintf(f,"def relation%u : List Couple := [",i);
    for (unsigned k=0;k<p->n;++k) {
        Couple q=p->file[k];
        fprintf(f,"%s⟨%u,%u,%u⟩",k?",":"",q.gauche,q.droite,q.distance);
    }
    fprintf(f,"]\ntheorem controle%u : ferme v%u v%u relation%u %u = true := by decide +kernel\n",i,i,j,i,n);
    if (!n) {
        fprintf(f,"theorem sens%u : inclusion v%u v%u := fun xs =>\n"
                  "  certifier _ _ _ _ controle%u xs (Or.inl rfl)\n",i,i,j,i);
        return;
    }
    unsigned suite[ETATS*ETATS], position=p->dernier;
    suite[n-1]=p->manque;
    for (unsigned k=n-1;k>0;--k) {
        suite[k-1]=p->file[position].signal;
        position=p->file[position].precedent;
    }
    fprintf(f,"def temoin%u : List Observation := [",i);
    for (unsigned k=0;k<n;++k) {
        if (k) fputc(',',f);
        observation(f,a,suite[k]);
    }
    fprintf(f,"]\ntheorem ecart%u : distingue v%u v%u temoin%u := by unfold distingue; decide +kernel\n"
              "theorem sens%u : ¬ inclusion v%u v%u := echec _ _ _ ecart%u\n"
              "theorem minimal%u (xs : List Observation) (h : xs.length < temoin%u.length) :\n"
              "    accepte v%u 1 xs = true → accepte v%u 1 xs = true :=\n"
              "  certifier _ _ _ _ controle%u xs (Or.inr h)\n"
              "#eval IO.println s!\"Suite admise seulement par v%u. {repr temoin%u}\"\n",
            i,i,j,i,i,i,j,i,i,i,i,j,i,i,i);
}

static int ecrire(void *ptr, size_t voie)
{
    (void)voie;
    Comparaison *c=ptr;
    FILE *f=c->sortie;
    fwrite(preuves,1,sizeof preuves,f);
    fputs("\nopen Traces\n",f);
    for (unsigned i=0;i<2;++i) {
        const Automate *a=&c->machines[i];
        fprintf(f,"def v%u : Machine := [\n",i+1);
        for (unsigned k=0;k<a->nr;++k) {
            Transition t=a->regles[k];
            fprintf(f,"  ⟨%u, ",t.source);
            observation(f,a,t.evenement);
            fprintf(f,", %u⟩%s\n",t.but,k+1==a->nr?"":",");
        }
        fputs("]\n",f);
    }
    for (unsigned i=0;i<2;++i)
        direction(f,&c->machines[i],&c->parcours[i],i+1);
    bool x=c->parcours[0].manque, y=c->parcours[1].manque;
    if (!x && !y)
        fputs("theorem equivalence (xs : List Observation) : accepte v1 1 xs = true ↔ accepte v2 1 xs = true :=\n"
              "  ⟨sens1 xs, sens2 xs⟩\n#eval IO.println \"Automates équivalents.\"\n",f);
    else if (x && y)
        fputs("theorem incomparables : ¬ inclusion v1 v2 ∧ ¬ inclusion v2 v1 := ⟨sens1,sens2⟩\n"
              "#eval IO.println \"Automates incomparables.\"\n",f);
    else {
        unsigned i=x ? 2 : 1, j=3-i;
        fprintf(f,"theorem raffinementStrict : inclusion v%u v%u ∧ ¬ inclusion v%u v%u := ⟨sens%u,sens%u⟩\n"
                  "#eval IO.println \"v%u est un raffinement strict de v%u.\"\n",i,j,j,i,i,j,i,j);
    }
    return ferror(f) ? 5 : 0;
}

static int controler(void *ptr, size_t voie)
{
    (void)voie;
    return verifier(((Comparaison *)ptr)->sortie);
}

int comparer_automates(const char *v1, const char *v2)
{
    static const Noeud graphe[]={
        {"Lire la première machine",0,lire_version,0},
        {"Lire la seconde machine",0,lire_version,1},
        {"Vérifier le sens direct",BIT(0)|BIT(1),explorer,0},
        {"Vérifier le sens inverse",BIT(0)|BIT(1),explorer,1},
        {"Émettre les deux certificats",BIT(2)|BIT(3),ecrire,0},
        {"Contrôler avec Lean",BIT(4),controler,0}
    };
    if (!setlocale(LC_CTYPE,"C.UTF-8")) return 5;
    Comparaison *c=calloc(1,sizeof *c);
    if (!c) return 5;
    c->chemins[0]=v1;
    c->chemins[1]=v2;
    c->sortie=tmpfile();
    int code=c->sortie ? executer(graphe,sizeof graphe/sizeof *graphe,c,0) : 5;
    if (!code) code=publier(c->sortie);
    if (c->sortie && fclose(c->sortie)) code=5;
    free(c);
    if (code) fputs("Comparaison des automates interrompue.\n",stderr);
    return code;
}

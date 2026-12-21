/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "proposition_ir.h"
#include "registre_texte.h"
#include "preuve.h"
#include <inttypes.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>

enum { TAILLE_JSON = 131072 };
typedef struct {
    unsigned positions[IR_PHRASES];
    unsigned n;
} Coupures;

/* Une coupure remplace un espace ou une virgule entre deux propositions.
   La longueur et les positions restent celles du texte original. */
static bool position_trace(Coupures *c, const char **p)
{
    unsigned v=0;
    if (**p<'1' || **p>'9' || c->n==IR_PHRASES) return false;
    while (**p>='0' && **p<='9') {
        v=10*v+(unsigned)(*(*p)++-'0');
        if (v>=LIGNE) return false;
    }
    if (c->n && v<=c->positions[c->n-1]) return false;
    c->positions[c->n++]=v;
    return true;
}

static bool decouper_trace(const Coupures *c, char *s, size_t n)
{
    for (unsigned i=0;i<c->n;++i) {
        unsigned j=c->positions[i];
        if (j+1>=n || (s[j]!=' ' && s[j]!=',')) return false;
        if (s[j]==',' && s[j-1]>='0' && s[j-1]<='9' &&
            s[j+1]>='0' && s[j+1]<='9') return false;
        s[j]=';';
    }
    return true;
}

static void hex(FILE *f, const char *s, size_t n)
{
    fputc('"',f);
    for (size_t i=0;i<n;++i) fprintf(f,"%02x",(unsigned char)s[i]);
    fputc('"',f);
}

static void ancre_trace(FILE *f, unsigned i, AncreIR a)
{
    fprintf(f,"%s{\"debut\":%u,\"fin\":%u,",i?",":"",a.debut,a.fin);
}

/* Les seules chaînes libres sont des octets hexadécimaux. Les nombres
   rationnels sont transmis en chaînes pour préserver les entiers de 64 bits. */
static void ecrire_trace(FILE *f, const RecitIR *t, const Coupures *c, const char *source, size_t n)
{
    const RegistreIR *r=&t->graphe;
    fputs("{\"version\":1,\"coupures\":[",f);
    for (unsigned i=0;i<c->n;++i) fprintf(f,"%s%u",i?",":"",c->positions[i]);
    fputs("],\"source\":",f);
    hex(f,source,n);
    fputs(",\"noms\":[",f);
    for (unsigned i=1;i<=t->nb_noms;++i) {
        if (i!=1) fputc(',',f);
        hex(f,t->noms[i],strlen(t->noms[i]));
    }
    fputs("],\"etapes\":[",f);
    for (unsigned i=0;i<t->nb_etapes;++i) {
        const EtapeIR *e=&t->etapes[i];
        ancre_trace(f,i,e->ancre);
        fprintf(f,"\"action\":\"%s\",\"agent\":%u,\"autre\":%u,\"objet\":%u,"
                "\"valeur\":%u,\"facteur\":%u,\"resultat\":%u}",e->action,
                e->agent,e->autre,e->objet,e->valeur,e->facteur,e->resultat);
    }
    fputs("],\"calculs\":[",f);
    for (unsigned i=1;i<=r->n;++i) {
        const CalculIR *x=&r->noeuds[i];
        Dim d=x->q.dim;
        ancre_trace(f,i-1,x->ancre);
        fprintf(f,"\"op\":\"%c\",\"a\":%u,\"b\":%u,\"n\":\"%" PRId64
                "\",\"d\":\"%" PRId64 "\",\"dim\":[",x->op,x->a,x->b,
                x->q.valeur.n,x->q.valeur.d);
        for (unsigned j=0;j<AXES_IR;++j) fprintf(f,"%s%d",j?",":"",d.exposant[j]);
        fprintf(f,"],\"devise\":%u,\"objet\":%u}",d.devise,d.objet);
    }
    fputs("],\"etats\":[",f);
    for (unsigned i=1;i<=r->nb_etats;++i) {
        const EtatIR *e=&r->etats[i];
        ancre_trace(f,i-1,e->ancre);
        fprintf(f,"\"agent\":%u,\"objet\":%u,\"version\":%u,\"valeur\":%u}",
                e->agent,e->objet,e->version,e->valeur);
    }
    fputs("],\"relations\":[",f);
    for (unsigned i=0;i<r->nb_relations;++i) {
        const RelationIR *u=&r->relations[i];
        ancre_trace(f,i,r->noeuds[u->x].ancre);
        fprintf(f,"\"a\":%u,\"b\":%u,\"c\":%u,\"d\":%u,\"x\":%u}",
                u->a,u->b,u->c,u->d,u->x);
    }
    fprintf(f,"],\"cible\":%u}\n",t->cible);
}

static const char *blancs_trace(const char *p)
{
    return p+strspn(p," \t\r\n");
}

/* Profil JSON canonique. Seul l'espace entre deux jetons est libre.
   Le contrôle porte aussi sur les champs répétés et sur la fin du fichier. */
static bool conforme_trace(const char *p, const char *modele)
{
    while (*(modele=blancs_trace(modele))) {
        p=blancs_trace(p);
        size_t n=1;
        if (*modele=='"') n=2+strcspn(modele+1,"\"");
        else if (*modele=='-' || (*modele>='0' && *modele<='9'))
            n=strspn(modele,"-0123456789");
        if (strncmp(p,modele,n)) return false;
        p+=n;
        modele+=n;
    }
    return !*blancs_trace(p);
}

static bool lire_trace(const char *chemin, char *json, Coupures *c)
{
    FILE *f=fopen(chemin,"rb");
    if (!f) return false;
    size_t n=fread(json,1,TAILLE_JSON,f);
    bool ok=!ferror(f) && n<TAILLE_JSON && !memchr(json,0,n);
    if (fclose(f) || !ok) return false;
    json[n]=0;
    const char *p=json;
    const char *prefixe[]={"{","\"version\"",":","1",",","\"coupures\"",":","["};
    for (size_t i=0;i<sizeof prefixe/sizeof *prefixe;++i) {
        p=blancs_trace(p);
        size_t k=strlen(prefixe[i]);
        if (strncmp(p,prefixe[i],k)) return false;
        p+=k;
    }
    if (*blancs_trace(p)==']') return true;
    do {
        p=blancs_trace(p);
        if (!position_trace(c,&p)) return false;
        p=blancs_trace(p);
        if (*p==']') return true;
    } while (*p++==',');
    return false;
}

static int certifier_trace(const RecitIR *t)
{
    FILE *f=tmpfile();
    if (!f) return 5;
    FILE *journal=tmpfile();
    int code=5;
    if (journal && ir_preuve(f,&t->graphe,t->cible)) code=verifier_vers(f,journal);
    if (journal && fclose(journal)) code=5;
    if (!code) code=publier(f);
    if (fclose(f)) return 5;
    return code;
}

static int traiter_trace(RecitIR *t, const char *chemin, char *json, int argc, char **argv)
{
    char source[LIGNE], texte[LIGNE];
    size_t n=fread(source,1,sizeof source,stdin);
    if (ferror(stdin)) return 5;
    if (!n || n==sizeof source || memchr(source,0,n)) return 2;
    Coupures c={0};
    if (chemin && !lire_trace(chemin,json,&c)) return 2;
    for (int i=0;i<argc;++i) {
        const char *p=argv[i];
        if (!position_trace(&c,&p) || *p) return 2;
    }
    memcpy(texte,source,n);
    if (!decouper_trace(&c,texte,n) || !ir_lecture(t,texte,n)) return 2;
    char *modele=NULL;
    size_t longueur=0;
    FILE *f=open_memstream(&modele,&longueur);
    if (!f) return 5;
    ecrire_trace(f,t,&c,source,n);
    int code=5;
    bool ok=!ferror(f);
    if (!fclose(f) && ok && longueur<TAILLE_JSON) {
        if (chemin) code=conforme_trace(json,modele)?certifier_trace(t):2;
        else if (fwrite(modele,1,longueur,stdout)==longueur && !fflush(stdout)) code=0;
    }
    free(modele);
    return code;
}

int proposition_ir(const char *fichier, int argc, char **argv)
{
    if (!setlocale(LC_CTYPE,"C.UTF-8")) return 5;
    RecitIR *t=calloc(1,sizeof *t);
    char *json=fichier?malloc(TAILLE_JSON):NULL;
    int code=t && (!fichier || json)?traiter_trace(t,fichier,json,argc,argv):5;
    free(t);
    free(json);
    if (code) fputs("Proposition de registre refusée.\n",stderr);
    return code;
}

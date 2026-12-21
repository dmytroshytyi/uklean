/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ferme.h"
#include "preuve.h"
#include "registre_texte.h"
#include <locale.h>
#include <stdlib.h>
#include <string.h>

static const unsigned char modele[] = {
#include "ferme.inc"
};

typedef struct {
    const char *nom, *genitif, *instrumental, *constructeur;
    bool bipede;
} Espece;

static const Espece especes[]={
    {"кури","курей","курми","poule",true},
    {"гуси","гусей","гусьми","oie",true},
    {"качки","качок","качками","cane",true},
    {"корови","корів","коровами","vache",false},
    {"кролі","кролів","кролями","lapin",false},
    {"кози","кіз","козами","chevre",false}
};

typedef struct {
    char nom[64];
    const Espece *a, *b, *cible;
    unsigned total, pattes, rapport, x, y;
    bool reprise;
} Probleme;

static unsigned quantite(RecitIR *t)
{
    const char *s=ir_mot(t);
    if (!*s || *s=='0' || strlen(s)>6 || strspn(s,"0123456789")!=strlen(s)) return 0;
    ++t->i;
    return (unsigned)strtoul(s,NULL,10);
}

static const Espece *espece(RecitIR *t)
{
    for (size_t i=0;i<sizeof especes/sizeof *especes;++i)
        if (ir_prendre(t,especes[i].nom)) return &especes[i];
    return NULL;
}

static bool lire_ferme(RecitIR *t, const char *texte, Probleme *p)
{
    if (!ir_tokeniser(t,texte,strlen(texte))) return false;
    if (ir_prendre(t,"фермер")) {
        if (t->i==t->n || !t->mots[t->i].majuscule) return false;
        AncreIR a=t->mots[t->i++].ancre;
        if (a.fin-a.debut>=64 || !ir_prendre(t,"має")) return false;
        memcpy(p->nom,texte+a.debut,a.fin-a.debut);
    } else if (!ir_prendre(t,"на") || !ir_prendre(t,"фермі") || !ir_prendre(t,"є")) return false;
    p->total=quantite(t);
    if (!p->total || !ir_prendre(t,"тварин")) return false;
    if (*p->nom && (!ir_prendre(t,"на") || !ir_prendre(t,"своїй") || !ir_prendre(t,"фермі"))) return false;
    if (!ir_prendre(t,",") || !ir_prendre(t,"всі")) return false;
    p->reprise=ir_prendre(t,"вони");
    if (!ir_prendre(t,"або") || !(p->a=espece(t)) || !ir_prendre(t,",") ||
        !ir_prendre(t,"або") || !(p->b=espece(t)) || p->a->bipede==p->b->bipede ||
        !ir_prendre(t,".")) return false;
    if (ir_prendre(t,"вони")) {
        if (!ir_prendre(t,"мають") || !ir_prendre(t,"у") || !ir_prendre(t,"цілому")) return false;
        p->pattes=quantite(t);
        if (!ir_prendre(t,"ніг") || !ir_prendre(t,".") || !ir_prendre(t,"скільки") ||
            !ir_prendre(t,"з") || !ir_prendre(t,"цих") || !ir_prendre(t,"тварин") ||
            !ir_prendre(t,"є")) return false;
        if (ir_prendre(t,p->a->instrumental)) p->cible=p->a;
        else if (ir_prendre(t,p->b->instrumental)) p->cible=p->b;
        else return false;
        if (p->pattes%2 || p->pattes<2*p->total || p->pattes>4*p->total) return false;
        p->y=p->pattes/2-p->total;
        p->x=p->total-p->y;
    } else {
        if (!*p->nom || !ir_prendre(t,"у") || !ir_prendre(t,"нього")) return false;
        if (ir_prendre(t,"вдвічі")) p->rapport=2;
        else if (ir_prendre(t,"втричі")) p->rapport=3;
        else return false;
        if (!ir_prendre(t,"більше")) return false;
        if (ir_prendre(t,p->a->genitif)) p->cible=p->a;
        else if (ir_prendre(t,p->b->genitif)) p->cible=p->b;
        else return false;
        const Espece *autre=p->cible==p->a?p->b:p->a;
        if (!ir_prendre(t,",") || !ir_prendre(t,"ніж") || !ir_prendre(t,autre->genitif) ||
            !ir_prendre(t,".") || !ir_prendre(t,"скільки") || !ir_prendre(t,"ніг") ||
            !ir_prendre(t,"у") || !ir_prendre(t,"тварин") || !ir_prendre(t,"разом")) return false;
        if (p->total%(1+p->rapport)) return false;
        unsigned part=p->total/(1+p->rapport);
        p->x=p->cible->bipede?p->total-part:part;
        p->y=p->total-p->x;
    }
    return ir_prendre(t,"?") && t->i==t->n;
}

static void octets(FILE *f, const char *nom, const char *texte)
{
    fprintf(f,"def %s : List UInt8 := [",nom);
    for (size_t i=0;texte[i];++i) fprintf(f,"%s%u",i?",":"",(unsigned char)texte[i]);
    fputs("]\n",f);
}

/* Aucun texte externe ne devient une instruction. Les deux chaînes et
   le nom propre entrent sous forme de listes d'octets. */
static int emettre(FILE *f, const char *texte, const char *candidat, const Probleme *p)
{
    fwrite(modele,1,sizeof modele,f);
    octets(f,"original",texte);
    octets(f,"candidat",candidat);
    octets(f,"nom",p->nom);
    fprintf(f,"def probleme : Ferme.Probleme := ⟨String.fromUTF8! ⟨nom.toArray⟩, %s, .%s, .%s, %u, ",
            p->reprise?"true":"false",p->a->constructeur,p->b->constructeur,p->total);
    if (p->rapport) fprintf(f,".%s %s⟩\n",p->rapport==2?"double":"triple",p->a==p->cible?"true":"false");
    else fprintf(f,".pattes %u .%s⟩\n",p->pattes,p->cible->constructeur);
    fprintf(f,"theorem lecture : Ferme.verifier original candidat probleme = true := by decide +kernel\n"
              "theorem effectifs : Ferme.modele probleme %u %u := by\n"
              "  exact ⟨rfl, rfl⟩\n"
              "def reponse := Ferme.resultat probleme %u %u\n"
              "theorem resultat : reponse = %u := by decide +kernel\n"
              "theorem reponseUnique (n : Nat) :\n"
              "    (∃ x y, Ferme.modele probleme x y ∧ Ferme.resultat probleme x y = n) ↔ n = reponse :=\n"
              "  (Ferme.certifier _ _ _ lecture _ _ effectifs).2.2 n\n#eval reponse\n",
            p->x,p->y,p->x,p->y,p->rapport?2*p->x+4*p->y:(p->cible->bipede?p->x:p->y));
    return ferror(f)?5:0;
}

static int analyser(const char *texte, Probleme *p)
{
    RecitIR *t=calloc(1,sizeof *t);
    if (!t) return 5;
    bool ok=lire_ferme(t,texte,p);
    free(t);
    return ok?0:2;
}

static int consigne(const Probleme *p, char candidat[LIGNE])
{
    const Espece *autre=p->cible==p->a?p->b:p->a;
    int n=p->rapport ?
        snprintf(candidat,LIGNE,"%s + %s = %u. %s = %u * %s. Знайди кількість ніг.",
                 p->a->nom,p->b->nom,p->total,p->cible->nom,p->rapport,autre->nom) :
        snprintf(candidat,LIGNE,"%s + %s = %u. Ніг = %u. Знайди кількість %s.",
                 p->a->nom,p->b->nom,p->total,p->pattes,p->cible->genitif);
    return n<0 || n>=LIGNE?5:0;
}

/* Le navigateur génère le module avant de pouvoir lancer Lean. Refuser
   dès la lecture ce que Ferme.source ne saurait restituer octet par octet. */
static bool identique(const char *texte, const Probleme *p)
{
    char debut[LIGNE], fin[LIGNE], source[LIGNE];
    const Espece *autre=p->cible==p->a?p->b:p->a;
    int n=*p->nom ?
        snprintf(debut,LIGNE,"Фермер %s має %u тварин на своїй фермі",p->nom,p->total) :
        snprintf(debut,LIGNE,"На фермі є %u тварин",p->total);
    if (n<0 || n>=LIGNE) return false;
    n=p->rapport ?
        snprintf(fin,LIGNE,"У нього %s більше %s, ніж %s. Скільки ніг у тварин разом?",
                 p->rapport==2?"вдвічі":"втричі",p->cible->genitif,autre->genitif) :
        snprintf(fin,LIGNE,"Вони мають у цілому %u ніг. Скільки з цих тварин є %s?",
                 p->pattes,p->cible->instrumental);
    if (n<0 || n>=LIGNE) return false;
    n=snprintf(source,LIGNE,"%s, всі%s або %s, або %s. %s",
               debut,p->reprise?" вони":"",p->a->nom,p->b->nom,fin);
    return n>=0 && n<LIGNE && !strcmp(texte,source);
}

/* Le marqueur ne transporte aucune valeur. La génération relit la
   question, y compris lorsque le marqueur vient d'un client externe. */
int ferme_autonome(const char *texte, size_t taille, Ligne *formule, FILE *sortie)
{
    static const char fermier[]="Фермер ", lieu[]="На фермі є ";
    if (!texte || !taille || taille>=LIGNE ||
        ((taille<sizeof fermier-1 || memcmp(texte,fermier,sizeof fermier-1)) &&
         (taille<sizeof lieu-1 || memcmp(texte,lieu,sizeof lieu-1)))) return 2;
    if (memchr(texte,0,taille)) return 2;
    if (texte[taille-1]=='\n' && --taille && texte[taille-1]=='\r') --taille;
    char original[LIGNE], candidat[LIGNE];
    memcpy(original,texte,taille);
    original[taille]=0;
    Probleme p={0};
    int code=analyser(original,&p);
    if (code) return code;
    if (!identique(original,&p)) return 2;
    if (formule) strcpy(formule->texte,"?ferme");
    if (!sortie) return 0;
    code=consigne(&p,candidat);
    return code?code:emettre(sortie,original,candidat,&p);
}

#ifndef __wasm__
static int ligne(FILE *f, char *texte)
{
    size_t n=fread(texte,1,LIGNE,f);
    if (ferror(f)) return 5;
    if (!n || n>=LIGNE || memchr(texte,0,n)) return 2;
    if (texte[n-1]=='\n' && --n && texte[n-1]=='\r') --n;
    texte[n]=0;
    return n && !strpbrk(texte,"\r\n")?0:2;
}

int ferme_cli(int argc, char **argv)
{
    bool proposer=argc==1 && !strcmp(argv[0],"proposer");
    bool externe=argc==2 && !strcmp(argv[0],"verifier");
    if (!proposer && !externe && (argc!=1 || strcmp(argv[0],"auto"))) return 2;
    if (!setlocale(LC_CTYPE,"C.UTF-8")) return 5;
    char texte[LIGNE], candidat[LIGNE];
    int code=ligne(stdin,texte);
    if (code) return code;
    Probleme p={0};
    code=analyser(texte,&p);
    if (code) return code;
    if (externe) {
        FILE *f=fopen(argv[1],"rb");
        if (!f) return 5;
        code=ligne(f,candidat);
        if (fclose(f)) return 5;
        if (code) return code;
    } else {
        code=consigne(&p,candidat);
        if (code) return code;
        if (proposer) return puts(candidat)<0 || fflush(stdout)?5:0;
    }
    FILE *f=tmpfile();
    if (!f) return 5;
    code=emettre(f,texte,candidat,&p);
    if (!code) code=verifier(f);
    if (!code) code=publier(f);
    return fclose(f)?5:code;
}
#endif

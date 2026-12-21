/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "don.h"
#include "ir_comparer.h"
#include "noms.h"
#include "numeraux.h"
#include "prose.h"
#include "texte.h"
#include <string.h>

typedef struct { const char *forme, *nom; } Flexion;
static const Flexion datifs[] = {
#include "datifs.inc"
};
static const Flexion genitifs[] = {
#include "genitifs.inc"
};

/* Le filtre du navigateur délimite le même fragment que Don.lire.
   Aucun mot libre ne peut être écarté entre deux groupes. */
static bool contient(const char *s, const char *liste)
{
    while (*liste) {
        size_t n=strcspn(liste," ");
        if (!strncmp(s,liste,n) && !s[n]) return true;
        liste+=n+(liste[n]!=0);
    }
    return false;
}

static bool lecture(const char *s, char cas, const char *attendu)
{
    char lemme[64];
    return nom_vesum(s,cas,lemme) && !strcmp(lemme,attendu);
}

static bool stock(const DonPropose *d)
{
    const char *const *m=d->mots;
    int fin=d->debut-1;
    if (fin<4 || strcmp(m[fin],".")) return false;
    int i=2;
    if (contient(m[0],"у в")) {
        bool connu=lecture(m[1],'p',d->titulaire);
        for (size_t k=0;k<sizeof genitifs/sizeof *genitifs;++k)
            if (!strcmp(m[1],genitifs[k].forme) && !strcmp(d->titulaire,genitifs[k].nom))
                connu=true;
        if (!connu) return false;
        if (contient(m[i],"було є була був були")) ++i;
    } else if (!lecture(m[0],'n',d->titulaire) || !contient(m[1],"має мав мала")) return false;
    unsigned valeur;
    int n=(int)lire_numeral(m+i,(unsigned)(fin-i),&valeur);
    return n && i+n==fin-1 && valeur==(unsigned)d->initial &&
           lecture(m[fin-1],accord_nombre(valeur),d->objet);
}

static bool question(const DonPropose *d)
{
    const char *const *m=d->mots;
    int i=d->fin+1;
    if (i+4>d->n || strcmp(m[i-1],".") || strcmp(m[i],"скільки") ||
        !lecture(m[i+1],'m',d->objet)) return false;
    i+=2;
    if (contient(m[i],"тепер зараз")) ++i;
    if (i+2==d->n && !strcmp(m[i],"має")) return lecture(m[i+1],'n',d->cible);
    if (i+3==d->n && contient(m[i],"залишилось залишилося")) ++i;
    return i+2==d->n && contient(m[i],"у в") && lecture(m[i+1],'p',d->cible);
}

static bool verbe(const char *s, char genre)
{
    if (contient(s,"дає віддає передає дарує")) return true;
    if (genre=='f' || genre=='b')
        if (contient(s,"дала давала віддала віддавала передала передавала подарувала дарувала переслала"))
            return true;
    return (genre=='m' || genre=='b') &&
        contient(s,"дав давав віддав віддавав передав передавав подарував дарував переслав");
}

static bool mouvement(const DonPropose *d)
{
    const char *const *m=d->mots;
    bool sujet=false, cible=false, action=false, lot=false;
    for (int i=d->debut;i<d->fin;++i) {
        unsigned valeur;
        int n=(int)lire_numeral(m+i,(unsigned)(d->fin-i),&valeur);
        if (n) {
            i+=n;
            if (lot || i>=d->fin || valeur!=(unsigned)d->quantite ||
                !lecture(m[i],accord_nombre(valeur),d->objet)) return false;
            lot=true;
        } else if (!action && verbe(m[i],ir_genre(d->donneur))) action=true;
        else if (!sujet && lecture(m[i],'n',d->donneur)) sujet=true;
        else if (!cible && !strcmp(m[i],d->datif)) cible=true;
        else return false;
    }
    return sujet && cible && action && lot &&
        !(nom_vesum(d->datif,'n',NULL) && destinataire(d->donneur));
}

/* L'extrait lexical dépend uniquement des formes du texte. Il n'utilise
   ni le résultat du journal, ni l'ordre des rôles proposé par le C. */
static void entree(FILE *f, const char *cas, const char *forme, const char *lemme, const char **sep)
{
    fprintf(f,"%s(.%s, \"%s\", \"%s\")",*sep,cas,forme,lemme);
    *sep=",\n  ";
}

static void lexique(FILE *f, const char *const *mots, int n)
{
    static const struct { char code; const char *cas; } cas[]={
        {'n',"nominatif"}, {'p',"genitif"}, {'s',"un"}, {'f',"deux"}, {'m',"cinq"}
    };
    const char *sep="";
    fputs("\ndef lexique : Don.Lexique := [\n  ",f);
    for (int i=0;i<n;++i) {
        const char *s=mots[i];
        int j=0;
        while (j<i && strcmp(s,mots[j])) ++j;
        if (j<i) continue;
        char nom[64];
        for (size_t k=0;k<sizeof cas/sizeof *cas;++k) {
            if (!nom_vesum(s,cas[k].code,nom)) continue;
            entree(f,cas[k].cas,s,nom,&sep);
            if (cas[k].code=='n') {
                char genre=ir_genre(nom);
                if (genre=='f' || genre=='b') entree(f,"feminin",s,nom,&sep);
                if (genre=='m' || genre=='b') entree(f,"masculin",s,nom,&sep);
            }
        }
        if (!nom_vesum(s,'p',NULL))
            for (size_t k=0;k<sizeof genitifs/sizeof *genitifs;++k)
                if (!strcmp(s,genitifs[k].forme)) entree(f,"genitif",s,genitifs[k].nom,&sep);
        const char *unique=destinataire(s);
        if (unique) entree(f,"datif",s,unique,&sep);
        else for (size_t k=0;k<sizeof datifs/sizeof *datifs;++k)
            if (!strcmp(s,datifs[k].forme)) entree(f,"datif",s,datifs[k].nom,&sep);
    }
    fputs("]\n",f);
}

/* Le marqueur est réservé aux analyses complètes. En mode autonome,
   la page prépare un module que l'utilisateur peut vérifier dans Lean. */
int proposer_don(const DonPropose *d, const char *texte, size_t taille, FILE *f)
{
    static const unsigned char modele[] = {
#include "don.inc"
    };
    if (!stock(d) || !mouvement(d) || !question(d)) return 3;
    if (!f) return 0;
    if (fwrite(modele,1,sizeof modele,f)!=sizeof modele) return 5;
    fputs("\nnamespace Transfert\ndef original : String := ",f);
    if (taille && texte[taille-1]=='\n' && --taille && texte[taille-1]=='\r') --taille;
    if (!citer_texte(f,texte,taille)) return 3;
    lexique(f,d->mots,d->n);
    fputs("\ndef mots : List String := [",f);
    for (int i=d->debut;i<d->fin;++i)
        fprintf(f,"%s\"%s\"",i==d->debut?"":", ",d->mots[i]);
    fputs("]\n",f);
    if (d->alternatives) {
        fputs("def candidats : List String := [",f);
        const char *sep="";
        for (size_t i=0;i<sizeof datifs/sizeof *datifs;++i)
            if (!strcmp(d->datif,datifs[i].forme)) {
                fprintf(f,"%s\"%s\"",sep,datifs[i].nom);
                sep=", ";
            }
        fputs("]\n",f);
    }
    fprintf(f,"def datif : String × String := (\"%s\", \"%s\")\n"
              "def titulaire := \"%s\"\n"
              "def passage : Don.Passage := ⟨\"%s\", \"%s\", \"%s\", %d⟩\n"
              "def cible := \"%s\"\n"
              "def ukrainien : Nat := %d %c %d\n"
              "def certificat : Don.Lecture := ⟨mots, titulaire, %d, datif, passage, cible, %s⟩\n\n"
              "theorem lecture : Don.verifier original lexique certificat = some ukrainien := by decide +kernel\n",
            d->datif,d->beneficiaire,d->titulaire,d->donneur,d->beneficiaire,d->objet,d->quantite,
            d->cible,d->initial,d->signe,d->quantite,d->initial,d->alternatives?"candidats":"[]");
    if (d->alternatives)
        fputs("theorem alternatives : candidats ≠ [] ∧\n"
              "    (candidats.all fun nom => Don.solde { passage with destinataire := nom }\n"
              "      cible passage.objet certificat.initial == some ukrainien) = true := by decide +kernel\n",f);
    fprintf(f,"theorem resultat : ukrainien = %d := by decide +kernel\n"
              "theorem reponse : (Don.lire original lexique).bind Don.evaluer = some %d :=\n"
              "  (Don.certifier (lecture.trans (congrArg some resultat))).2\n"
              "#eval match Don.verifier original lexique certificat with\n"
              "  | some n => if n = ukrainien then IO.println n else IO.println \"Refus\"\n"
              "  | none => IO.println \"Refus\"\nend Transfert\n",d->resultat,d->resultat);
    return ferror(f)?5:0;
}

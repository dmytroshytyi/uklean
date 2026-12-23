/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "memoire_methodes.h"
#include "preuve.h"
#include <inttypes.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>

static bool empreinte_preuve(FILE *f, char hex[65])
{
    if (fseek(f,0,SEEK_END)) return false;
    long n=ftell(f);
    if (n<=0 || n>524288 || fseek(f,0,SEEK_SET)) return false;
    char *s=malloc((size_t)n);
    if (!s) return false;
    bool ok=fread(s,1,(size_t)n,f)==(size_t)n && empreinte_methode(s,(size_t)n,hex);
    free(s);
    return ok;
}

static void expliquer(const ProgrammePareto *p, const Strategie *s)
{
    for (unsigned j=0;j<s->n;++j) {
        EtapeRecherche e=s->etapes[j];
        const char *nom=e.op=='Z'?"zéro de la sécante":e.op=='V'?"sommet de la parabole":
                        e.op=='B'?"borne basse":e.op=='H'?"borne haute":"milieu";
        fprintf(stderr,"%u. %s par %s",j+1,p->axes[e.axe].nom,nom);
        if (e.noeud) fprintf(stderr," du nœud %u",e.noeud);
        fputs(".\n",stderr);
    }
}

static int resoudre(ProblemeContinu *pb, const char *dossier, bool seul, bool exact, bool zero,
                    Methode *m, FILE *preuve)
{
    Bibliotheque b;
    char cle[65];
    if (!cle_probleme(&pb->p,cle) || !lire_methodes(dossier,cle,&b)) {
        fputs("Mémoire inaccessible ou altérée. Utiliser un dossier privé.\n",stderr);
        return 5;
    }
    VariationAutomatique v={0};
    bool borne=variation_automatique(pb,&v);
    CertificatVariation certificat={preuve_variation,v.lipschitz};
    const CertificatVariation *option=borne?&certificat:NULL;
    Optimum r={0};
    unsigned i=0;
    for (;i<b.n;++i) {
        m->strategie=b.methodes[i].strategie;
        if (chercher_strategie(pb,&m->strategie,true,&r,&m->essais)) break;
    }
    bool transfert=i<b.n;
    if (!transfert) {
        if (seul) {
            fputs("Aucune procédure applicable en mémoire.\n",stderr);
            return 3;
        }
        m->strategie=(Strategie){0};
    }
    bool trouve=transfert || chercher_strategie(pb,&m->strategie,false,&r,&m->essais);
    if (zero && (!trouve || r.optimum.bas.n || r.optimum.haut.n)) {
        fputs("Aucun résidu nul établi.\n",stderr);
        return 3;
    }
    int code;
    if (trouve) {
        Coupe feuille={0};
        code=prouver_optimum(preuve,&pb->p,&r,&feuille,option);
    } else {
        if (exact) {
            fputs("Pas de témoin exact établi par la recherche.\n",stderr);
            return 3;
        }
        code=subdiviser_avec_preuve(preuve,&pb->p,option);
    }
    if (code) return code;
    if (trouve) {
        const char *ordre=pb->p.sens[0]=='+'?"objectif.valeur x ≤ objectif.valeur (coord choix)":
                                             "objectif.valeur (coord choix) ≤ objectif.valeur x";
        fprintf(preuve,"namespace Continu\n"
                "theorem optimumExact (x : Position) (hx : Dans x (boite domaine)) :\n"
                "    %s := by rw [atteint]; exact optimalite x hx\n",ordre);
        if (zero) fputs("theorem residuNul : objectif.valeur (coord choix) = 0 := by decide +kernel\n",preuve);
        fputs("end Continu\n",preuve);
    }
    /* La mémoire propose un ordre d'opérations. Seul le module reconstruit
       sur le nouveau texte passe devant le noyau, même en mode de lecture. */
    code=verifier(preuve);
    if (code) return code;
    if (borne) fprintf(stderr,"Majoration de Lipschitz vérifiée %" PRId64 "/%" PRId64 ".\n",
                       v.lipschitz.n,v.lipschitz.d);
    if (trouve) {
        if (!seul && (!empreinte_preuve(preuve,m->preuve) || !apprendre_methode(dossier,cle,m))) {
            fputs("Enregistrement de la procédure impossible.\n",stderr);
            return 5;
        }
        fprintf(stderr,"Procédure %s. Origine %s. Essais %u. Clé %s.\n",
                transfert?"réutilisée":"apprise",transfert?b.methodes[i].origine:m->origine,
                m->essais,cle);
        expliquer(&pb->p,&m->strategie);
    } else fputs("Subdivision vérifiée. Aucune procédure exacte enregistrée.\n",stderr);
    return publier(preuve);
}

int apprendre_cli(int argc, char **argv)
{
    const char *dossier=NULL,*source=NULL;
    bool seul=false,exact=false,zero=false;
    for (int i=0;i<argc;++i) {
        if (!strcmp(argv[i],"--memoire") && !dossier && i+1<argc) dossier=argv[++i];
        else if (!strcmp(argv[i],"--source") && !source && i+1<argc) source=argv[++i];
        else if (!strcmp(argv[i],"--rejouer") && !seul) seul=true;
        else if (!strcmp(argv[i],"--zero") && !zero) zero=true;
        else if (!strcmp(argv[i],"--exact") && !exact) exact=true;
        else return 2;
    }
    if (!source) source="local";
    const char alphabet[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz._:/-";
    if (!dossier || !*dossier || !*source || strlen(source)>MAX_SOURCE ||
        strspn(source,alphabet)!=strlen(source)) return 2;
    if (!setlocale(LC_CTYPE,"C.UTF-8")) return 5;
    char texte[LIGNE];
    size_t n=fread(texte,1,sizeof texte,stdin);
    if (ferror(stdin)) return 5;
    if (!n || n==sizeof texte || memchr(texte,0,n)) return 2;
    ProblemeContinu *pb=calloc(1,sizeof *pb);
    FILE *preuve=tmpfile();
    Methode m={.succes=1};
    strcpy(m.origine,source);
    int code=5;
    if (pb && preuve && empreinte_methode(texte,n,m.probleme)) {
        if (preparer_probleme(texte,n,pb)!=CONTINU_OK) {
            fputs("Un objectif continu explicite et un domaine fermé sont requis.\n",stderr);
            code=3;
        } else code=resoudre(pb,dossier,seul,exact,zero,&m,preuve);
    }
    free(pb);
    if (preuve && fclose(preuve)) code=5;
    return code;
}

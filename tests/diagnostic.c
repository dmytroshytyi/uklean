/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "registre_texte.h"
#include "noms.h"
#include <locale.h>
#include <stdlib.h>
#include <string.h>

/* Une ligne contient uniquement la question. Exécuter chaque lecteur
   séparément pour distinguer sa limite de la décision de l'atelier. */
static int examiner(const char *texte, size_t n)
{
    RecitIR *t=calloc(1,sizeof *t);
    if (!t) return 5;
    Ligne f={0};
    const char *etape;
    int scolaire=ecole(texte,n,&f);
    int prose=examiner_prose(texte,n,&f,&etape);
    int mesures=grandeurs(texte,n,&f);
    bool ok=ir_lecture(t,texte,n);
    if (scolaire==5 || prose==5 || mesures==5) {
        free(t);
        return 5;
    }
    size_t pos=t->i<t->n?t->mots[t->i].ancre.debut:n;
    const char *arret=ok?"lu":t->graphe.erreur?"contrainte":
                      t->i==t->n?"fin":t->i==t->fin?"limite de proposition":
                      t->nb_etapes && t->etapes[t->nb_etapes-1].resultat?"suite":"première proposition";
    int code=printf("%d\t%d\t%s\t%d\t%u\t%s\t%zu\n",scolaire,prose,
                    prose?etape:"lu",mesures,t->nb_etapes,arret,pos)<0?5:0;
    free(t);
    return code;
}

int main(void)
{
    if (!setlocale(LC_CTYPE,"C.UTF-8") || !lexique_texte()) return 5;
    char *ligne=NULL;
    size_t taille=0;
    ssize_t n;
    int code=0;
    while ((n=getline(&ligne,&taille,stdin))>=0) {
        if (n && ligne[n-1]=='\n') ligne[--n]=0;
        if (n && ligne[n-1]=='\r') ligne[--n]=0;
        if (!n || n>=LIGNE || memchr(ligne,0,n)) { code=2; break; }
        code=examiner(ligne,(size_t)n);
        if (code) break;
    }
    if (!code && (!feof(stdin) || ferror(stdin) || fflush(stdout))) code=5;
    free(ligne);
    return code;
}

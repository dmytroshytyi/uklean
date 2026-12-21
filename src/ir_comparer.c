/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_comparer.h"
#include <string.h>

char ir_genre(const char *lemme)
{
    static const struct { const char *nom; char genre; } noms[]={
#include "genres.inc"
    };
    size_t debut=0, fin=sizeof noms/sizeof *noms;
    while (debut<fin) {
        size_t i=debut+(fin-debut)/2;
        int ordre=strcmp(lemme,noms[i].nom);
        if (!ordre) return noms[i].genre;
        if (ordre<0) fin=i;
        else debut=i+1;
    }
    return 0;
}

/* Deux référents compatibles au même rang imposent une clarification.
   Deux occurrences du même référent ne créent pas d'ambiguïté. */
unsigned ir_pronom(const MentionIR *mentions, unsigned n, const char *forme)
{
    const char *genres=!strcmp(forme,"він")?"m":!strcmp(forme,"воно")?"n":
        !strcmp(forme,"його")?"mn":!strcmp(forme,"вона") || !strcmp(forme,"її")?"f":
        !strcmp(forme,"вони") || !strcmp(forme,"їх")?"p":"";
    unsigned candidat=0;
    RangIR rang=INDIRECT_IR;
    bool ambigu=false;
    for (unsigned i=0;i<n;++i) {
        MentionIR m=mentions[i];
        char genre=m.pluriel?'p':m.genre;
        bool compatible=genre=='b'?strpbrk(genres,"mf")!=NULL:genre && strchr(genres,genre);
        if (!compatible || m.rang>rang || !m.agent) continue;
        if (!candidat || m.rang<rang) {
            candidat=m.agent;
            rang=m.rang;
            ambigu=false;
        } else if (candidat!=m.agent) ambigu=true;
    }
    return ambigu?0:candidat;
}

/* Résoudre dans les deux sens si un seul des termes est connu.
   Une comparaison entre deux montants connus devient une contrainte. */
bool ir_comparer(RegistreIR *r, ComparaisonIR c)
{
    RefIR x=ir_solde(r,c.reference,c.objet), y=ir_solde(r,c.compare,c.objet);
    char inverse=c.op=='+'?'-':c.op=='-'?'+':c.op=='*'?'/':c.op=='/'?'*':0;
    if (!inverse || (!x && !y) || c.reference==c.compare || !c.ecart ||
        c.ecart>r->n || r->noeuds[c.ecart].q.valeur.n<=0 ||
        ((c.op=='*' || c.op=='/') &&
         (!ir_meme_dim(r->noeuds[c.ecart].q.dim,(Dim){0}) ||
          r->noeuds[c.ecart].q.valeur.n<=r->noeuds[c.ecart].q.valeur.d))) {
        r->erreur=true;
        return false;
    }
    if (!x) {
        x=ir_calcul(r,y,inverse,c.ecart);
        if (!ir_mouvement(r,c.reference,c.objet,'=',x)) return false;
    }
    RefIR expression=ir_calcul(r,x,c.op,c.ecart);
    if (!y) {
        y=expression;
        if (!ir_mouvement(r,c.compare,c.objet,'=',y)) return false;
    }
    if (r->noeuds[y].q.dim.exposant[COMPTE_IR] && !r->noeuds[y].q.dim.exposant[TEMPS_IR] &&
        (r->noeuds[x].q.valeur.d!=1 || r->noeuds[y].q.valeur.d!=1)) {
        r->erreur=true;
        return false;
    }
    return ir_controle(r,y,'=',expression);
}

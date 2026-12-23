/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "dependances.h"
#include "noms.h"
#include <string.h>

/* Une préposition gouverne son groupe, même si sa forme ressemble
   à un objet direct. Ne pas prendre une épithète pour un verbe. */
static bool indirect(const Mots *m, unsigned a, unsigned i)
{
    if (m->groupes[i] && i>a) --i;
    while (i>a && nom_vesum(m->mot[i-1],'j',NULL)) --i;
    return i>a && nom_vesum(m->mot[i-1],'W',NULL);
}

static void segment(const Mots *m, unsigned a, unsigned b)
{
    unsigned v=b;
    char lemme[64];
    for (unsigned i=a;i<b;++i) {
        if (m->groupes[i] || (i+1<b && m->groupes[i+1]) || indirect(m,a,i)) continue;
        if (!nom_vesum(m->mot[i],'v',lemme)) continue;
        if (v!=b) return;  /* Deux gouverneurs possibles. */
        v=i;
    }
    if (v==b) return;
    unsigned flexion=flexion_verbe(m->mot[v]);
    bool sujet[MOTS_PHRASE]={0}, objet[MOTS_PHRASE]={0};
    unsigned sujets=0, objets=0, ambigus=0;
    for (unsigned i=a;i<b;++i) {
        if (i==v || (i+1<b && m->groupes[i+1]) || indirect(m,a,i)) continue;
        const char *mot=m->mot[i];
        const Groupe *g=m->groupes[i];
        if (!g && (!strcmp(mot,"він") || !strcmp(mot,"вона") ||
                   !strcmp(mot,"воно") || !strcmp(mot,"вони"))) {
            ++sujets;
            continue;
        }
        bool nom=g?g->nominatif:nom_vesum(mot,'q',NULL) || nom_vesum(mot,'n',NULL);
        sujet[i]=nom && accord_sujet(mot,flexion);
        objet[i]=g?g->accusatif:nom_vesum(mot,'z',NULL);
        if (sujet[i] && !objet[i]) ++sujets;
        if (objet[i] && !sujet[i]) ++objets;
        if (sujet[i] && objet[i]) ++ambigus;
    }
    /* Une place déjà occupée peut éliminer une lecture concurrente.
       Un ordre de mots ne départage jamais deux lectures équivalentes. */
    for (unsigned i=a;i<b;++i) {
        Groupe *g=m->groupes[i];
        if (!g) continue;
        bool s=sujet[i] && !objet[i] && sujets==1;
        bool o=objet[i] && !sujet[i] && objets==1;
        if (sujet[i] && objet[i] && ambigus==1) {
            s=!sujets && objets==1;
            o=!objets && sujets==1;
        }
        if (s==o) continue;
        g->action=m->debut[v];
        g->fin_action=m->fin[v];
        g->sujet=s;
        strcpy(g->verbe,lemme);
    }
}

void relier_groupes_nominaux(const Mots *m)
{
    unsigned a=0;
    bool actif=false;
    for (unsigned i=0;i<m->n;++i) {
        bool liaison=nom_vesum(m->mot[i],'0',NULL);
        if (m->coupure[i] || liaison) {
            if (actif) segment(m,a,i);
            actif=false;
            a=i+liaison;
        }
        if (!liaison && m->groupes[i] && i>a) actif=true;
    }
    if (actif) segment(m,a,m->n);
}

void ecrire_dependances(FILE *f, const Groupe *groupes, unsigned n)
{
    fputs("-- Hypothèses locales hors des prémisses. Indice du groupe, action et rôle.\n"
          "def dependances : List (Nat × Nat × Nat × String × Bool) := [\n",f);
    bool premier=true;
    for (unsigned i=0;i<n;++i) {
        const Groupe *g=groupes+i;
        if (!*g->verbe) continue;
        fprintf(f,"%s  (%u, %u, %u, \"%s\", %s)",premier?"":",\n",i,
                g->action,g->fin_action,g->verbe,g->sujet?"true":"false");
        premier=false;
    }
    fputs("\n]\n\n"
          "def lienPossible (l : Nat × Nat × Nat × String × Bool) : Bool :=\n"
          "  let (i, a, b, _, sujet) := l\n"
          "  match groupesNominaux[i]? with\n"
          "  | none => false\n"
          "  | some (c, d, _, nom, acc) =>\n"
          "    decide (a < b ∧ c < d ∧ (b ≤ c ∨ d ≤ a)) && (if sujet then nom else acc)\n\n"
          "theorem liensPossibles : dependances.all lienPossible = true := by\n"
          "  decide +kernel\n\n",f);
}

/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "dependances.h"
#include "noms.h"
#include <string.h>

/* Les arcs sont des indices de relecture, même en présence d'un seul
   candidat. Ce module n'a aucun accès aux propositions de l'inférence. */
bool mot_parmi(const char *s, const char *liste)
{
    size_t n=strlen(s);
    while (*liste) {
        size_t k=strcspn(liste," ");
        if (n==k && !memcmp(s,liste,k)) return true;
        liste+=k+(liste[k]!=0);
    }
    return false;
}

typedef struct {
    unsigned debut, tete, rang;
    bool sujet, objet;
} Candidat;

typedef struct {
    unsigned rang;
    bool infinitif, impersonnel, liaison;
} Predicat;

static Predicat predicat(const char *s)
{
    if (nom_vesum(s,'0',NULL)) return (Predicat){.liaison=true};
    if (nom_vesum(s,'W',NULL)) return (Predicat){0};
    if (nom_vesum(s,'t',NULL)) return (Predicat){.rang=3,.impersonnel=true};
    if (!nom_vesum(s,'v',NULL) && !nom_vesum(s,'h',NULL)) return (Predicat){0};
    bool inf=flexion_verbe(s)==VERBE_INFINITIF;
    bool nom=nom_vesum(s,'q',NULL) || nom_vesum(s,'z',NULL) || nom_vesum(s,'j',NULL);
    bool flechi=nom_vesum(s,'e',NULL) || nom_vesum(s,'y',NULL) || nom_vesum(s,'k',NULL);
    return (Predicat){.rang=nom ? 1 : flechi ? 4 : 3,.infinitif=inf};
}

static bool regi(const Mots *m, unsigned a, unsigned i)
{
    if (i==a || m->borne[i]) return false;
    return nom_vesum(m->mot[i-1],'W',NULL);
}

static Candidat candidat(const Mots *m, unsigned a, unsigned i)
{
    const char *s=m->mot[i];
    Candidat c={.debut=i,.tete=i};
    /* Quel livre ? Le déterminant ne remplit pas une deuxième place.
       Un pronom relatif isolé garde en revanche sa propre place. */
    if (i+1<m->n && !m->borne[i+1]) {
        char lemme[64];
        if (accord_epithete(s,m->mot[i+1],'!',lemme) ||
            accord_epithete(s,m->mot[i+1],'?',lemme)) return c;
    }
    if (mot_parmi(s,"я ти він вона воно ми ви вони хто хтось ніхто який яка яке які")) {
        c.sujet=true;
        c.rang=5;
    } else if (mot_parmi(s,"мене тебе його її нас вас їх кого яку яких")) {
        c.objet=true;
        c.rang=2;
    } else {
        c.sujet=nom_vesum(s,'q',NULL) || nom_vesum(s,'n',NULL);
        c.objet=nom_vesum(s,'z',NULL);
        if (!c.sujet && !c.objet) return c;
        c.rang=nom_vesum(s,'n',NULL) ? 4 : 1;
        /* Remonter les épithètes en conservant l'intersection des cas.
           Le verbe et le nom restent repérés par leurs propres positions. */
        while (c.debut>a && !m->borne[c.debut]) {
            const char *adj=m->mot[c.debut-1];
            char lemme[64];
            bool nom=c.sujet && accord_epithete(adj,s,'q',lemme);
            bool acc=c.objet && accord_epithete(adj,s,'z',lemme);
            if (!nom && !acc && i==c.debut) {
                bool interro_nom=c.sujet && accord_epithete(adj,s,'!',lemme);
                bool interro_acc=c.objet && accord_epithete(adj,s,'?',lemme);
                if (interro_nom || interro_acc) {
                    c.sujet=interro_nom;
                    c.objet=interro_acc;
                }
            }
            if (!nom && !acc) break;
            --c.debut;
            c.sujet=nom;
            c.objet=acc;
            c.rang=1;
        }
    }
    if (regi(m,a,c.debut)) c.rang=0;
    return c;
}

static void proposer(Dependances *d, const Mots *m, Candidat c, unsigned v, const char *role)
{
    if (d->n==CLAUSES) { d->tronque=true; return; }
    /* La vue des groupes conserve le lemme et ne retient que les cas
       vérifiables. Les deux vues partagent la même décision. */
    Groupe *g=m->groupes[c.tete];
    if (g && c.debut<c.tete && ((!strcmp(role,"nsubj") && g->nominatif) ||
        (!strcmp(role,"obj") && g->accusatif)) && nom_vesum(m->mot[v],'v',g->verbe)) {
        g->action=m->debut[v];
        g->fin_action=m->fin[v];
        g->sujet=!strcmp(role,"nsubj");
    }
    d->lignes[d->n++]=(Dependance){m->debut[c.debut],m->debut[c.tete],m->fin[c.tete],
                                   m->debut[v],m->fin[v],role};
}

/* Choisir au plus un gouverneur par place dans la proposition.
   Dans une construction à infinitif, le sujet reste auprès du verbe
   conjugué et l'objet postposé peut dépendre de l'infinitif. */
static void segment(Dependances *d, const Mots *m, const Predicat *p,
                    unsigned a, unsigned b, unsigned saut, unsigned reprise)
{
    unsigned v=b, inf=b, meilleur=0;
    for (unsigned i=a;i<b;++i) {
        if (i>=saut && i<reprise) continue;
        if (!p[i].rang || regi(m,a,i)) continue;
        if (p[i].infinitif) {
            if (inf!=b) return;
            inf=i;
        } else if (p[i].rang>meilleur) {
            v=i;
            meilleur=p[i].rang;
        } else if (p[i].rang==meilleur) v=b;
    }
    if (!meilleur) v=inf;
    if (v==b) return;
    const char *personne=personne_verbe(m->mot[v]);
    unsigned flexion=flexion_verbe(m->mot[v]);
    Candidat liste[MOTS_PHRASE];
    unsigned n=0, rang=0, sujets=0, objets=0;
    for (unsigned i=a;i<b;++i) {
        if (i==v || i==inf || (i>=saut && i<reprise) || p[i].liaison || !m->fin[i]) continue;
        Candidat c=candidat(m,a,i);
        if (!c.rang || (c.debut<=v && v<i) || (c.debut<=inf && inf<i)) continue;
        while (n && liste[n-1].tete>=c.debut) --n;
        c.sujet=c.sujet && !p[v].impersonnel && !p[v].infinitif &&
                (personne ? !strcmp(personne,m->mot[i]) :
                 accord_sujet(m->mot[i],flexion));
        if (c.sujet || c.objet) liste[n++]=c;
    }
    /* Une candidature exclusivement nominative prime sur un homonyme.
       Aucune préférence pour l'ordre sujet-verbe-objet en cas d'égalité. */
    for (unsigned i=0;i<n;++i) {
        Candidat *c=liste+i;
        if (c->sujet && !c->objet) c->rang+=6;
        if (c->sujet && c->rang>rang) rang=c->rang;
    }
    for (unsigned i=0;i<n;++i) {
        Candidat *c=liste+i;
        c->sujet=c->sujet && c->rang==rang;
        sujets+=c->sujet;
        objets+=c->objet && !c->sujet;
    }
    for (unsigned i=0;i<n;++i) {
        Candidat c=liste[i];
        if (c.sujet) {
            if (sujets==1 && inf<b && c.tete>inf && c.objet && !objets)
                proposer(d,m,c,inf,"obj");
            else if (sujets==1) proposer(d,m,c,v,"nsubj");
            else if (c.objet) proposer(d,m,c,v,"nsubj|obj");
        } else if (c.objet && objets==1) {
            proposer(d,m,c,inf<b && c.tete>inf ? inf : v,"obj");
        }
    }
}

void rattacher(Dependances *d, const Mots *m)
{
    Predicat p[MOTS_PHRASE];
    unsigned n=m->n;
    for (unsigned i=0;i<n;++i) {
        if (!m->fin[i]) { d->tronque=true; return; }
        p[i]=m->groupes[i] || (i+1<n && m->groupes[i+1]) ?
             (Predicat){0} : predicat(m->mot[i]);
    }
    unsigned a=0, saut=n, reprise=n;
    bool verbal=false;
    for (unsigned i=0;i<n;++i) {
        /* Isoler la relative, puis reprendre la principale interrompue.
           Le pronom garde sa propre position dans la relative. */
        if (i>a && m->borne[i]==',' && saut==n &&
            mot_parmi(m->mot[i],"який яка яке які яку яких") && !verbal) {
            unsigned j=i+1;
            while (j<n && !m->borne[j]) ++j;
            if (j<n && m->borne[j]==',') {
                segment(d,m,p,i,j,n,n);
                saut=i;
                reprise=j;
                i=j-1;
                continue;
            }
        }
        bool couper=m->borne[i] && i!=reprise;
        if (!couper && p[i].liaison && verbal) {
            for (unsigned j=i+1;j<n && !m->borne[j];++j)
                if (p[j].rang>=3) { couper=true; break; }
        }
        if (couper && i>a) {
            segment(d,m,p,a,i,saut,reprise);
            a=i;
            saut=reprise=n;
            verbal=false;
        }
        if (p[i].rang>=3) verbal=true;
    }
    segment(d,m,p,a,n,saut,reprise);
}

void ecrire_rattachements(FILE *f, const Dependances *d)
{
    fputs("-- Suggestions sans valeur de prémisse. Positions Unicode, fin exclue.\n"
          "-- Début du groupe, tête, fin, début et fin du verbe, relation UD.\n"
          "def rattachements : List (Nat × Nat × Nat × Nat × Nat × String) := [\n",f);
    for (unsigned i=0;i<d->n;++i) {
        const Dependance *a=d->lignes+i;
        fprintf(f,"%s  (%u, %u, %u, %u, %u, \"%s\")",i?",\n":"",
                a->debut,a->tete,a->fin,a->verbe,a->apres,a->role);
    }
    fprintf(f,"\n]\n\ndef rattachementsTronques := %s\n\n",d->tronque?"true":"false");
    fputs("theorem rattachementsDistincts : rattachements.all (fun r =>\n"
          "    let (a, t, b, v, w, _) := r\n"
          "    decide (a ≤ t ∧ t < b ∧ v < w ∧ (b ≤ v ∨ w ≤ a))) = true := by\n"
          "  decide +kernel\n\n",f);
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

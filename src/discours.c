/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "discours.h"
#include "noms.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Chaque argument conserve sa forme pour ne pas assimiler deux nombres,
   deux temps ou deux prépositions au seul motif que le lemme coïncide. */
enum { CLAUSES=64, MOTS_PHRASE=16 };
typedef enum { SUJET, OBJET, LIEU, GENITIF, INSTRUMENT, ALTERNATIVE, INCONNU } Role;
typedef struct {
    char forme[64], lemme[64], preposition[16];
    Role role;
    bool sujet, objet;
} Argument;
typedef enum { LIBRE, CONDITION, CONSEQUENCE } Emploi;
typedef struct {
    unsigned debut, fin, n;
    Emploi emploi;
    bool question, negatif, incertain;
    char verbe[64], forme[64];
    Argument args[MOTS_PHRASE];
} Clause;
typedef struct {
    char mot[MOTS_PHRASE][64];
    unsigned n;
    bool incomplet;
} Mots;

static bool est(const char *s, const char *liste)
{
    size_t n=strlen(s);
    while (*liste) {
        size_t k=strcspn(liste," ");
        if (n==k && !memcmp(s,liste,k)) return true;
        liste+=k+(liste[k]!=0);
    }
    return false;
}

static bool lettre(wchar_t c)
{
    return c!=0 && wcschr(L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя'",c)!=NULL;
}

/* Le texte intégral est cité par Texte.original. Aucun mot étranger à
   cet alphabet ne passe dans les littéraux du graphe. */
static bool analyser(const char *forme, char role, char lemme[64])
{
    char resultat[64];
    if (!nom_vesum(forme,role,resultat)) return false;
    size_t i=0, n=strlen(resultat);
    mbstate_t etat={0};
    while (i<n) {
        wchar_t c;
        size_t k=mbrtowc(&c,resultat+i,n-i,&etat);
        if (!k || k>n-i || !lettre(c)) return false;
        i+=k;
    }
    strcpy(lemme,resultat);
    return true;
}

static Role complement(Argument *a)
{
    const char *p=a->preposition;
    if (est(p,"у в на при по") &&
        (analyser(a->forme,'l',a->lemme) || analyser(a->forme,'r',a->lemme))) return LIEU;
    if (est(p,"із з зі до від для без біля після") && analyser(a->forme,'g',a->lemme))
        return GENITIF;
    if ((!*p || est(p,"із з зі над під перед між за")) && analyser(a->forme,'i',a->lemme))
        return INSTRUMENT;
    return INCONNU;
}

static void relever(Argument *a)
{
    a->role=complement(a);
    if (a->role!=INCONNU || *a->preposition) return;
    if (est(a->forme,"я ми ти ви він вона воно вони")) {
        strcpy(a->lemme,a->forme);
        a->sujet=true;
        return;
    }
    if (analyser(a->forme,'n',a->lemme)) {
        a->sujet=true;
        a->objet=nom_vesum(a->forme,'p',NULL);
    } else if (analyser(a->forme,'s',a->lemme)) {
        a->sujet=!strcmp(a->forme,a->lemme);
        a->objet=!a->sujet || !nom_vesum(a->lemme,'a',NULL);
    } else if (analyser(a->forme,'f',a->lemme)) {
        a->sujet=true;
        a->objet=!nom_vesum(a->lemme,'a',NULL);
    } else if (analyser(a->forme,'p',a->lemme) || analyser(a->forme,'g',a->lemme)) {
        a->objet=nom_vesum(a->lemme,'a',NULL) || nom_vesum(a->lemme,'n',NULL);
    }
    if (a->sujet || a->objet) a->role=ALTERNATIVE;
}

/* Essayer chaque sujet compatible avec les cas relevés. Un seul objet
   direct est admis. Une égalité entre deux lectures reste visible. */
static void attribuer(Clause *c)
{
    unsigned solutions=0, sujet=0;
    for (unsigned i=0;i<c->n;++i) {
        if (!c->args[i].sujet) continue;
        unsigned objets=0;
        bool possible=true;
        for (unsigned j=0;j<c->n;++j) {
            Argument *a=c->args+j;
            if (j==i || a->role!=ALTERNATIVE) continue;
            if (!a->objet || ++objets>1) possible=false;
        }
        if (possible) { ++solutions; sujet=i; }
    }
    if (solutions!=1) { c->incertain=true; return; }
    for (unsigned i=0;i<c->n;++i)
        if (c->args[i].role==ALTERNATIVE) c->args[i].role=i==sujet ? SUJET : OBJET;
}

static int ordre(const void *x, const void *y)
{
    const Argument *a=x,*b=y;
    if (a->role!=b->role) return (int)a->role-(int)b->role;
    int r=strcmp(a->preposition,b->preposition);
    return r?r:strcmp(a->forme,b->forme);
}

static void interpreter(Clause *c, const Mots *p)
{
    const char *prep="";
    bool negation=false;
    c->incertain=p->incomplet || (c->question && c->emploi!=LIBRE);
    for (unsigned i=0;i<p->n;++i) {
        const char *s=p->mot[i];
        if (!i && c->question && est(s,"чи")) continue;
        if (!i && c->emploi==CONDITION && est(s,"якщо")) continue;
        if (!i && c->emploi==CONSEQUENCE && est(s,"то тоді")) continue;
        if (est(s,"якщо то тоді")) c->incertain=true;
        if (est(s,"не") && !negation && !*prep) { negation=true; continue; }
        if (!*prep && est(s,"у в на при по із з зі до від для без біля після над під перед між за")) {
            prep=s;
            if (negation) c->incertain=true;
            continue;
        }
        char lemme[64];
        if (!*prep && analyser(s,'v',lemme)) {
            if (*c->verbe) c->incertain=true;
            else {
                strcpy(c->verbe,lemme);
                strcpy(c->forme,s);
                c->negatif=negation;
                negation=false;
                continue;
            }
        }
        Argument *a=c->args+c->n++;
        strcpy(a->forme,s);
        strcpy(a->preposition,prep);
        prep="";
        relever(a);
        if (negation || a->role==INCONNU) c->incertain=true;
    }
    if (!*c->verbe || negation || *prep) c->incertain=true;
    attribuer(c);
    qsort(c->args,c->n,sizeof *c->args,ordre);
}

/* Découper par position Unicode. Une phrase non analysable reste liée
   à son extrait. Si la limite est dépassée, suspendre toute conclusion. */
static int decouper(const char *s, size_t n, Clause *cs, unsigned *nombre, bool *partiel)
{
    mbstate_t entree={0}, sortie={0};
    Mots mots={0};
    size_t i=0,k=0;
    unsigned debut=0,position=0,debut_mot=0;
    bool suite=false;
    for (;;) {
        wchar_t c=L'.';
        bool fin=i==n;
        if (!fin) {
            size_t lu=mbrtowc(&c,s+i,n-i,&entree);
            if (lu>n-i) return 2;
            i+=lu?lu:1;
            c=(wchar_t)towlower((wint_t)c);
            ++position;
        }
        if (c==0x2019 || c==0x02bc) c=39;
        if (lettre(c)) {
            if (!k) debut_mot=position-1;
            char octets[16];
            size_t len=wcrtomb(octets,c,&sortie);
            if (len>4 || mots.n==MOTS_PHRASE || k+len>=64) mots.incomplet=true;
            else { memcpy(mots.mot[mots.n]+k,octets,len); k+=len; }
            continue;
        }
        /* Les deux membres d'une condition restent distincts des faits.
           Sans virgule, « то » ou « тоді » marque la séparation. */
        bool si=!suite && mots.n && est(mots.mot[0],"якщо");
        bool alors=si && k && mots.n<MOTS_PHRASE && iswspace((wint_t)c) &&
                   est(mots.mot[mots.n],"то тоді");
        if (k && !alors) ++mots.n;
        k=0;
        bool condition=alors || (c==',' && !suite && mots.n && est(mots.mot[0],"якщо"));
        if (suite && !mots.n && c=='\n') continue;
        if (condition || (c && wcschr(L".?!;\n？",c))) {
            if (mots.n || mots.incomplet) {
                if (*nombre==CLAUSES) { *partiel=true; return 0; }
                Clause *clause=cs+(*nombre)++;
                clause->debut=debut;
                clause->fin=alors ? debut_mot : position;
                clause->question=c=='?' || c==L'？';
                clause->emploi=condition ? CONDITION : suite ? CONSEQUENCE : LIBRE;
                interpreter(clause,&mots);
                mots=(Mots){0};
            }
            suite=condition;
            debut=alors ? debut_mot : position;
        } else if (!iswspace((wint_t)c)) mots.incomplet=true;
        if (fin) return 0;
    }
}

static void ecrire_clause(FILE *f, const Clause *c)
{
    static const char *const roles[]={
        "sujet","objet","lieu","genitif","instrument","sujetOuObjet","inconnu"
    };
    static const char *const emplois[]={"libre","condition","consequence"};
    fprintf(f,"  ⟨%u, %u, .%s, %s, %s, %s, ⟨\"%s\", \"%s\", [",
            c->debut,c->fin,emplois[c->emploi],c->question?"true":"false",c->negatif?"true":"false",
            c->incertain?"false":"true",c->verbe,c->forme);
    for (unsigned j=0;j<c->n;++j) {
        const Argument *a=c->args+j;
        fprintf(f,"%s⟨.%s, \"%s\", \"%s\", \"%s\"⟩",
                j?", ":"",roles[a->role],a->lemme,a->forme,a->preposition);
    }
    fputs("]⟩⟩",f);
}

static bool contient(const Clause *c, const char *lemme, unsigned avant)
{
    for (unsigned j=0;j<avant;++j) if (!strcmp(c->args[j].lemme,lemme)) return true;
    return false;
}

/* Pour chaque entité, relier la dernière occurrence à la suivante.
   Un lien lexical ne permet jamais de déduire une autre proposition. */
static void liens(FILE *f, const Clause *cs, unsigned n)
{
    bool premier=true;
    for (unsigned i=1;i<n;++i) {
        const Clause *c=cs+i;
        for (unsigned j=0;j<c->n;++j) {
            const char *lemme=c->args[j].lemme;
            if (!*lemme || contient(c,lemme,j)) continue;
            for (unsigned k=i;k>0;--k) {
                if (!contient(cs+k-1,lemme,cs[k-1].n)) continue;
                fprintf(f,"%s  ⟨%u, %u, \"%s\"⟩",premier?"":",\n",k-1,i,lemme);
                premier=false;
                break;
            }
        }
    }
}

/* Cet aperçu sert à l'interface avant l'exécution de Lean. La recherche
   compare les faits normalisés, sans supposer la réciproque d'une règle. */
static bool meme_relation(const Clause *a, const Clause *b)
{
    if (a->n!=b->n || strcmp(a->forme,b->forme) || strcmp(a->verbe,b->verbe)) return false;
    for (unsigned j=0;j<a->n;++j) {
        const Argument *x=a->args+j,*y=b->args+j;
        if (x->role!=y->role || strcmp(x->lemme,y->lemme) || strcmp(x->forme,y->forme) ||
            strcmp(x->preposition,y->preposition)) return false;
    }
    return true;
}

static bool etablit(const Clause *cs, unsigned n, const bool *connus, const Clause *q,
                     bool negatif)
{
    for (unsigned j=0;j<n;++j)
        if (connus[j] && cs[j].negatif==negatif && meme_relation(cs+j,q)) return true;
    return false;
}

/* Calculer une fermeture unique pour toutes les questions du passage. */
static void propager(const Clause *cs, unsigned n, bool *connus)
{
    for (unsigned i=0;i<n;++i)
        connus[i]=cs[i].emploi==LIBRE && !cs[i].question && !cs[i].incertain;
    for (unsigned tour=0;tour<n;++tour) {
        bool changement=false;
        for (unsigned j=1;j<n;++j) {
            const Clause *a=cs+j-1,*b=cs+j;
            if (connus[j] || a->emploi!=CONDITION || b->emploi!=CONSEQUENCE ||
                a->incertain || b->incertain || a->question || b->question) continue;
            if (etablit(cs,n,connus,a,a->negatif)) {
                connus[j]=true;
                changement=true;
            }
        }
        if (!changement) break;
    }
}

static const char *repondre(const Clause *cs, unsigned n, const bool *connus, const Clause *q)
{
    if (q->incertain || q->emploi!=LIBRE) return "ouvert";
    bool oui=etablit(cs,n,connus,q,q->negatif);
    bool non=etablit(cs,n,connus,q,!q->negatif);
    return oui ? (non ? "conflit" : "affirmé") : (non ? "nié" : "ouvert");
}

int discours(FILE *sortie, const char *texte, size_t n)
{
    if (!sortie || !texte || n>64000) return 2;
    Clause *cs=calloc(CLAUSES,sizeof *cs);
    if (!cs) return 5;
    unsigned nombre=0;
    bool partiel=false;
    int code=decouper(texte,n,cs,&nombre,&partiel);
    if (code) { free(cs); return code; }
    fputs("\nnamespace Discours\n\n"
          "-- Les rôles sont des lectures grammaticales proposées par VESUM.\n"
          "inductive Role where\n"
          "  | sujet | objet | lieu | genitif | instrument | sujetOuObjet | inconnu\n"
          "  deriving DecidableEq, Repr\n\n"
          "structure Argument where\n"
          "  role : Role\n  lemme : String\n  forme : String\n  preposition : String\n"
          "  deriving DecidableEq, Repr\n\n"
          "structure Atome where\n"
          "  verbe : String\n  forme : String\n  arguments : List Argument\n"
          "  deriving DecidableEq, Repr\n\n"
          "inductive Emploi where\n  | libre | condition | consequence\n  deriving DecidableEq, Repr\n\n"
          "structure Clause where\n"
          "  debut : Nat\n  fin : Nat\n  emploi : Emploi\n  demande : Bool\n  negation : Bool\n"
          "  complete : Bool\n  relation : Atome\n  deriving Repr\n\n"
          "-- Chaque extrait conserve les mots inconnus et leur graphie initiale.\n"
          "def extrait (c : Clause) : String :=\n"
          "  String.ofList ((Texte.original.toList.drop c.debut).take (c.fin - c.debut))\n\n"
          "def clauses : List Clause := [\n",sortie);
    for (unsigned i=0;i<nombre;++i) {
        if (i) fputs(",\n",sortie);
        ecrire_clause(sortie,cs+i);
    }
    fprintf(sortie,"\n]\n\ndef partiel := %s\n\n",partiel?"true":"false");
    fputs("-- Les indices commencent à zéro. Un lien indique un lemme partagé.\n"
          "structure Lien where\n  origine : Nat\n  cible : Nat\n  lemme : String\n"
          "  deriving Repr\n\n"
          "def liens : List Lien := [\n",sortie);
    liens(sortie,cs,nombre);
    bool connus[CLAUSES]={0};
    propager(cs,nombre,connus);
    char statut[CLAUSES*16+1]={0};
    if (partiel) strcpy(statut,"ouvert");
    else for (unsigned i=0;i<nombre;++i) {
        if (!cs[i].question) continue;
        if (*statut) strcat(statut," / ");
        strcat(statut,repondre(cs,nombre,connus,cs+i));
    }
    if (!*statut) strcpy(statut,"description");
    free(cs);
    fputs("\n]\n\n"
          "-- Un indice strictement croissant à chaque pas exclut tout cycle.\n"
          "theorem grapheOrdonne : liens.all (fun l =>\n"
          "    decide (l.origine < l.cible ∧ l.cible < clauses.length)) = true := by\n"
          "  decide +kernel\n\n",sortie);
    fputs("def declarations := clauses.filter fun c =>\n"
          "  c.emploi == .libre && c.complete && !c.demande\n"
          "def questions := clauses.filter fun c => c.demande\n"
          "abbrev Fait := Atome × Bool\n"
          "def fait (c : Clause) : Fait := (c.relation, c.negation)\n"
          "\n"
          "structure Regle where\n"
          "  condition : Fait\n"
          "  consequence : Fait\n"
          "  deriving Repr\n"
          "\n"
          "-- Aucun membre d'une règle ne constitue une déclaration à lui seul.\n"
          "def releverRegles : List Clause → List Regle\n"
          "  | [] => []\n"
          "  | a :: suite =>\n"
          "    let reste := releverRegles suite\n"
          "    match suite with\n"
          "    | [] => reste\n"
          "    | b :: _ =>\n"
          "      if a.emploi == .condition && b.emploi == .consequence &&\n"
          "         a.complete && b.complete && !a.demande && !b.demande then\n"
          "        ⟨fait a, fait b⟩ :: reste\n"
          "      else reste\n"
          "\n"
          "def regles := releverRegles clauses\n"
          "def initiaux := declarations.map fait\n"
          "\n"
          "-- Une règle s'applique à un fait de même signe, négation comprise.\n"
          "def tour (connus : List Fait) : List Regle → List Fait\n"
          "  | [] => connus\n"
          "  | r :: suite =>\n"
          "    let fs := tour connus suite\n"
          "    if r.condition ∈ fs ∧ r.consequence ∉ fs then r.consequence :: fs else fs\n"
          "\n"
          "-- Chaque règle ajoute au plus un fait distinct. Un cycle sans fait\n"
          "-- initial ne produit aucune conclusion.\n"
          "def propager (rs : List Regle) : Nat → List Fait → List Fait\n"
          "  | 0, fs => fs\n"
          "  | k + 1, fs => propager rs k (tour fs rs)\n"
          "\n"
          "def deductions := propager regles regles.length initiaux\n"
          "\n"
          "-- La vérité d'un fait dépend de l'interprétation fournie.\n"
          "def valeur (sens : Atome → Prop) (f : Fait) : Prop :=\n"
          "  if f.2 then ¬ sens f.1 else sens f.1\n"
          "\n"
          "def valides (sens : Atome → Prop) (fs : List Fait) : Prop :=\n"
          "  ∀ f ∈ fs, valeur sens f\n"
          "\n"
          "def admises (sens : Atome → Prop) (rs : List Regle) : Prop :=\n"
          "  ∀ r ∈ rs, valeur sens r.condition → valeur sens r.consequence\n"
          "\n"
          "def hypotheses (sens : Atome → Prop) : Prop :=\n"
          "  valides sens initiaux ∧ admises sens regles\n"
          "\n",sortie);
    fputs("theorem tourValide (sens : Atome → Prop) (fs : List Fait)\n"
          "    (h : valides sens fs) (rs : List Regle) (a : admises sens rs) :\n"
          "    valides sens (tour fs rs) := by\n"
          "  induction rs with\n"
          "  | nil => exact h\n"
          "  | cons r rs ih =>\n"
          "    have reste := ih (fun t ht => a t (List.mem_cons_of_mem _ ht))\n"
          "    simp only [tour]\n"
          "    split\n"
          "    · rename_i premisse\n"
          "      intro f hf\n"
          "      rcases List.mem_cons.mp hf with egal | deja\n"
          "      · subst f\n"
          "        exact a r (by simp) (reste r.condition premisse.1)\n"
          "      · exact reste f deja\n"
          "    · exact reste\n"
          "\n"
          "theorem propagationValide (sens : Atome → Prop) (rs : List Regle)\n"
          "    (a : admises sens rs) (n : Nat) (fs : List Fait) (h : valides sens fs) :\n"
          "    valides sens (propager rs n fs) := by\n"
          "  induction n generalizing fs with\n"
          "  | zero => exact h\n"
          "  | succ k ih => exact ih _ (tourValide sens fs h rs a)\n"
          "\n"
          "theorem deductionsValides (sens : Atome → Prop) (h : hypotheses sens) :\n"
          "    valides sens deductions :=\n"
          "  propagationValide sens regles h.2 regles.length initiaux h.1\n"
          "\n"
          "theorem incompatibles (sens : Atome → Prop) (x : Atome)\n"
          "    (oui : (x, false) ∈ deductions) (non : (x, true) ∈ deductions) :\n"
          "    ¬ hypotheses sens := by\n"
          "  intro h\n"
          "  have affirme := deductionsValides sens h _ oui\n"
          "  have refuse := deductionsValides sens h _ non\n"
          "  exact refuse affirme\n"
          "\n",sortie);
    fputs("def interroger (q : Clause) : String :=\n"
          "  if !q.complete || partiel || q.emploi != .libre then \"ouvert\" else\n"
          "  let oui := decide (fait q ∈ deductions)\n"
          "  let non := decide ((q.relation, !q.negation) ∈ deductions)\n"
          "  if oui && non then \"conflit\" else if oui then \"affirmé\" else\n"
          "  if non then \"nié\" else \"ouvert\"\n"
          "\n"
          "def statut : String :=\n"
          "  if partiel then \"ouvert\" else\n"
          "  match questions with\n"
          "  | [] => \"description\"\n"
          "  | qs => String.intercalate \" / \" (qs.map interroger)\n"
          "\n",sortie);
    fprintf(sortie,"-- Statut proposé %s\n"
                   "def statutPropose : String := \"%s\"\n\n"
                   "end Discours\n",statut,statut);
    return ferror(sortie) ? 5 : 0;
}

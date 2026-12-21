/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "calcul.h"
#include "noms.h"
#include <limits.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les numéros commencent à 1. Le zéro indique un rejet définitif. */
enum { REGLES=64, ETATS=2*REGLES+1, SIGNAUX=128, JETONS=16*REGLES+2*SIGNAUX+16 };
typedef struct {
    const char *forme, *cle;
    bool cite;
} Jeton;
typedef struct {
    Jeton mots[JETONS];
    char texte[2*LIGNE], minuscules[2*LIGNE];
    unsigned n, pos;
} Consigne;
typedef struct { unsigned source, evenement, but; } Transition;
typedef struct {
    const Jeton *etats[ETATS+1], *evenements[REGLES+1];
    Transition regles[REGLES];
    unsigned scenario[SIGNAUX], parcours[SIGNAUX+1];
    unsigned ne, nv, nr, ns;
    Expression calcul;
    int valeur;
    char expression[128], affichage[80];
    Jeton touche, ecran;
} Automate;

static bool espace(wchar_t c)
{
    return iswspace(c) || c==0xa0 || c==0x202f;
}

/* Les noms ne servent jamais d’identifiants Lean. Les guillemets autorisent
   les espaces internes. Les retours de ligne séparent les propositions. */
static bool decouper(Consigne *c, const char *texte, size_t taille, bool calcul)
{
    mbstate_t entree={0}, sortie={0};
    size_t k=0, original=0;
    bool ouvert=false;
    wchar_t guillemet=0;
    while (taille) {
        wchar_t w;
        size_t lu=mbrtowc(&w,texte,taille,&entree);
        if (!lu || lu>taille || k+8>=sizeof c->minuscules ||
            original+8>=sizeof c->texte || c->n>=JETONS) return false;
        texte+=lu;
        taille-=lu;
        if (guillemet && w==guillemet) {
            if (!ouvert || c->texte[original-1]==' ') return false;
            c->texte[original++]=c->minuscules[k++]=0;
            ouvert=false;
            guillemet=0;
            continue;
        }
        if (!guillemet && wcschr(L"«\"“",w)) {
            if (ouvert) return false;
            guillemet=w==L'«' ? L'»' : w==L'“' ? L'”' : w;
            continue;
        }
        if (calcul && !guillemet) {
            if (w==L'×') w='*';
            if (w==L'÷') w='/';
            if (w==L'−') w='-';
            /* La notation de flèche ne doit pas réduire deux signes moins. */
            if (w=='-' && taille && texte[0]=='-') return false;
        }
        bool operateur=calcul && (w=='*' || w=='/' || w=='-');
        bool fleche=wcschr(L"→⇒⟶",w) ||
            ((w=='-' || w=='=') && taille && texte[0]=='>') ||
            (w=='-' && taille>=2 && texte[0]=='-' && texte[1]=='>');
        bool tiret=w=='-' && (!ouvert || (taille && (*texte=='-' || *texte=='[')));
        if (!guillemet && (espace(w) || fleche || tiret || operateur || wcschr(L".,;:—–+()[]=",w))) {
            if (ouvert) {
                c->texte[original++]=c->minuscules[k++]=0;
                ouvert=false;
            }
            if (w=='\n' || w=='\r') {
                if (!c->n || !strcmp(c->mots[c->n-1].cle,".")) continue;
            } else if (espace(w)) continue;
            if (tiret || (fleche && w=='-')) {
                if (taille && *texte=='-') { ++texte; --taille; }
            }
            if (fleche && (w=='-' || w=='=')) { ++texte; --taille; }
            const char *s=".";
            if (fleche) s="->";
            else if (tiret || wcschr(L"—–",w)) s="-";
            else if (operateur || wcschr(L",:+()[]=",w)) {
                c->texte[original++]=(char)w;
                c->texte[original++]=0;
                s=c->texte+original-2;
            }
            c->mots[c->n++]=(Jeton){s,s,false};
            continue;
        }
        wchar_t min=(wchar_t)towlower(w);
        if (min==0x2019 || min==0x02bc) min=39;
        if (!((min>='a' && min<='z') || (min>='0' && min<='9') ||
              (min>=L'а' && min<=L'я') || wcschr(L"єіїґ_-'",min) ||
              (guillemet && ouvert && min==' '))) return false;
        if (!ouvert) {
            c->mots[c->n++]=(Jeton){c->texte+original,c->minuscules+k,guillemet!=0};
            ouvert=true;
        }
        char octets[MB_LEN_MAX];
        size_t n=wcrtomb(octets,min,&sortie);
        if (n>4) return false;
        memcpy(c->minuscules+k,octets,n);
        memcpy(c->texte+original,texte-lu,lu);
        original+=lu;
        k+=n;
    }
    c->texte[original]=c->minuscules[k]=0;
    return !guillemet && c->n;
}

static bool prendre(Consigne *c, const char *liste)
{
    if (c->pos==c->n || c->mots[c->pos].cite) return false;
    const char *s=c->mots[c->pos].cle;
    while (*liste) {
        size_t n=strcspn(liste," ");
        if (!strncmp(s,liste,n) && !s[n]) {
            ++c->pos;
            return true;
        }
        liste+=n+(liste[n]!=0);
    }
    return false;
}

static const Jeton *nom(Consigne *c)
{
    if (c->pos==c->n) return NULL;
    /* Une négation ou une alternative n'est jamais un événement implicite. */
    if (prendre(c,"не ні або чи")) return NULL;
    const Jeton *mot=&c->mots[c->pos];
    if (strchr(".,:'-+()[]=",*mot->cle)) return NULL;
    ++c->pos;
    return mot;
}

/* Une étiquette citée est littérale. Pour un mot ordinaire, n'utiliser
   le lemme que si toutes les lectures de VESUM sont concordantes. */
static bool racine(const Jeton *mot, char lemme[64])
{
    if (mot->cite) return false;
    char candidat[64];
    bool trouve=false;
    for (const char *r="sfmlv";*r;++r) {
        if (!nom_vesum(mot->cle,*r,candidat)) continue;
        if (trouve && strcmp(candidat,lemme)) return false;
        strcpy(lemme,candidat);
        trouve=true;
    }
    return trouve;
}

/* Les règles déclarent les noms. Le scénario peut seulement les réutiliser. */
static unsigned numero(const Jeton **table, unsigned *n, unsigned limite, const Jeton *mot)
{
    if (!mot) return 0;
    for (unsigned i=1;i<=*n;++i)
        if (!strcmp(table[i]->cle,mot->cle)) return i;
    char cle[64], autre[64];
    if (*n && racine(mot,cle))
        for (unsigned i=1;i<=*n;++i)
            if (racine(table[i],autre) && !strcmp(autre,cle)) return i;
    if (*n>=limite) return 0;
    table[++*n]=mot;
    return *n;
}

static unsigned avancer(const Automate *a, unsigned etat, unsigned evenement)
{
    for (unsigned i=0;i<a->nr;++i) {
        Transition t=a->regles[i];
        if (t.source==etat && t.evenement==evenement) return t.but;
    }
    return 0;
}

/* Une règle doit fournir trois rôles distincts. La notation compacte et
   les propositions en ukrainien remplissent la même structure. */
typedef struct { const Jeton *source, *signal, *but; } Roles;
typedef struct { unsigned debut, fin; } Proposition;
static const char changement[]="переводить переводитиме змінює перетворює";

static bool fleche(Consigne *c, Roles *r)
{
    bool couple=prendre(c,"(");
    r->source=nom(c);
    if (prendre(c,"->")) {
        r->but=nom(c);
        if (!prendre(c,":")) return false;
        r->signal=nom(c);
        return !couple;
    }
    bool crochet=false;
    if (couple) {
        if (!prendre(c,",")) return false;
    } else {
        bool tiret=prendre(c,"-");
        crochet=prendre(c,"[");
        if (!tiret && !crochet && !prendre(c,"+ , :")) return false;
    }
    r->signal=nom(c);
    if (couple && !prendre(c,")")) return false;
    if (crochet && !prendre(c,"]")) return false;
    if (!prendre(c,"->")) return false;
    r->but=nom(c);
    return true;
}

/* Le verbe de perception ou de réception introduit l'événement. Un mot
   isolé dans une condition désigne la situation en cours. */
static bool declencheur(Consigne *c)
{
    if (prendre(c,"після при")) { prendre(c,"події сигналу"); return true; }
    if (prendre(c,"за")) { prendre(c,"подією сигналом"); return true; }
    if (prendre(c,"на")) { prendre(c,"подію сигнал"); return true; }
    if (prendre(c,"отримано отримали отримуємо чуємо чує бачимо бачить отримує приймаємо")) {
        prendre(c,"подію");
        return true;
    }
    if (prendre(c,"надійшла надійшов настає надходить сталася відбулася приходить")) {
        prendre(c,"подія");
        return true;
    }
    return prendre(c,"подія");
}

static bool proposition(Consigne *c, Roles *r)
{
    unsigned debut=c->pos;
    bool condition=prendre(c,"якщо коли"), verbe=false, consequence=false;
    while (c->pos<c->n) {
        if (c->pos>debut && (r->source || r->signal || r->but)) {
            if (prendre(c,",") && condition && r->source && r->signal) consequence=true;
            if (condition && !consequence) prendre(c,"і й та");
            if (condition && r->source && r->signal && prendre(c,"то тоді")) consequence=true;
        }
        const Jeton **role;
        bool mouvement=prendre(c,changement);
        bool transition=!mouvement && prendre(c,"перейти перейдіть переходимо переходить перехід повертаємося");
        if (mouvement || transition) {
            if (verbe) return false;
            verbe=true;
        }
        if (prendre(c,"зі із з")) {
            prendre(c,"стану");
            role=&r->source;
        } else if (prendre(c,"у в")) {
            if (prendre(c,"стані")) role=&r->source;
            else { prendre(c,"стан"); role=&r->but; }
        } else if (prendre(c,"до")) {
            prendre(c,"стану");
            role=&r->but;
        } else if (mouvement && r->signal && !r->source) {
            role=&r->source;
        } else if (mouvement || transition) return false;
        else if (declencheur(c)) role=&r->signal;
        else if (condition && consequence) role=&r->but;
        else if (condition && !r->source) role=&r->source;
        else if (c->pos==debut) role=&r->signal;
        else return false;
        if (*role || !(*role=nom(c))) return false;
    }
    return verbe || (condition && consequence);
}

static bool regle(Consigne *c, Automate *a)
{
    if (a->nr==REGLES) return false;
    Roles r={0};
    bool compacte=false;
    for (unsigned i=c->pos;i<c->n;++i)
        if (!strcmp(c->mots[i].cle,"->")) compacte=true;
    if (!(compacte ? fleche(c,&r) : proposition(c,&r)) || c->pos!=c->n) return false;
    unsigned s=numero(a->etats,&a->ne,ETATS,r.source);
    unsigned e=numero(a->evenements,&a->nv,REGLES,r.signal);
    unsigned t=numero(a->etats,&a->ne,ETATS,r.but);
    if (!s || !e || !t || avancer(a,s,e)) return false;
    a->regles[a->nr++]=(Transition){s,e,t};
    return true;
}

static bool scenario(Consigne *c, Automate *a)
{
    prendre(c,": - =");
    do {
        if (a->ns==SIGNAUX) return false;
        unsigned e=numero(a->evenements,&a->nv,0,nom(c));
        if (!e) return false;
        unsigned i=a->ns++;
        a->scenario[i]=e;
        a->parcours[i+1]=avancer(a,a->parcours[i],e);
    } while (prendre(c,", і й та ->"));
    return c->pos==c->n;
}

static bool initial(Consigne *c)
{
    if (prendre(c,"початковий стартовий")) return prendre(c,"стан");
    if (!prendre(c,"починаємо почати початок спочатку старт стартуємо спершу")) return false;
    if (prendre(c,"у в")) prendre(c,"стані");
    else if (prendre(c,"з зі із")) prendre(c,"стану");
    else prendre(c,"стан");
    return true;
}

static bool sequence(Consigne *c)
{
    prendre(c,"вхідні");
    if (prendre(c,"події сигнали сценарій")) return true;
    return prendre(c,"послідовність список порядок") && prendre(c,"подій сигналів");
}

/* Le signal garde son écriture. Le même analyseur que pour les questions
   de calcul impose la priorité des opérations et les bornes numériques. */
static bool saisir_calcul(Consigne *c, Automate *a)
{
    size_t n=0;
    while (c->pos<c->n) {
        const Jeton *mot=&c->mots[c->pos];
        const char *s=mot->cle;
        size_t k=strlen(s);
        if (mot->cite || !k || strspn(s,"0123456789()+-*/")!=k) break;
        if (k>=sizeof a->expression-n) return false;
        /* Ne pas transformer deux nombres séparés en un seul nombre. */
        if (n && strchr("0123456789",a->expression[n-1]) && strchr("0123456789",*s))
            return false;
        memcpy(a->expression+n,s,k);
        n+=k;
        ++c->pos;
    }
    Ligne ligne;
    if (!n || normaliser_calcul(a->expression,&ligne) ||
        analyser_calcul(ligne.texte,UK,&a->calcul) || a->calcul.n<3 ||
        evaluer_calcul(&a->calcul,&a->valeur)) return false;
    a->touche=(Jeton){a->expression,a->expression,true};
    return true;
}

/* Une règle de calcul donne un exemple exécutable. Son état initial nommé
   « 0 » est le constructeur s1. Le code interne 0 reste réservé au rejet. */
static bool calculatrice(Consigne *c, Automate *a)
{
    c->pos=0;
    if (!initial(c)) return false;
    prendre(c,"калькулятора калькулятору");
    prendre(c,": - =");
    const Jeton *depart=nom(c);
    if (!depart || !prendre(c,".") || !prendre(c,"у в") || !prendre(c,"стані")) return false;
    const Jeton *source=nom(c);
    if (!source || strcmp(depart->cle,source->cle) || !declencheur(c) ||
        !saisir_calcul(c,a)) return false;
    prendre(c,",");
    if (!prendre(c,"перейти перейдіть переходимо переходить")) return false;
    if (prendre(c,"до")) {
        if (!prendre(c,"стану")) return false;
    } else if (!prendre(c,"в у") || !prendre(c,"стан")) return false;
    if (!prendre(c,"показу відображення")) return false;
    const char *verbe=c->mots[c->pos-1].cle;
    if (!prendre(c,"відповіді результату")) return false;
    const char *objet=c->mots[c->pos-1].cle;
    prendre(c,".");
    if (c->pos!=c->n) return false;

    snprintf(a->affichage,sizeof a->affichage,"%s %s",verbe,objet);
    if (!strcmp(depart->cle,a->affichage)) return false;
    a->ecran=(Jeton){a->affichage,a->affichage,true};
    a->etats[1]=depart;
    a->etats[2]=&a->ecran;
    a->evenements[1]=&a->touche;
    a->regles[0]=(Transition){1,1,2};
    a->ne=2;
    a->nv=a->nr=a->ns=1;
    a->scenario[0]=1;
    a->parcours[0]=1;
    a->parcours[1]=avancer(a,1,1);
    return true;
}

/* Repérer le départ, les règles et la séquence avant la résolution des noms.
   Le premier numéro appartient au départ, quel que soit l'ordre du texte. */
static bool analyser(Consigne *c, Automate *a)
{
    Proposition regles[REGLES], suite={0};
    unsigned n=0, total=c->n;
    for (unsigned i=0;i<total;) {
        unsigned debut=i;
        while (i<total && strcmp(c->mots[i].cle,".")) ++i;
        if (i==debut) return false;
        c->n=i;
        /* Devant un verbe de changement, le premier mot est le signal.
           Devant une flèche ou un opérateur, il peut être un état. */
        c->pos=debut+1;
        bool relation=prendre(c,changement) || prendre(c,"+ -> [");
        c->pos=debut;
        if (!relation && initial(c)) {
            if (a->parcours[0]) return false;
            prendre(c,": - =");
            a->parcours[0]=numero(a->etats,&a->ne,ETATS,nom(c));
            if (!a->parcours[0] || c->pos!=i) return false;
        } else if (!relation && c->pos==debut && sequence(c)) {
            if (suite.fin) return false;
            suite=(Proposition){c->pos,i};
        } else {
            if (n==REGLES) return false;
            regles[n++]=(Proposition){debut,i};
        }
        ++i;
    }
    if (!a->parcours[0] || !n) return false;
    for (unsigned i=0;i<n;++i) {
        c->pos=regles[i].debut;
        c->n=regles[i].fin;
        if (!regle(c,a)) return false;
    }
    if (!suite.fin) return true;
    c->pos=suite.debut;
    c->n=suite.fin;
    return scenario(c,a);
}

/* Lean vérifie à la fois le parcours calculé par C et le résultat final.
   Les constructeurs sont numérotés. La documentation conserve les noms. */
static int emettre(const Automate *a, FILE *f, bool extraire)
{
    fputs("-- Author : Dmytro Shytyi , date 21:12:2026\n"
          "import Std\n\nnamespace Protocole\n\n"
          "-- Le premier état est l'état initial.\n"
          "inductive Etat where\n",f);
    for (unsigned i=1;i<=a->ne;++i)
        fprintf(f,"  | s%u -- %s\n",i,a->etats[i]->forme);
    fputs("\ninductive Evenement where\n",f);
    for (unsigned i=1;i<=a->nv;++i)
        fprintf(f,"  | e%u -- %s\n",i,a->evenements[i]->forme);
    fputs("\n-- Une transition absente produit un rejet.\n"
          "def transition : Etat → Evenement → Option Etat\n",f);
    for (unsigned i=0;i<a->nr;++i) {
        Transition t=a->regles[i];
        fprintf(f,"  | .s%u, .e%u => some .s%u\n",t.source,t.evenement,t.but);
    }
    if (a->nr!=a->ne*a->nv) fputs("  | _, _ => none\n",f);
    fputs("\ndef avancer (s : Option Etat) (e : Evenement) : Option Etat :=\n"
          "  s.bind (fun q => transition q e)\n\n"
          "def jouer (s : Option Etat) (xs : List Evenement) := xs.foldl avancer s\n\n"
          "-- Découper une séquence ne change pas le résultat.\n"
          "theorem composition (s : Option Etat) (xs ys : List Evenement) :\n"
          "    jouer s (xs ++ ys) = jouer (jouer s xs) ys := by\n"
          "  simp [jouer, List.foldl_append]\n\n"
          "-- Une fois rejetée, aucune suite ne rétablit la séquence.\n"
          "theorem rejet (xs : List Evenement) : jouer none xs = none := by\n"
          "  induction xs with\n"
          "  | nil => rfl\n"
          "  | cons _ _ ih => exact ih\n\n"
          "def numero : Option Etat → Nat\n"
          "  | none => 0\n",f);
    for (unsigned i=1;i<=a->ne;++i) fprintf(f,"  | some .s%u => %u\n",i,i);
    if (a->calcul.n)
        fputs("\n-- Exemple d'exécution de l'unique règle de calcul.\n",f);
    fputs("\ndef scenario : List Evenement := [",f);
    for (unsigned i=0;i<a->ns;++i) fprintf(f,"%s.e%u",i?", ":"",a->scenario[i]);
    fputs("]\n\n-- La trace inclut le départ et chaque étape, y compris les rejets.\n"
          "def parcours := (scenario.scanl avancer (some .s1)).map numero\n"
          "theorem traceVerifiee : parcours = [",f);
    for (unsigned i=0;i<=a->ns;++i) fprintf(f,"%s%u",i?", ":"",a->parcours[i]);
    fputs("] := by decide +kernel\n\n",f);
    if (a->calcul.n) {
        produire_calcul_uk(f,&a->calcul,a->valeur);
        fputs("\n-- La valeur dépend de la transition vers l'état d'affichage.\n"
              "def afficher (s : Etat) (e : Evenement) : Option Int :=\n"
              "  match transition s e with\n"
              "  | some .s2 => some (Calcul.ukrainien : Int)\n"
              "  | _ => none\n\n"
              "def valeurAffichee := afficher .s1 .e1\n"
              "theorem transitionVerifiee : transition .s1 .e1 = some .s2 := rfl\n"
              "theorem rejetAffichage : afficher .s2 .e1 = none := rfl\n",f);
        fprintf(f,"theorem affichageVerifie : valeurAffichee = some (%d : Int) := by decide +kernel\n"
                  "def solution := valeurAffichee.getD 0\n"
                  "theorem resultat : solution = %d := by decide +kernel\n",a->valeur,a->valeur);
    } else {
        fprintf(f,"def solution := numero (jouer (some .s1) scenario)\n"
                  "theorem resultat : solution = %u := by decide +kernel\n",a->parcours[a->ns]);
        if (extraire) fputs("def valeurAffichee : Option Int := none\n",f);
    }
    if (!extraire) fputs("#eval solution\n\nend Protocole\n",f);
    if (extraire) {
        fputs("def signal : Evenement → Nat\n",f);
        for (unsigned i=1;i<=a->nv;++i) fprintf(f,"  | .e%u => %u\n",i,i);
        fputs("def decoderEtat : Nat → Option Etat\n",f);
        for (unsigned i=1;i<=a->ne;++i) fprintf(f,"  | %u => some .s%u\n",i,i);
        fputs("  | _ => none\ndef decoderSignal : Nat → Option Evenement\n",f);
        for (unsigned i=1;i<=a->nv;++i) fprintf(f,"  | %u => some .e%u\n",i,i);
        fputs("  | _ => none\n"
              "theorem allerRetourEtat (s : Etat) : decoderEtat (numero (some s)) = some s := by cases s <;> rfl\n"
              "theorem allerRetourSignal (e : Evenement) : decoderSignal (signal e) = some e := by cases e <;> rfl\n"
              "def etats : List Etat := [",f);
        for (unsigned i=1;i<=a->ne;++i) fprintf(f,"%s.s%u",i==1?"":",",i);
        fputs("]\ndef evenements : List Evenement := [",f);
        for (unsigned i=1;i<=a->nv;++i) fprintf(f,"%s.e%u",i==1?"":",",i);
        /* Les étiquettes sont bornées par decouper, qui interdit les
           guillemets internes, les barres obliques inverses et les retours. */
        fputs("]\ndef nomEtat : Etat → String\n",f);
        for (unsigned i=1;i<=a->ne;++i) fprintf(f,"  | .s%u => \"%s\"\n",i,a->etats[i]->forme);
        fputs("def nomSignal : Evenement → String\n",f);
        for (unsigned i=1;i<=a->nv;++i) fprintf(f,"  | .e%u => \"%s\"\n",i,a->evenements[i]->forme);
        fputs("end Protocole\n",f);
    }
    return ferror(f) ? 5 : 0;
}

static int compiler_etats(const char *texte, size_t taille, Ligne *formule, FILE *sortie, bool extraire, bool calcul)
{
    if (!texte || !taille || !formule || taille>=LIGNE) return 2;
    Consigne c={0};
    Automate a={0};
    if (!decouper(&c,texte,taille,calcul)) return calcul ? 3 : 2;
    if (calcul) {
        if (!calculatrice(&c,&a)) return 3;
        snprintf(formule->texte,sizeof formule->texte,"?etats %u %u %u",a.ne,a.nr,a.parcours[a.ns]);
        return sortie ? emettre(&a,sortie,extraire) : 0;
    }
    bool fort=false, depart=false, evenements=false;
    for (unsigned i=0;i<c.n && !fort;++i) {
        c.pos=i;
        if (prendre(&c,"->")) fort=true;
        else if (prendre(&c,"початковий стартовий")) fort=prendre(&c,"стан");
        else if (prendre(&c,"у в")) fort=prendre(&c,"стані");
        else if (prendre(&c,"з зі із")) fort=prendre(&c,"стану");
        else if (prendre(&c,"початок починаємо почати спочатку спершу старт стартуємо")) depart=true;
        else if (prendre(&c,"події подій")) evenements=true;
    }
    if (!fort && !depart) return 2;
    if (!analyser(&c,&a)) return fort || (depart && evenements) ? 3 : 2;
    snprintf(formule->texte,sizeof formule->texte,"?etats %u %u %u",a.ne,a.nr,a.parcours[a.ns]);
    return sortie ? emettre(&a,sortie,extraire) : 0;
}

int protocole_etats(const char *texte, size_t taille, Ligne *formule, FILE *sortie, bool calcul)
{
    return compiler_etats(texte,taille,formule,sortie,false,calcul);
}

int decrire_automate(const char *texte, size_t taille, FILE *sortie)
{
    Ligne formule;
    bool calcul;
    size_t debut=debut_protocole(texte,taille,&calcul);
    return compiler_etats(texte+debut,taille-debut,&formule,sortie,true,calcul);
}

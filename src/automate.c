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
    char groupes[4*LIGNE];
    const char *titre;
    unsigned n, pos, utilises;
} Consigne;
typedef struct { unsigned source, evenement, but; } Transition;
typedef struct {
    const Jeton *etats[ETATS+1], *evenements[REGLES+1];
    Transition regles[REGLES];
    unsigned scenario[SIGNAUX], parcours[SIGNAUX+1];
    unsigned ne, nv, nr, ns;
    bool calcul[REGLES+1], demonstration;
    int valeur[REGLES+1];
} Automate;

static bool espace(wchar_t c)
{
    return iswspace(c) || c==0xa0 || c==0x202f;
}

/* Les noms ne servent jamais d’identifiants Lean. Les guillemets autorisent
   les espaces internes. Les retours de ligne séparent les propositions. */
static bool decouper(Consigne *c, const char *texte, size_t taille)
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
        if (!guillemet) {
            if (w==L'×') w='*';
            if (w==L'÷') w='/';
            if (w==L'−') w='-';
            /* La notation de flèche ne doit pas réduire deux signes moins. */
            if (w=='-' && taille && texte[0]=='-' && c->n && (taille<2 || texte[1]!='>')) {
                char debut=c->mots[c->n-1].cle[0];
                if ((debut>='0' && debut<='9') || debut==')') return false;
            }
        }
        bool operateur=w=='*' || w=='/' || (w=='-' && ouvert && original &&
            ((c->texte[original-1]>='0' && c->texte[original-1]<='9') || (taille && *texte=='(')));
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

static bool contient(const char *liste, const char *s)
{
    while (*liste) {
        size_t n=strcspn(liste," ");
        if (!strncmp(s,liste,n) && !s[n]) return true;
        liste+=n+(liste[n]!=0);
    }
    return false;
}

static bool prendre(Consigne *c, const char *liste)
{
    if (c->pos==c->n || c->mots[c->pos].cite || !contient(liste,c->mots[c->pos].cle))
        return false;
    ++c->pos;
    return true;
}

static const Jeton *nom(Consigne *c)
{
    if (c->pos==c->n) return NULL;
    /* Une négation ou une alternative n'est jamais un événement implicite. */
    if (prendre(c,"не ні або чи якщо але та і й то тоді")) return NULL;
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
static bool verbe(Consigne *c, const char *lemmes)
{
    char lu[64];
    if (c->pos==c->n || c->mots[c->pos].cite ||
        !nom_vesum(c->mots[c->pos].cle,'v',lu) || !contient(lemmes,lu)) return false;
    ++c->pos;
    return true;
}

static bool deplacement(Consigne *c)
{
    return prendre(c,"перехід перейти перейдіть переходимо переходить повертаємося") ||
           verbe(c,"перейти переходити повернутися перемкнутися перемикатися");
}

static bool declencheur(Consigne *c)
{
    if (prendre(c,"після при")) { prendre(c,"події сигналу команди введення отримання"); return true; }
    if (prendre(c,"за")) { prendre(c,"подією сигналом"); return true; }
    if (prendre(c,"на")) { prendre(c,"подію сигнал"); return true; }
    if (prendre(c,"отримано отримали отримуємо чуємо чує бачимо бачить отримує приймаємо введено") ||
        verbe(c,"отримати отримувати ввести вводити")) {
        prendre(c,"подію");
        return true;
    }
    if (prendre(c,"надійшла надійшов настає надходить сталася відбулася приходить")) {
        prendre(c,"подія");
        return true;
    }
    return prendre(c,"подія сигнал команда");
}

/* Le titre sert uniquement à rattacher un nom fléchi au même appareil.
   Les guillemets préservent les étiquettes littérales. */
static bool proprietaire(const Consigne *c, unsigned i)
{
    if (!*c->titre || c->mots[i].cite) return false;
    const char *forme=c->mots[i].cle;
    if (!strcmp(forme,c->titre)) return true;
    char lemme[64], titre[64];
    if (!nom_vesum(c->titre,'s',titre) && !nom_vesum(c->titre,'g',titre)) return false;
    for (const char *r="gds";*r;++r)
        if (nom_vesum(forme,*r,lemme) && !strcmp(lemme,titre)) return true;
    return false;
}

static bool sujet(Consigne *c)
{
    unsigned i=c->pos;
    if (i+1>=c->n || !proprietaire(c,i)) return false;
    ++c->pos;
    bool action=deplacement(c) || declencheur(c);
    c->pos=i;
    return action;
}

static bool operation(const char *s)
{
    return strpbrk(s,"+*/()") || (strchr(s,'-') && strpbrk(s,"0123456789")) ||
           strstr(s," плюс ") || strstr(s," мінус ") || strstr(s," помножити на ") ||
           strstr(s," поділити на ") || strstr(s," розділити на ");
}

static bool expression(const Jeton *mot, Expression *arbre, int *valeur)
{
    Ligne ligne;
    return !normaliser_calcul(mot->cle,&ligne) &&
           !analyser_calcul(ligne.texte,UK,arbre) && arbre->n>=3 &&
           !arbre->affirmation && !evaluer_calcul(arbre,valeur);
}

/* Une frontière de rôle termine le groupe, même si les rôles sont inversés.
   La recherche regarde devant sans consommer le prochain marqueur. */
static bool frontiere(Consigne *c)
{
    unsigned i=c->pos;
    bool fin=prendre(c,", і та й то тоді -> з зі із до у в") ||
             prendre(c,changement) || deplacement(c) || declencheur(c) || sujet(c);
    c->pos=i;
    return fin;
}

static const char *joindre(Consigne *c, unsigned debut, bool cle, bool compacte)
{
    char *resultat=c->groupes+c->utilises;
    for (unsigned i=debut;i<c->pos;++i) {
        const Jeton *mot=&c->mots[i];
        const char *s=cle ? mot->cle : mot->forme;
        size_t n=strlen(s);
        if (c->utilises+n+2>sizeof c->groupes) return NULL;
        if (i>debut && !compacte) c->groupes[c->utilises++]=' ';
        memcpy(c->groupes+c->utilises,s,n);
        c->utilises+=(unsigned)n;
    }
    c->groupes[c->utilises++]=0;
    return resultat;
}

static const Jeton *groupe(Consigne *c, bool signal)
{
    if (c->pos==c->n) return NULL;
    unsigned debut=c->pos;
    Jeton *premier=&c->mots[debut];
    if (premier->cite) return nom(c);
    bool chiffres=true, nombre=false;
    while (c->pos<c->n) {
        const char *s=c->mots[c->pos].cle;
        bool lien=signal && c->pos>debut && !strcmp(s,"на") &&
            (!strcmp(c->mots[c->pos-1].cle,"помножити") ||
             !strcmp(c->mots[c->pos-1].cle,"поділити") ||
             !strcmp(c->mots[c->pos-1].cle,"розділити"));
        /* Un rôle peut porter une lettre identique à une préposition. */
        if (!lien && frontiere(c)) {
            if (c->pos!=debut || !contient("в у з",s)) break;
            ++c->pos;
            return premier;
        }
        if (c->mots[c->pos].cite || prendre(c,"не ні або чи але якщо коли крім без окрім тільки лише : = [ ]"))
            return NULL;
        bool entier=strspn(s,"0123456789")==strlen(s);
        if (nombre && entier) return NULL;
        nombre=entier;
        if (strspn(s,"0123456789()+-*/")!=strlen(s)) chiffres=false;
        if (!signal && (strpbrk(s,"+*/()") || !strcmp(s,"-"))) return NULL;
        ++c->pos;
    }
    if (debut==c->pos) return NULL;
    /* Un nom de présentation suivi de son objet exige un génitif.
       Le dictionnaire fournit le complément, sans liste de résultats. */
    if (!signal && c->pos>debut+1 && contient("показу відображення виведення",premier->cle)) {
        const char *objet=c->mots[c->pos-1].cle;
        if (!nom_vesum(objet,'g',NULL) && !nom_vesum(objet,'m',NULL)) return NULL;
    }
    if (debut+1==c->pos) return premier;
    const char *forme=joindre(c,debut,false,signal && chiffres);
    const char *cle=joindre(c,debut,true,signal && chiffres);
    if (!forme || !cle || (!signal && chiffres)) return NULL;
    *premier=(Jeton){forme,cle,false};
    return premier;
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
        /* Le sujet explicite doit désigner le système déclaré. */
        if (sujet(c)) ++c->pos;
        const Jeton **role;
        bool mouvement=prendre(c,changement);
        bool transition=!mouvement && deplacement(c);
        if (mouvement || transition) {
            if (verbe) return false;
            verbe=true;
        }
        if (prendre(c,"зі із з")) {
            prendre(c,"стану режиму");
            role=&r->source;
        } else if (prendre(c,"у в")) {
            if (prendre(c,"стані режимі")) role=&r->source;
            else { prendre(c,"стан режим"); role=&r->but; }
        } else if (prendre(c,"до")) {
            prendre(c,"стану режиму");
            role=&r->but;
        } else if (mouvement && r->signal && !r->source) {
            role=&r->source;
        } else if (mouvement || transition) return false;
        else if (declencheur(c)) role=&r->signal;
        else if (condition && consequence) role=&r->but;
        else if (condition && !r->source) role=&r->source;
        else if (c->pos==debut) role=&r->signal;
        else return false;
        if (*role || !(*role=groupe(c,role==&r->signal))) return false;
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
    if (!r.signal->cite && operation(r.signal->cle)) {
        Expression arbre;
        if (!expression(r.signal,&arbre,&a->valeur[e])) return false;
        a->calcul[e]=true;
    }
    a->regles[a->nr++]=(Transition){s,e,t};
    return true;
}

static bool scenario(Consigne *c, Automate *a)
{
    prendre(c,": - =");
    do {
        if (a->ns==SIGNAUX) return false;
        unsigned e=numero(a->evenements,&a->nv,0,groupe(c,true));
        if (!e) return false;
        unsigned i=a->ns++;
        a->scenario[i]=e;
        a->parcours[i+1]=avancer(a,a->parcours[i],e);
    } while (prendre(c,", і й та ->"));
    return c->pos==c->n;
}

static bool initial(Consigne *c)
{
    if (prendre(c,"початковий стартовий вихідний")) return prendre(c,"стан режим");
    if (prendre(c,"стан режим")) return prendre(c,"початковий стартовий");
    if (prendre(c,"на")) return prendre(c,"початку старті") && prendre(c,"стан режим");
    if (!prendre(c,"починаємо почати початок спочатку старт стартуємо спершу розпочинаємо")) return false;
    if (prendre(c,"у в")) prendre(c,"стані режимі");
    else if (prendre(c,"з зі із")) prendre(c,"стану режиму");
    else prendre(c,"стан режим");
    return true;
}

static bool sequence(Consigne *c)
{
    prendre(c,"вхідні");
    if (prendre(c,"події сигнали сценарій")) return true;
    return prendre(c,"послідовність список порядок") && prendre(c,"подій сигналів");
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
            if (c->pos+1<c->n && proprietaire(c,c->pos)) ++c->pos;
            prendre(c,": - = це дорівнює");
            a->parcours[0]=numero(a->etats,&a->ne,ETATS,groupe(c,false));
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
    if (!suite.fin) {
        /* Montrer le calcul seulement quand la trace est univoque. */
        if (a->nr==1 && a->calcul[a->regles[0].evenement]) {
            if (a->regles[0].source!=a->parcours[0]) return false;
            a->demonstration=true;
            a->scenario[a->ns++]=a->regles[0].evenement;
            a->parcours[1]=a->regles[0].but;
        }
        return true;
    }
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
    if (a->demonstration)
        fputs("\n-- Exemple d'exécution de l'unique règle de calcul.\n",f);
    fputs("\ndef scenario : List Evenement := [",f);
    for (unsigned i=0;i<a->ns;++i) fprintf(f,"%s.e%u",i?", ":"",a->scenario[i]);
    fputs("]\n\n-- La trace inclut le départ et chaque étape, y compris les rejets.\n"
          "def parcours := (scenario.scanl avancer (some .s1)).map numero\n"
          "theorem traceVerifiee : parcours = [",f);
    for (unsigned i=0;i<=a->ns;++i) fprintf(f,"%s%u",i?", ":"",a->parcours[i]);
    fputs("] := by decide +kernel\n\n",f);
    bool calcul=false;
    for (unsigned i=1;i<=a->nv;++i) {
        if (!a->calcul[i]) continue;
        Expression arbre;
        int valeur;
        if (!expression(a->evenements[i],&arbre,&valeur) || valeur!=a->valeur[i]) return 3;
        fprintf(f,"namespace Signal%u\n",i);
        produire_calcul_uk(f,&arbre,valeur);
        fprintf(f,"end Signal%u\n",i);
        calcul=true;
    }
    if (calcul) {
        fputs("\ndef resultatSignal : Evenement → Option Int\n",f);
        for (unsigned i=1;i<=a->nv;++i) {
            fprintf(f,"  | .e%u => ",i);
            if (a->calcul[i]) fprintf(f,"some (Signal%u.Calcul.ukrainien : Int)\n",i);
            else fputs("none\n",f);
        }
        fputs("def afficher (s : Etat) (e : Evenement) : Option Int :=\n"
              "  (transition s e).bind (fun _ => resultatSignal e)\n"
              "theorem rejetAffichage (s : Etat) (e : Evenement) (h : transition s e = none) :\n"
              "    afficher s e = none := by simp [afficher, h]\n"
              "def valeurAffichee := scenario.reverse.head?.bind fun e =>\n"
              "  (jouer (some .s1) scenario.dropLast).bind fun s => afficher s e\n",f);
    } else if (extraire) {
        fputs("def afficher (_ : Etat) (_ : Evenement) : Option Int := none\n",f);
    }
    unsigned dernier=a->ns ? a->scenario[a->ns-1] : 0;
    if (a->parcours[a->ns] && a->calcul[dernier]) {
        fprintf(f,"theorem affichageVerifie : valeurAffichee = some (%d : Int) := by decide +kernel\n"
                  "def solution := valeurAffichee.getD 0\n"
                  "theorem resultat : solution = %d := by decide +kernel\n",a->valeur[dernier],a->valeur[dernier]);
    } else {
        if (calcul) fputs("theorem aucunAffichage : valeurAffichee = none := by decide +kernel\n",f);
        fprintf(f,"def solution := numero (jouer (some .s1) scenario)\n"
                  "theorem resultat : solution = %u := by decide +kernel\n",a->parcours[a->ns]);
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

static int compiler_etats(const char *texte, size_t taille, Ligne *formule, FILE *sortie, bool extraire, const char *titre)
{
    if (!texte || !taille || !formule || taille>=LIGNE) return 2;
    Consigne c={.titre=titre};
    Automate a={0};
    if (!decouper(&c,texte,taille)) return 2;
    bool fort=false, depart=false, evenements=false;
    for (unsigned i=0;i<c.n && !fort;++i) {
        c.pos=i;
        if (prendre(&c,"->")) fort=true;
        else if (prendre(&c,"початковий стартовий вихідний")) fort=prendre(&c,"стан режим");
        else if (prendre(&c,"стан режим")) fort=prendre(&c,"початковий стартовий");
        else if (prendre(&c,"у в")) fort=prendre(&c,"стані режимі");
        else if (prendre(&c,"з зі із")) fort=prendre(&c,"стану");
        else if (prendre(&c,"початок починаємо почати спочатку спершу старт стартуємо розпочинаємо")) depart=true;
        else if (prendre(&c,"події подій")) evenements=true;
    }
    if (!fort && !depart) return 2;
    if (!analyser(&c,&a)) return fort || (depart && evenements) ? 3 : 2;
    snprintf(formule->texte,sizeof formule->texte,"?etats %u %u %u",a.ne,a.nr,a.parcours[a.ns]);
    return sortie ? emettre(&a,sortie,extraire) : 0;
}

int protocole_etats(const char *texte, size_t taille, Ligne *formule, FILE *sortie, const char *titre)
{
    return compiler_etats(texte,taille,formule,sortie,false,titre);
}

int decrire_automate(const char *texte, size_t taille, FILE *sortie)
{
    Ligne formule;
    char titre[LONGUEUR];
    size_t debut=debut_protocole(texte,taille,titre);
    return compiler_etats(texte+debut,taille-debut,&formule,sortie,true,titre);
}

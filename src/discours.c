/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "discours.h"
#include "noms.h"
#include "inference.h"
#include "ir_comparer.h"
#include "classes.h"
#include "dependances.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Chaque argument conserve sa forme pour ne pas assimiler deux nombres,
   deux temps ou deux prépositions au seul motif que le lemme coïncide. */

typedef enum { SUJET, OBJET, LIEU, GENITIF, INSTRUMENT, DATIF, CIRCONSTANCE, INFINITIF, ALTERNATIVE, INCONNU } Role;
typedef struct {
    char forme[64], lemme[64], preposition[16], tete[64];
    Role role;
    bool sujet, objet, prenom, groupe;
} Argument;

typedef struct {
    unsigned debut, fin, n;
    Emploi emploi;
    Role cible;
    bool question, negatif, incertain, quantifie;
    bool anime, direction, origine, reprise, elliptique, concurrence, implicite;
    char verbe[64], forme[64], filtre[64];
    Argument args[MOTS_PHRASE];
} Clause;

static bool est(const char *s, const char *liste)
{
    return mot_parmi(s,liste);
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
    /* Les noms de lieux ne participent jamais au comptage. Le cas est
       imposé par la préposition, y compris pour un homonyme de prénom. */
    if (est(p,"із з зі до від біля") && analyser(a->forme,'X',a->lemme)) return GENITIF;
    if (est(p,"у в на") && (analyser(a->forme,'Y',a->lemme) ||
        analyser(a->forme,'Z',a->lemme))) return LIEU;
    if (est(p,"у в на при по") &&
        (analyser(a->forme,'l',a->lemme) || analyser(a->forme,'r',a->lemme))) return LIEU;
    if (est(p,"із з зі до від для без біля після") &&
        (analyser(a->forme,'g',a->lemme) || analyser(a->forme,'m',a->lemme)))
        return GENITIF;
    if (((!*p && !nom_vesum(a->forme,'q',NULL)) ||
         est(p,"із з зі над під перед між за")) && analyser(a->forme,'i',a->lemme))
        return INSTRUMENT;
    if (est(p,"у в на за під про через") && analyser(a->forme,'z',a->lemme))
        return LIEU;
    return INCONNU;
}

/* Une étiquette explicite ou un identifiant alphanumérique peut nommer
   une entité inconnue du dictionnaire. Elle ne fournit aucun fait. */
static bool etiquette(const char *s)
{
    if (!strncmp(s,"«",strlen("«"))) return true;
    return *s && !strchr("0123456789",*s) && strpbrk(s,"0123456789");
}

static void relever(Argument *a)
{
    a->role=complement(a);
    /* Sans préposition, deux lemmes peuvent donner respectivement un
       instrumental et un accusatif. Aucun des deux cas ne s’impose. */
    if (a->role==INSTRUMENT && !*a->preposition && nom_vesum(a->forme,'z',NULL)) {
        a->role=INCONNU;
        *a->lemme=0;
        return;
    }
    if (a->role!=INCONNU || *a->preposition) return;
    if (est(a->forme,"я ми ти ви він вона воно вони хтось щось")) {
        strcpy(a->lemme,a->forme);
        a->role=ALTERNATIVE;
        a->sujet=true;
        return;
    }
    if (etiquette(a->forme)) {
        strcpy(a->lemme,a->forme);
        a->role=ALTERNATIVE;
        a->sujet=a->objet=true;
        return;
    }
    a->prenom=analyser(a->forme,'n',a->lemme);
    a->sujet=a->prenom || analyser(a->forme,'q',a->lemme);
    char objet[64];
    if (analyser(a->forme,'z',objet)) {
        /* Un prénom au nominatif peut coïncider avec la flexion d'un
           autre prénom. Conserver les deux lectures en cas de concurrence. */
        a->objet=true;
        if (!a->sujet) strcpy(a->lemme,objet);
    }
    if (!a->sujet && !a->objet) {
        if (analyser(a->forme,'d',a->lemme)) a->role=DATIF;
        else if (analyser(a->forme,'b',a->lemme)) a->role=CIRCONSTANCE;
        else if (analyser(a->forme,'g',a->lemme) || analyser(a->forme,'m',a->lemme))
            a->objet=true;
    }
    if (a->sujet || a->objet) a->role=ALTERNATIVE;
}

/* Essayer chaque sujet compatible avec les cas relevés. Un seul objet
   direct est admis. Une égalité entre deux lectures reste visible. */
static void attribuer(Clause *c)
{
    unsigned solutions=0, sujet=0, destinataire=c->n;
    unsigned places=0;
    for (unsigned i=0;i<c->n;++i)
        if (c->args[i].role==ALTERNATIVE) ++places;
    /* Compter aussi la place vide de « що » ou « кого ». Le troisième
       argument doit être au datif, même dans une question inversée. */
    if (places+(c->cible==OBJET)==3) {
        for (unsigned i=0;i<c->n;++i) {
            if (c->args[i].role!=ALTERNATIVE || !nom_vesum(c->args[i].forme,'d',NULL))
                continue;
            if (destinataire!=c->n) { c->incertain=true; return; }
            destinataire=i;
        }
        if (destinataire!=c->n) {
            Argument *a=c->args+destinataire;
            if (!analyser(a->forme,'d',a->lemme)) { c->incertain=true; return; }
            a->role=DATIF;
            a->sujet=a->objet=false;
        }
    }
    for (unsigned i=0;i<c->n;++i) {
        if (!c->args[i].sujet || (c->quantifie && i)) continue;
        /* Pour deux groupes en concurrence, accorder le verbe avec
           la tête du sujet, indépendamment de sa position. */
        const Argument *candidat=c->args+i;
        if ((candidat->groupe || (places>=2 && candidat->objet)) && !candidat->prenom) {
            const char *dernier=strrchr(candidat->forme,' ');
            const char *tete=*candidat->tete?candidat->tete:dernier?dernier+1:candidat->forme;
            if (!accord_sujet(tete,flexion_verbe(c->forme))) continue;
        }
        unsigned objets=0;
        bool possible=true;
        for (unsigned j=0;j<c->n;++j) {
            Argument *a=c->args+j;
            if (j==i || a->role!=ALTERNATIVE) continue;
            if (!a->objet || ++objets>1) possible=false;
        }
        if (possible) {
            /* Un prénom au nominatif lève la concurrence avec un nom
               commun inanimé. Ne jamais permuter deux candidats égaux. */
            if (solutions && c->args[sujet].prenom!=c->args[i].prenom) {
                if (!c->args[i].prenom) continue;
                solutions=0;
            }
            ++solutions;
            sujet=i;
        }
    }
    if (solutions!=1) {
        c->concurrence=!c->incertain && !c->question && solutions==2 && c->n==2 &&
                       strcmp(c->args[0].forme,c->args[1].forme)!=0;
        c->incertain=true;
        return;
    }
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

static bool preposition(const char *s)
{
    return est(s,"у в на при по із з зі до від для без біля після над під перед між за про через");
}

/* Parmi les homographes, préférer le verbe qui ne peut pas être un nom.
   Deux candidats de même rang ne donnent aucun verbe certain. */
static bool verbal(const char *s, char lemme[64])
{
    return analyser(s,'v',lemme) || analyser(s,'h',lemme);
}

static unsigned choisir_verbe(const Mots *p)
{
    unsigned poids=0, meilleur=p->n;
    for (unsigned i=0;i<p->n;++i) {
        const char *s=p->mot[i];
        char lemme[64];
        if ((i && preposition(p->mot[i-1])) || !verbal(s,lemme)) continue;
        char nom[64];
        if (i+1<p->n && (accord_epithete(s,p->mot[i+1],'q',nom) ||
                         accord_epithete(s,p->mot[i+1],'z',nom))) continue;
        unsigned rang=flexion_verbe(s)==VERBE_INFINITIF ? 1 :
                      nom_vesum(s,'q',NULL) || nom_vesum(s,'z',NULL) ? 2 : 3;
        if (rang>poids) { meilleur=i; poids=rang; }
        else if (rang==poids) meilleur=p->n;
    }
    return meilleur;
}

/* Chercher une tête commune à une ou deux épithètes contiguës.
   Conserver la forme entière pour ne pas confondre deux objets
   de même nature. Un désaccord interdit la lecture composée. */
static unsigned groupe(Argument *a, const Mots *p, unsigned i, unsigned v)
{
    for (unsigned n=2;n>0;--n) {
        if (i+n>=p->n || (i<v && v<=i+n)) continue;
        const char *nom=p->mot[i+n];
        char sujet[64], objet[64];
        bool s=true, o=true;
        size_t longueur=strlen(nom);
        for (unsigned j=i;j<i+n;++j) {
            const char *adj=p->mot[j];
            longueur+=strlen(adj)+1;
            s=s && accord_epithete(adj,nom,'q',sujet);
            o=o && accord_epithete(adj,nom,'z',objet);
            if (!s && !o) break;
        }
        if ((!s && !o) || longueur>=sizeof a->forme || (s && o && strcmp(sujet,objet))) continue;
        a->sujet=s;
        a->objet=o;
        a->groupe=true;
        a->role=ALTERNATIVE;
        strcpy(a->lemme,s?sujet:objet);
        for (unsigned j=i+1;j<=i+n;++j) {
            strcat(a->forme," ");
            strcat(a->forme,p->mot[j]);
        }
        return n;
    }
    return 0;
}

/* Le génitif pluriel sans autre cas possible peut compléter un nom
   d'objet. Conserver les deux formes dans la clé de la relation afin
   de distinguer, par exemple, deux collections de nature différente. */
static bool complement_nom(Argument *a, const Mots *m, unsigned i, unsigned v)
{
    if (!a->objet || a->prenom || i+1>=m->n || i+1==v ||
        !nom_vesum(a->lemme,'o',NULL)) return false;
    const char *s=m->mot[i+1];
    if (!nom_vesum(s,'m',NULL) || nom_vesum(s,'q',NULL) || nom_vesum(s,'z',NULL) ||
        nom_vesum(s,'n',NULL) || nom_vesum(s,'d',NULL) || nom_vesum(s,'g',NULL) ||
        nom_vesum(s,'i',NULL) || nom_vesum(s,'v',NULL) || nom_vesum(s,'b',NULL) ||
        strlen(a->forme)+strlen(s)+2>sizeof a->forme) return false;
    /* La flexion et les questions portent toujours sur le premier nom. */
    strcpy(a->tete,m->mot[i]);
    strcat(a->forme," ");
    strcat(a->forme,s);
    return true;
}

static void interpreter(Clause *c, const Mots *p)
{
    const char *prep="";
    unsigned v=choisir_verbe(p);
    c->incertain=p->incomplet || (c->question && c->emploi!=LIBRE) || v==p->n;
    if (v<p->n) {
        strcpy(c->forme,p->mot[v]);
        verbal(c->forme,c->verbe);
        c->negatif=v && est(p->mot[v-1],"не");
    }
    unsigned infinitifs=0;
    for (unsigned i=0;i<p->n;++i) {
        const char *s=p->mot[i];
        if (i==v || (c->negatif && i+1==v)) continue;
        if (est(s,"якщо то тоді не")) c->incertain=true;
        if (!*prep && preposition(s)) { prep=s; continue; }
        Argument *a=c->args+c->n++;
        strcpy(a->forme,s);
        /* Garder le nombre dans un complément au locatif. Sa valeur
           fait partie du contexte, sans préjuger du lieu ni de la date. */
        if (i+1<p->n && i+1!=v && est(prep,"у в на при по") &&
            strspn(s,"0123456789")==strlen(s) &&
            strlen(s)+strlen(p->mot[i+1])+2<=sizeof a->forme &&
            (analyser(p->mot[i+1],'l',a->lemme) || analyser(p->mot[i+1],'r',a->lemme))) {
            strcat(a->forme," ");
            strcat(a->forme,p->mot[++i]);
            strcpy(a->preposition,prep);
            a->role=CIRCONSTANCE;
            prep="";
            continue;
        }
        if (i+1<p->n && (!*prep || est(prep,"у в на за під про через"))) {
            unsigned n=groupe(a,p,i,v);
            if (n) {
                if (*prep) {
                    if (!a->objet) c->incertain=true;
                    a->role=LIEU;
                    a->sujet=a->objet=false;
                    strcpy(a->preposition,prep);
                    prep="";
                }
                i+=n;
                if (a->role==ALTERNATIVE && !c->negatif && complement_nom(a,p,i,v)) ++i;
                continue;
            }
        }
        strcpy(a->preposition,prep);
        prep="";
        relever(a);
        if (!c->negatif && a->role==ALTERNATIVE && complement_nom(a,p,i,v)) { ++i; continue; }
        if (c->negatif && a->role==DATIF && analyser(s,'g',a->lemme)) {
            a->role=ALTERNATIVE;
            a->objet=true;
        }
        if (a->role==INCONNU && !*a->preposition && analyser(s,'v',a->lemme) &&
            flexion_verbe(s)==VERBE_INFINITIF && !infinitifs++) a->role=INFINITIF;
        /* Dans un groupe nommé, le nom donne le cas et l'étiquette
           distingue deux membres de la même classe. */
        if (i+1<p->n && i+1!=v && etiquette(p->mot[i+1]) && !etiquette(s) &&
            (a->sujet || a->objet || a->role==LIEU || a->role==GENITIF)) {
            const char *id=p->mot[++i];
            if (strlen(s)+strlen(id)+2>sizeof a->forme) c->incertain=true;
            else {
                strcat(a->forme," ");
                strcat(a->forme,id);
                strcpy(a->lemme,a->forme);
            }
        }
        if (a->role==INCONNU) c->incertain=true;
    }
    if (*prep) c->incertain=true;
    /* Un verbe personnel au présent ou au futur peut porter son propre
       sujet. Ne jamais en inventer au passé, à l'impératif ou dans une règle. */
    const char *personne=personne_verbe(c->forme);
    if (personne && !c->incertain && c->emploi==LIBRE && !c->quantifie) {
        bool explicite=false;
        for (unsigned i=0;i<c->n;++i) {
            Argument *a=c->args+i;
            if (!a->sujet) continue;
            if (!strcmp(a->forme,personne)) explicite=true;
            else if (!a->objet || a->prenom) c->incertain=true;
        }
        if (!c->incertain && !explicite && c->n<MOTS_PHRASE) {
            Argument *a=c->args+c->n++;
            strcpy(a->forme,personne);
            relever(a);
            c->implicite=true;
        }
    }
    attribuer(c);
    if (!c->incertain) qsort(c->args,c->n,sizeof *c->args,ordre);
}

/* Le dictionnaire donne les lectures possibles. L'identité de la personne,
   le temps du verbe et les compléments restent distincts. */
static bool nommer(const Mots *m, Clause *c, Proposition *p)
{
    Classe classe;
    if (m->incomplet || !lire_classe(m->mot,m->n,&classe)) return false;
    if (classe.universel && (c->emploi!=LIBRE || c->question)) return false;
    p->variable=classe.universel;
    if (p->variable) snprintf(p->classe,sizeof p->classe,"C %s",classe.sujet);
    else strcpy(p->sujet,classe.forme);
    snprintf(p->predicat,sizeof p->predicat,"%c %s",
             classe.type==MEMBRE?'C':'V',classe.predicat);
    p->negatif=c->negatif=classe.negatif;
    strcpy(c->verbe,classe.type==MEMBRE?"бути":classe.predicat);
    strcpy(c->forme,c->verbe);
    if (classe.type==ACTIVITE) {
        unsigned v=choisir_verbe(m);
        if (v<m->n) strcpy(c->forme,m->mot[v]);
    }
    c->n=1;
    c->args[0].role=SUJET;
    strcpy(c->args[0].forme,classe.forme);
    strcpy(c->args[0].lemme,classe.sujet);
    if (classe.type==MEMBRE) {
        c->n=2;
        c->args[1].role=OBJET;
        strcpy(c->args[1].forme,classe.predicat);
        strcpy(c->args[1].lemme,classe.predicat);
    }
    return true;
}

/* L'attribut peut précéder ou suivre le groupe nominal. Les participes
   impersonnels régissent un accusatif. Les adjectifs ont un sujet. */
static bool qualifier(const Mots *m, Clause *c, Proposition *p)
{
    if (m->n<2 || m->n>4 || m->incomplet) return false;
    unsigned lectures=0;
    for (unsigned inverse=0;inverse<2;++inverse) {
        unsigned i=inverse?0:1, j=inverse?m->n-1:0;
        bool neg=est(m->mot[i],"не");
        if (neg) ++i;
        bool copule=i<m->n && est(m->mot[i],"є");
        if (copule) ++i;
        if (i+1+inverse!=m->n) continue;
        const char *s=m->mot[j], *a=m->mot[i];
        char nom[64], qualite[64];
        bool imp=analyser(a,'t',qualite);
        if (!imp && !analyser(a,'j',qualite)) continue;
        /* Sans copule, rester cohérent avec le verbe au passé retenu
           pour le groupe développé et pour sa reprise pronominale. */
        if (!imp && !copule && nom_vesum(a,'k',NULL)) continue;
        if (!imp && est(s,"хтось щось він вона воно")) strcpy(nom,s);
        else if (!analyser(s,imp?'z':'q',nom) && (imp || !analyser(s,'n',nom))) continue;
        ++lectures;
        strcpy(c->verbe,imp?qualite:"бути");
        strcpy(c->forme,a);
        c->n=1;
        c->args[0].role=imp?OBJET:SUJET;
        strcpy(c->args[0].lemme,nom);
        strcpy(c->args[0].forme,s);
        strcpy(p->sujet,s);
        snprintf(p->predicat,sizeof p->predicat,"%c %s",imp?'T':'A',imp?a:qualite);
        p->negatif=c->negatif=neg;
    }
    if (lectures==1) return true;
    if (lectures) {
        *c=(Clause){.debut=c->debut,.fin=c->fin,.question=c->question,.emploi=c->emploi};
        *p=(Proposition){.phrase=p->phrase,.question=p->question,.emploi=p->emploi};
    }
    return false;
}

/* Deux suites inconnues peuvent désigner le même énoncé littéral. Ne
   permuter aucun de leurs termes et ne leur attribuer aucun sens externe. */
static void citer_mots(Clause *c, Proposition *p, const Mots *m)
{
    if (m->incomplet || !m->n) return;
    strcpy(p->predicat,"L");
    for (unsigned i=0;i<m->n;++i) {
        strcat(p->predicat," ");
        strcat(p->predicat,m->mot[i]);
    }
    p->litteral=true;
    p->negatif=c->negatif=false;
}

/* Une locution non analysée peut rester un prédicat opaque. Seul le
   sujet initial est substituable. Le reste est comparé mot pour mot. */
static bool locution(Clause *c, Proposition *p, const Mots *m, bool *variable)
{
    if (m->incomplet || m->n<2 || (c->question && c->emploi!=LIBRE)) return false;
    unsigned debut=0, sujet=0;
    /* Dans une interrogation inversée, un prénom au nominatif peut
       suivre le prédicat. Garder les autres mots dans leur ordre. */
    unsigned v=est(m->mot[0],"не")?1:0;
    if (c->question && v+1<m->n && nom_vesum(m->mot[v+1],'n',NULL) &&
        !nom_vesum(m->mot[v],'n',NULL) && !nom_vesum(m->mot[v],'q',NULL)) {
        sujet=v+1;
        debut=v;
    } else {
        debut=est(m->mot[1],"не")?2:1;
    }
    const char *s=m->mot[sujet];
    bool lie=(c->emploi==CONDITION && est(s,"хтось щось")) ||
             (*variable && est(s,"він вона воно той та"));
    if (!lie && !nom_vesum(s,'n',NULL) && !nom_vesum(s,'q',NULL)) return false;
    bool neg=sujet?debut==1:debut==2;
    if (debut==m->n || (neg && est(m->mot[debut],"тільки лише просто завжди кожен всі усі")))
        return false;
    for (unsigned i=debut;i<m->n;++i)
        if (est(m->mot[i],"не якщо або чи жоден")) return false;
    if (lie) *variable=p->variable=true;
    else strcpy(p->sujet,s);
    strcpy(p->predicat,"L");
    for (unsigned i=debut;i<m->n;++i) {
        if (i==sujet) continue;
        strcat(p->predicat," ");
        strcat(p->predicat,m->mot[i]);
    }
    p->litteral=true;
    p->negatif=c->negatif=neg;
    return true;
}

/* Le sujet de « якщо хтось ... » devient une variable. Une occurrence
   pronominale dans la même règle reprend cette variable. */
static void relation(Clause *c, Proposition *p, const Mots *m, bool *variable)
{
    p->question=c->question;
    p->emploi=c->emploi;
    /* Une question à compléter exige le verbe fléchi et ses arguments.
       Une appartenance de classe ne fournit pas ces informations. */
    bool simple=(c->cible==SUJET || c->cible==INCONNU) && (qualifier(m,c,p) || nommer(m,c,p));
    if (!simple) interpreter(c,m);
    if (c->incertain) {
        /* Quand les deux arguments sont ambigus, seul un déplacement du
           verbe est toléré. L'ordre des noms reste significatif. */
        const Argument *a=c->args;
        if (!m->incomplet && *c->forme && c->n==2 && m->n==3u+c->negatif &&
            a[0].sujet && a[0].objet && a[1].sujet && a[1].objet) {
            snprintf(p->predicat,sizeof p->predicat,"R %.63s %.63s %.63s",
                     c->forme,a[0].forme,a[1].forme);
            p->litteral=true;
            p->negatif=c->negatif;
            return;
        }
        if (!locution(c,p,m,variable)) citer_mots(c,p,m);
        p->incertain=!p->litteral;
        return;
    }
    if (p->variable) return;
    const char *sujet=c->args[0].forme;
    if (c->emploi==CONDITION && est(sujet,"хтось щось")) {
        p->variable=true;
        *variable=true;
    } else if (*variable && est(sujet,"він вона воно той та")) p->variable=true;
    if (p->variable) *p->sujet=0;
    else strcpy(p->sujet,sujet);
    if (simple) return;
    char lemme[64];
    bool present=classe_present(c->forme,false,lemme) || classe_present(c->forme,true,lemme);
    if (est(c->forme,"має мають") && c->n>1 && c->args[1].role==OBJET)
        strcpy(p->predicat,"P мати");
    else snprintf(p->predicat,sizeof p->predicat,"%c %s",present?'V':'F',present?lemme:c->forme);
    p->negatif=c->negatif;
    if (analyser(c->forme,'k',lemme))
        snprintf(p->predicat,sizeof p->predicat,"K %s",lemme);
    for (unsigned i=1;i<c->n;++i) {
        const Argument *a=c->args+i;
        size_t k=strlen(p->predicat);
        const char *prep=est(a->preposition,"у в")?"у":a->preposition;
        /* Après négation, un génitif singulier peut remplacer l'accusatif.
           Conserver la forme plurielle pour ne pas en faire un singulier. */
        const char *forme=a->forme;
        char objet[64];
        if (a->role==OBJET) {
            /* Convention du fragment. Après « не », lire d'abord le
               génitif. Un génitif pluriel garde sa marque de nombre. */
            if (p->negatif && analyser(forme,'g',objet)) forme=objet;
            else if (analyser(forme,'f',objet) ||
                     (p->negatif && analyser(forme,'m',objet))) {
                prep="pl";
                forme=objet;
            } else if (analyser(forme,'s',objet)) forme=objet;
        }
        int n=snprintf(p->predicat+k,sizeof p->predicat-k," %u %s %s",a->role,prep,forme);
        if (n<0 || (size_t)n>=sizeof p->predicat-k) { p->incertain=true; return; }
    }
}

static void normaliser(Clause *c, Proposition *p, const Mots *m, bool *variable)
{
    if (m->incomplet || m->n<3) { relation(c,p,m,variable); return; }
    bool tous=est(m->mot[0],"усі всі жодні");
    bool chaque=est(m->mot[0],"кожен кожний кожна кожне жоден жодна жодне жодний");
    bool aucun=est(m->mot[0],"жодні жоден жодна жодне жодний");
    bool regle=(tous || chaque) && c->emploi==LIBRE && !c->question;
    p->emploi=c->emploi;
    p->question=c->question;
    if (regle && nommer(m,c,p)) return;
    unsigned pos=est(m->mot[0],"є")?1:0;
    if (c->question && m->n>=3 && est(m->mot[1],"цей ця ці це")) pos=1;
    bool demonstratif=est(m->mot[pos],"цей ця ці це");
    char nom[64];
    if ((!regle && !demonstratif) || !analyser(m->mot[pos+1],'q',nom) ||
        (regle && !nom_vesum(m->mot[1],tous?'f':'s',NULL))) {
        relation(c,p,m,variable);
        return;
    }
    Mots reste={.n=m->n-1};
    for (unsigned i=0;i<reste.n;++i) strcpy(reste.mot[i],m->mot[i+(i>=pos)]);
    c->quantifie=regle;
    relation(c,p,&reste,variable);
    /* Le quantificateur porte sur le sujet, jamais sur un objet homonyme. */
    if (p->incertain || p->litteral || strcmp(p->sujet,m->mot[pos+1]) ||
        (regle && c->n>1 && !strcmp(c->args[1].forme,m->mot[2]) &&
         nom_vesum(m->mot[2],'g',NULL)) ||
        (aucun && !p->negatif) || c->args[0].role!=SUJET) {
        *p=(Proposition){.phrase=p->phrase,.question=c->question,.emploi=c->emploi};
        citer_mots(c,p,m);
        c->incertain=true;
    } else if (regle) {
        p->variable=true;
        *p->sujet=0;
        snprintf(p->classe,sizeof p->classe,"C %s",nom);
    } else {
        /* Le démonstratif fait partie de l'identité de son référent. */
        if (strlen(m->mot[pos])+strlen(m->mot[pos+1])+2>sizeof p->sujet) p->incertain=true;
        else { strcpy(p->sujet,m->mot[pos]); strcat(p->sujet," "); strcat(p->sujet,m->mot[pos+1]); }
    }
}

typedef struct {
    Clause *clauses;
    Proposition *texte;
    unsigned n, phrase;
    bool partiel, variable;
    Groupe groupes[CLAUSES];
    unsigned ng;
    Dependances dependances;
} Lecture;

/* Lecture locale indépendante des règles. Conserver les positions
   originales, sans attribuer de verbe ni créer de proposition. */
static void relever_groupe(Lecture *l, Mots *m, unsigned fin)
{
    if (m->n<2 || l->ng==CLAUSES) return;
    unsigned i=m->n-2;
    if (l->ng && l->groupes[l->ng-1].fin>m->debut[i]) return;
    Groupe g={.debut=m->debut[i],.fin=fin};
    char objet[64];
    g.nominatif=accord_epithete(m->mot[i],m->mot[i+1],'q',g.lemme);
    g.accusatif=accord_epithete(m->mot[i],m->mot[i+1],'z',objet);
    if (!g.nominatif && !g.accusatif) return;
    if (g.nominatif && g.accusatif && strcmp(g.lemme,objet)) return;
    if (!g.nominatif) strcpy(g.lemme,objet);
    m->groupes[i+1]=&l->groupes[l->ng];
    l->groupes[l->ng++]=g;
}

/* Un groupe nominal ou un complément coordonné ne suffit pas pour créer
   deux faits. Exiger un prédicat de chaque côté de la liaison. */
static bool predication(const Mots *m, unsigned a, unsigned b)
{
    if (b>=a+2 && est(m->mot[a],"хтось щось він вона воно")) return true;
    for (unsigned i=a;i<b;++i)
        if (nom_vesum(m->mot[i],'v',NULL) || nom_vesum(m->mot[i],'h',NULL) ||
            nom_vesum(m->mot[i],'j',NULL) || est(m->mot[i],"— – - немає є")) return true;
    return false;
}

/* Une possession affirmative se distribue sur ses objets coordonnés.
   Une négation ou un verbe collectif imposerait une autre portée. */
static bool possession(Lecture *l, const Mots *m, unsigned a, unsigned debut,
                       unsigned fin, Emploi emploi)
{
    if (m->n<a+5 || (m->n-a)%2==0 || !est(m->mot[a+1],"має мають")) return false;
    for (unsigned i=a+2;i<m->n;++i) {
        if ((i-a)%2 ? !est(m->mot[i],"і й та") : !nom_vesum(m->mot[i],'z',NULL))
            return false;
    }
    for (unsigned i=a+2;i<m->n;i+=2) {
        if (l->n==CLAUSES) { l->partiel=true; return true; }
        Clause *c=l->clauses+l->n;
        Proposition *p=l->texte+l->n++;
        *c=(Clause){.debut=debut,.fin=fin,.emploi=emploi};
        p->phrase=l->phrase;
        Mots extrait={.n=3};
        strcpy(extrait.mot[0],m->mot[a]);
        strcpy(extrait.mot[1],m->mot[a+1]);
        strcpy(extrait.mot[2],m->mot[i]);
        normaliser(c,p,&extrait,&l->variable);
    }
    return true;
}

/* Le mot interrogatif indique la place à remplir. Les autres arguments
   sont analysés comme dans une déclaration, quel que soit leur ordre. */
static Role place(const char *mot)
{
    if (est(mot,"що кого")) return OBJET;
    if (est(mot,"де куди")) return LIEU;
    if (est(mot,"звідки")) return GENITIF;
    if (est(mot,"кому")) return DATIF;
    if (est(mot,"чим")) return INSTRUMENT;
    return INCONNU;
}

/* Essayer le rôle manquant sans enlever un autre argument. Le même
   accord tranche la question et la proposition dont dépend la réponse. */
static Role place_groupe(const Mots *m, unsigned i)
{
    Mots reste={0};
    char nom[64];
    const char *adj=m->mot[i], *tete=m->mot[i+1];
    for (unsigned j=0;j<m->n;++j)
        if (j!=i && j!=i+1) strcpy(reste.mot[reste.n++],m->mot[j]);
    unsigned v=choisir_verbe(&reste);
    if (v==reste.n) return INCONNU;
    bool sujet=accord_epithete(adj,tete,'!',nom) &&
               accord_sujet(tete,flexion_verbe(reste.mot[v]));
    bool objet=accord_epithete(adj,tete,'?',nom);
    if (sujet && objet) {
        Clause essai={.question=true,.cible=OBJET};
        interpreter(&essai,&reste);
        objet=!essai.incertain && essai.n>0 && essai.args[0].role==SUJET &&
              (essai.n<2 || essai.args[1].role!=OBJET);
        /* Même priorité que dans attribuer pour le prénom au nominatif. */
        if (objet && essai.args[0].prenom) return OBJET;
        strcpy(reste.mot[reste.n++],"хтось");
        essai=(Clause){.question=true,.cible=SUJET};
        interpreter(&essai,&reste);
        sujet=!essai.incertain && essai.n>0 && !strcmp(essai.args[0].forme,"хтось");
    }
    if (sujet==objet) return INCONNU;
    return sujet?SUJET:OBJET;
}

/* Une seule place interrogative peut être déplacée. Garder la portée
   des coordinations et ne jamais détacher un mot de sa préposition. */
static void deplacer_question(Mots *m)
{
    if (m->incomplet || m->n<2 || est(m->mot[0],"чи")) return;
    unsigned cible=m->n;
    for (unsigned i=0;i<m->n;++i) {
        const char *mot=m->mot[i];
        bool epithete=nom_vesum(mot,'?',NULL) || nom_vesum(mot,'!',NULL);
        if (place(mot)==INCONNU && !est(mot,"хто") && !epithete) continue;
        if (cible!=m->n || (i && preposition(m->mot[i-1]))) {
            m->incomplet=true;
            return;
        }
        if (epithete) {
            if (i+1>=m->n) { m->incomplet=true; return; }
            Role role=place_groupe(m,i);
            if (role==INCONNU) { m->incomplet=true; return; }
            strcpy(m->filtre,m->mot[i+1]);
            strcpy(m->mot[i],role==OBJET?"що":"хто");
            --m->n;
            memmove(m->mot+i+1,m->mot+i+2,(m->n-i-1)*sizeof *m->mot);
            memmove(m->debut+i+1,m->debut+i+2,(m->n-i-1)*sizeof *m->debut);
        }
        cible=i;
    }
    if (!cible || cible==m->n) return;
    for (unsigned i=0;i<m->n;++i)
        if (est(m->mot[i],"і й та а але проте однак чи або якщо коли")) {
            m->incomplet=true;
            return;
        }
    char mot[64];
    strcpy(mot,m->mot[cible]);
    unsigned position=m->debut[cible];
    memmove(m->mot+1,m->mot,cible*sizeof *m->mot);
    memmove(m->debut+1,m->debut,cible*sizeof *m->debut);
    strcpy(m->mot[0],mot);
    m->debut[0]=position;
}

/* « А Марія ? » reprend une question polaire simple. On ne reprend
   ni une condition, ni une question multiple, ni une lecture opaque. */
static bool suite_question(Lecture *l, const Mots *m, unsigned debut, unsigned fin)
{
    if (m->incomplet || m->n!=2 || !est(m->mot[0],"а") ||
        !nom_vesum(m->mot[1],'n',NULL) || !l->n || l->n==CLAUSES) return false;
    unsigned i=l->n-1;
    const Clause *c=l->clauses+i;
    const Proposition *p=l->texte+i;
    if (!p->question || p->emploi!=LIBRE || p->incertain || p->variable ||
        p->litteral || p->complement || p->recherche || c->incertain ||
        !c->n || c->args[0].role!=SUJET || !nom_vesum(p->sujet,'n',NULL) ||
        (i && l->texte[i-1].phrase==p->phrase)) return false;
    Clause *suivant=l->clauses+l->n;
    Proposition *demande=l->texte+l->n++;
    *suivant=*c;
    suivant->debut=debut;
    suivant->fin=fin;
    suivant->elliptique=true;
    suivant->reprise=false;
    strcpy(suivant->args[0].forme,m->mot[1]);
    strcpy(suivant->args[0].lemme,m->mot[1]);
    *demande=*p;
    demande->phrase=l->phrase;
    strcpy(demande->sujet,m->mot[1]);
    return true;
}

static void separer(Lecture *l, const Mots *m, unsigned debut, unsigned fin,
                    Emploi emploi, bool question)
{
    unsigned a=0;
    if (m->n && ((question && est(m->mot[0],"чи")) ||
        (emploi==CONDITION && est(m->mot[0],"якщо коли")) ||
        (emploi==CONSEQUENCE && est(m->mot[0],"то тоді")))) ++a;
    /* Dans « що блимає ? », il manque le sujet, sans autre groupe
       nominal qui puisse le remplir. Ne pas deviner dans les cas mixtes. */
    bool personnel=m->n>=2 && personne_verbe(m->mot[m->n-1]);
    bool chose=question && emploi==LIBRE && !a && !*m->filtre && !personnel &&
        (m->n==2 || (m->n==3 && est(m->mot[1],"не"))) &&
        est(m->mot[0],"що") && nom_vesum(m->mot[m->n-1],'v',NULL);
    bool recherche=chose || (question && emploi==LIBRE && !a && m->n>1 && est(m->mot[0],"хто"));
    Role cible=question && emploi==LIBRE && !a && !recherche && (m->n>=3 || personnel)
               ? place(m->mot[0]) : INCONNU;
    if (cible!=INCONNU) ++a;
    bool tronque=m->incomplet;
    /* Une alternative ne permet pas de retenir une branche comme un fait. */
    for (unsigned i=a;i<m->n;++i)
        if (est(m->mot[i],"або чи")) tronque=true;
    if (!tronque && !question && emploi!=CONSEQUENCE &&
        possession(l,m,a,debut,fin,emploi)) return;
    const char *commun=NULL;
    for (unsigned b=a;b<=m->n;++b) {
        if (b!=m->n && (emploi==CONSEQUENCE || tronque ||
            !est(m->mot[b],"і й та а але проте однак") || !predication(m,a,b) ||
            !predication(m,b+1,m->n))) continue;
        if (l->n==CLAUSES) { l->partiel=true; return; }
        Clause *c=l->clauses+l->n;
        Proposition *p=l->texte+l->n++;
        c->debut=debut;
        c->fin=b==m->n?fin:m->debut[b];
        c->question=question;
        c->emploi=emploi;
        p->phrase=l->phrase;
        Mots extrait={.n=b-a,.incomplet=tronque};
        memcpy(extrait.mot,m->mot+a,(b-a)*sizeof *m->mot);
        /* Un prédicat sans sujet possible reprend le sujet précédent. */
        if (commun && extrait.n && extrait.n<MOTS_PHRASE) {
            unsigned k=est(extrait.mot[0],"не")?1:0;
            const char *mot=extrait.mot[k];
            bool explicite=false;
            /* « écrit une lettre » peut aussi donner une fausse lecture
               où la lettre écrit. Ne pas décider sans contrainte de cas. */
            if (!question && extrait.n==k+2 && nom_vesum(mot,'v',NULL) &&
                nom_vesum(extrait.mot[k+1],'q',NULL) &&
                nom_vesum(extrait.mot[k+1],'z',NULL))
                extrait.incomplet=true;
            for (unsigned j=k+1;j<extrait.n;++j)
                if (nom_vesum(extrait.mot[j],'n',NULL) || nom_vesum(extrait.mot[j],'q',NULL) ||
                    est(extrait.mot[j],"він вона воно вони")) explicite=true;
            if (!explicite && (!nom_vesum(mot,'q',NULL) || extrait.n==k+1) &&
                (nom_vesum(mot,'j',NULL) || nom_vesum(mot,'v',NULL))) {
                /* Réintroduire les mots du sujet, sans perdre les épithètes. */
                unsigned ajout=1;
                for (const char *s=commun;*s;++s) ajout+=*s==' ';
                if (extrait.n+ajout>MOTS_PHRASE) extrait.incomplet=true;
                else {
                    memmove(extrait.mot+ajout,extrait.mot,extrait.n*sizeof *extrait.mot);
                    const char *s=commun;
                    for (unsigned j=0;j<ajout;++j) {
                        size_t n=strcspn(s," ");
                        memcpy(extrait.mot[j],s,n);
                        extrait.mot[j][n]=0;
                        s+=n+(s[n]!=0);
                    }
                    extrait.n+=ajout;
                }
            }
        }
        /* Interroger la place du sujet avec le même prédicat que dans
           les faits. Une lecture littérale ne justifie aucune substitution. */
        if (recherche && a==0) strcpy(extrait.mot[0],"хтось");
        c->cible=cible;
        if (cible!=INCONNU) {
            strcpy(c->filtre,m->filtre);
            c->anime=est(m->mot[0],"кого");
            c->direction=est(m->mot[0],"куди");
            c->origine=est(m->mot[0],"звідки");
        }
        normaliser(c,p,&extrait,&l->variable);
        if (!c->incertain && c->n && c->args[0].role==SUJET && c->args[0].groupe)
            strcpy(p->tete,*c->args[0].tete?c->args[0].tete:strrchr(c->args[0].forme,' ')+1);
        p->chose=chose || (!question && !c->incertain && c->n && c->args[0].role==SUJET &&
                          nom_vesum(c->args[0].lemme,'o',NULL));
        if (cible!=INCONNU) {
            p->complement=true;
            if (p->litteral || p->variable || c->incertain || !c->n ||
                c->args[0].role!=SUJET || !*p->sujet || b!=m->n)
                p->incertain=true;
        }
        if (recherche) {
            p->recherche=true;
            strcpy(p->tete,m->filtre);
            if (p->litteral || p->variable || c->incertain || strcmp(p->sujet,"хтось"))
                p->incertain=true;
        }
        commun=!c->incertain && c->n && c->args[0].role==SUJET && !*p->classe &&
            (p->variable || !strcmp(c->args[0].forme,p->sujet)) ? c->args[0].forme:NULL;
        if (b==m->n) break;
        a=b+1;
        debut=m->debut[a];
    }
}

/* « Хто ... , той ... » et « Кожен, хто ... , ... » lient le même
   sujet des deux côtés de la virgule. Conserver les positions originales. */
static bool relatif(Mots *m)
{
    unsigned i=0;
    if (m->n && est(m->mot[0],"кожна кожен кожний усі всі")) ++i;
    if (m->n>=3 && est(m->mot[0],"ніхто") && est(m->mot[1],"з") &&
        est(m->mot[2],"тих")) i=3;
    if (i+1>=m->n || !est(m->mot[i],"хто")) return false;
    m->n-=i;
    memmove(m->mot,m->mot+i,m->n*sizeof *m->mot);
    memmove(m->debut,m->debut+i,m->n*sizeof *m->debut);
    strcpy(m->mot[0],"хтось");
    return true;
}

static void reprendre(Mots *m)
{
    if (!m->n || est(m->mot[0],"він вона воно")) return;
    if (est(m->mot[0],"той та те ті")) strcpy(m->mot[0],"він");
    else if (m->n==MOTS_PHRASE) m->incomplet=true;
    else {
        memmove(m->mot+1,m->mot,m->n*sizeof *m->mot);
        memmove(m->debut+1,m->debut,m->n*sizeof *m->debut);
        ++m->n;
        strcpy(m->mot[0],"він");
    }
}

static bool interrogation_explicite(const Mots *m)
{
    for (unsigned i=1;i<m->n;++i) {
        const char *mot=m->mot[i];
        if (place(mot)!=INCONNU || est(mot,"хто") || (i==1 && est(mot,"чи")) ||
            nom_vesum(mot,'?',NULL) || nom_vesum(mot,'!',NULL)) return true;
    }
    return false;
}

/* Dans « Олена, яка читає книжку, малює квітку », la relative et la
   principale ont le même sujet. Garder les deux lectures en attente
   jusqu'à validation des deux prédicats et de leur accord. */
static bool relative_sujet(Lecture *l, const Mots *m, unsigned debut, unsigned fin,
                           unsigned ouverture, unsigned fermeture)
{
    if (m->incomplet || !ouverture || ouverture>3 || ouverture+1>=fermeture ||
        fermeture>=m->n || l->n+2>CLAUSES) return false;
    const char *rel=m->mot[ouverture], *tete=m->mot[ouverture-1];
    unsigned accord=est(rel,"який")?1:est(rel,"яка")?2:est(rel,"яке")?4:est(rel,"які")?8:0;
    if (!accord) return false;
    Mots partie=*m;
    partie.n=ouverture;
    Argument sujet={0};
    strcpy(sujet.forme,m->mot[0]);
    if (ouverture==1) relever(&sujet);
    else if (groupe(&sujet,&partie,0,ouverture)!=ouverture-1) return false;
    if (!sujet.sujet) return false;
    char nom[64];
    if (sujet.prenom) {
        char genre=ir_genre(sujet.lemme);
        if (!((genre=='f' && accord==2) || (genre=='m' && accord==1)))
            return false;
    } else if (!accord_epithete(rel,tete,'!',nom) || strcmp(nom,sujet.lemme)) return false;
    for (unsigned i=ouverture+1;i<m->n;++i)
        if (est(m->mot[i],"якщо коли то тоді і й та а але проте однак або чи що щоб якби б би"))
            return false;
    Clause cs[2]={0};
    Proposition ps[2]={0};
    for (unsigned i=0;i<2;++i) {
        unsigned a=i?fermeture:ouverture+1, b=i?m->n:fermeture;
        partie.n=ouverture+b-a;
        memcpy(partie.mot+ouverture,m->mot+a,(b-a)*sizeof *m->mot);
        memcpy(partie.debut+ouverture,m->debut+a,(b-a)*sizeof *m->debut);
        unsigned v=choisir_verbe(&partie);
        char verbe[64];
        if (v<ouverture || v==partie.n || !analyser(partie.mot[v],'v',verbe) ||
            est(verbe,"бути")) return false;
        /* Le passé impose aussi le genre au singulier. Une flexion
           indécise ne suffit pas pour produire deux faits. */
        unsigned flexion=flexion_verbe(partie.mot[v]);
        if (flexion==VERBE_INCERTAIN || !(flexion & accord)) return false;
        Clause *c=cs+i;
        Proposition *p=ps+i;
        /* La principale cite la phrase entière pour ne pas perdre son sujet. */
        c->debut=debut;
        c->fin=i?fin:m->debut[fermeture];
        p->phrase=l->phrase;
        bool variable=false;
        normaliser(c,p,&partie,&variable);
        if (p->variable || p->litteral || p->incertain || c->incertain || !c->n ||
            c->args[0].role!=SUJET || strcmp(p->sujet,sujet.forme) || strcmp(c->verbe,verbe))
            return false;
        for (unsigned j=1;j<c->n;++j)
            if (c->args[j].role==INFINITIF || c->args[j].role==CIRCONSTANCE) return false;
        if (sujet.groupe) strcpy(p->tete,tete);
        p->chose=nom_vesum(sujet.lemme,'o',NULL);
    }
    memcpy(l->clauses+l->n,cs,sizeof cs);
    memcpy(l->texte+l->n,ps,sizeof ps);
    l->n+=2;
    return true;
}

/* Deux propositions autonomes juxtaposées doivent se suffire chacune.
   Une adresse humaine au pluriel peut précéder un verbe personnel.
   Dans les deux cas, ne rien publier tant que la portée reste incertaine. */
static bool juxtaposer(Lecture *l, const Mots *m, unsigned debut, unsigned fin, unsigned virgule)
{
    if (m->incomplet || !virgule || virgule>=m->n || l->n+2>CLAUSES) return false;
    for (unsigned i=0;i<m->n;++i) {
        const char *s=m->mot[i];
        if (nom_vesum(s,'0',NULL) || nom_vesum(s,'!',NULL) || nom_vesum(s,'?',NULL) ||
            est(s,"бо якби якщо коли б би чи або хто що ніби наче нехай хай")) return false;
    }
    char nom[64];
    bool adresse=virgule==2 && accord_epithete(m->mot[0],m->mot[1],'q',nom) &&
        genre_nom(m->mot[1])==8 && nom_vesum(nom,'a',NULL) && personne_verbe(m->mot[virgule]);
    Clause cs[2]={0};
    Proposition ps[2]={0};
    unsigned premier=adresse?1:0;
    for (unsigned i=premier;i<2;++i) {
        unsigned a=i?virgule:0, b=i?m->n:virgule;
        Mots extrait={.n=b-a};
        memcpy(extrait.mot,m->mot+a,extrait.n*sizeof *m->mot);
        unsigned v=choisir_verbe(&extrait);
        if (v==extrait.n) return false;
        unsigned flexion=flexion_verbe(extrait.mot[v]);
        if (flexion==VERBE_INCERTAIN || flexion==VERBE_INFINITIF || (!adresse && !flexion))
            return false;
        Clause *c=cs+i;
        Proposition *p=ps+i;
        c->debut=i?m->debut[a]:debut;
        c->fin=i?fin:m->debut[virgule];
        p->phrase=l->phrase;
        bool variable=false;
        normaliser(c,p,&extrait,&variable);
        if (p->variable || p->litteral || p->incertain || c->incertain || !c->n ||
            c->args[0].role!=SUJET || c->implicite!=adresse || strcmp(c->forme,extrait.mot[v]))
            return false;
        for (unsigned j=1;j<c->n;++j)
            if (c->args[j].role==CIRCONSTANCE || (!adresse && c->args[j].role==INFINITIF))
                return false;
        const Argument *sujet=c->args;
        if (sujet->groupe)
            strcpy(p->tete,*sujet->tete?sujet->tete:strrchr(sujet->forme,' ')+1);
        p->chose=nom_vesum(sujet->lemme,'o',NULL);
    }
    memcpy(l->clauses+l->n,cs+premier,(2-premier)*sizeof *cs);
    memcpy(l->texte+l->n,ps+premier,(2-premier)*sizeof *ps);
    l->n+=2-premier;
    return true;
}

/* Une condition finale est placée avant sa conséquence dans le graphe.
   Les intervalles continuent à désigner les extraits du texte initial. */
static void conclure(Lecture *l, Mots *m, unsigned debut, unsigned fin,
                     unsigned virgule, Emploi emploi, bool question)
{
    if (question && emploi==LIBRE) {
        if (!virgule && suite_question(l,m,debut,fin)) return;
        /* Détacher une relance ou une incise de demande uniquement
           devant une interrogation explicite. */
        if (m->n>=3 && ((!virgule && est(m->mot[0],"а")) ||
            (virgule==1 && est(m->mot[0],"підкажи підкажіть скажи скажіть поясни поясніть"))) &&
            interrogation_explicite(m)) {
            --m->n;
            memmove(m->mot,m->mot+1,m->n*sizeof *m->mot);
            memmove(m->debut,m->debut+1,m->n*sizeof *m->debut);
            virgule=0;
        }
        deplacer_question(m);
    }
    if (virgule && virgule<m->n) {
        if (!question && emploi==LIBRE && juxtaposer(l,m,debut,fin,virgule)) return;
        const char *liaison=m->mot[virgule];
        if (!question && emploi==LIBRE && est(liaison,"якщо коли")) {
            Mots condition={.n=m->n-virgule,.incomplet=m->incomplet};
            memcpy(condition.mot,m->mot+virgule,condition.n*sizeof *m->mot);
            memcpy(condition.debut,m->debut+virgule,condition.n*sizeof *m->debut);
            separer(l,&condition,m->debut[virgule],fin,CONDITION,false);
            m->n=virgule;
            separer(l,m,debut,m->debut[virgule],CONSEQUENCE,false);
            return;
        }
        if (!est(liaison,"а але проте однак і та й")) m->incomplet=true;
    }
    separer(l,m,debut,fin,emploi,question);
}

/* Les guillemets délimitent un seul nom. Aucun délimiteur Lean, retour
   de ligne ou morceau de code n'entre dans les chaînes générées. */
static bool lire_nom(const char *s, size_t n, size_t *i, unsigned *position,
                     wchar_t fin, char mot[64])
{
    unsigned caracteres=0;
    size_t k=0;
    mbstate_t entree={0}, sortie={0};
    while (*i<n) {
        wchar_t c;
        size_t lu=mbrtowc(&c,s+*i,n-*i,&entree);
        if (!lu || lu>n-*i) return false;
        *i+=lu;
        ++caracteres;
        if (c==fin) {
            if (!k || mot[k-1]==' ') return false;
            memcpy(mot+k,"»",sizeof "»");
            *position+=caracteres;
            return true;
        }
        c=(wchar_t)towlower((wint_t)c);
        if (c==0x2019 || c==0x02bc) c=39;
        if (!lettre(c) && !(c>='a' && c<='z') && !(c>='0' && c<='9') &&
            c!='-' && c!='_' && c!=' ') return false;
        if (c==' ' && (!k || mot[k-1]==' ')) return false;
        if (!k) { memcpy(mot,"«",strlen("«")); k=strlen("«"); }
        char octets[16];
        size_t len=wcrtomb(octets,c,&sortie);
        if (len>4 || k+len+sizeof "»">64) return false;
        memcpy(mot+k,octets,len);
        k+=len;
    }
    return false;
}

/* Les positions sont en caractères Unicode. Le passage original reste
   disponible, même quand aucune analyse grammaticale n'est certaine. */
static int decouper(const char *s, size_t n, Lecture *l)
{
    mbstate_t entree={0}, sortie={0};
    Mots mots={0};
    size_t i=0,k=0;
    unsigned debut=0,position=0,debut_mot=0;
    bool suite=false, relatif_en_cours=false, negatif=false, adjacent=false, tronque=false;
    unsigned virgule=0, ouverture_relative=0;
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
        if (c && wcschr(L"«\"“",c)) {
            adjacent=false;
            size_t apres=i;
            unsigned ouverture=position-1;
            char nom[64];
            if (!k && mots.n<MOTS_PHRASE &&
                lire_nom(s,n,&apres,&position,c==L'«'?L'»':c==L'“'?L'”':c,nom)) {
                mots.fin[mots.n]=position;
                mots.borne[mots.n]='|';
                mots.debut[mots.n]=ouverture;
                strcpy(mots.mot[mots.n++],nom);
                i=apres;
                continue;
            }
            mots.incomplet=true;
        }
        if (lettre(c) || (c>='0' && c<='9') || (c>='a' && c<='z')) {
            if (!k) debut_mot=position-1;
            char octets[16];
            size_t len=wcrtomb(octets,c,&sortie);
            if (len>4 || mots.n==MOTS_PHRASE || k+len>=64) {
                mots.incomplet=tronque=true;
                l->dependances.tronque=true;
            }
            else { memcpy(mots.mot[mots.n]+k,octets,len); k+=len; }
            continue;
        }
        bool si=!suite && mots.n && est(mots.mot[0],"якщо коли");
        bool alors=si && k && mots.n<MOTS_PHRASE && iswspace((wint_t)c) &&
                   est(mots.mot[mots.n],"то тоді");
        if (k && !alors) {
            if (!adjacent && !mots.borne[mots.n]) mots.borne[mots.n]='|';
            if (!tronque) mots.fin[mots.n]=fin?position:position-1;
            mots.debut[mots.n++]=debut_mot;
            if (adjacent && !tronque) relever_groupe(l,&mots,fin?position:position-1);
        }
        adjacent=!tronque && !alors && iswspace((wint_t)c) && (k || adjacent);
        tronque=false;
        k=0;
        bool aucun=mots.n && est(mots.mot[0],"ніхто");
        bool nouvelle_relative=c==',' && !suite && relatif(&mots);
        bool condition=alors || nouvelle_relative || (c==',' && si);
        if (c==',' && !condition && mots.n) {
            if (mots.n<MOTS_PHRASE) mots.borne[mots.n]=',';
            if (ouverture_relative) mots.incomplet=true;
            if (virgule) ouverture_relative=virgule;
            virgule=mots.n;
            continue;
        }
        if (suite && !mots.n && c=='\n') continue;
        if (condition || (c && wcschr(L".?!;\n？",c))) {
            if (mots.n || mots.incomplet) {
                /* Analyser les positions avant de déplacer les interrogatifs
                   ou de réintroduire le pronom de la conséquence. */
                if (!nouvelle_relative) rattacher(&l->dependances,&mots);
                if (relatif_en_cours) {
                    reprendre(&mots);
                    if (negatif && (mots.n<2 || !est(mots.mot[1],"не"))) mots.incomplet=true;
                }
                if (nouvelle_relative) virgule=0;
                bool question=c=='?' || c==L'？';
                if (!ouverture_relative || condition || suite || question ||
                    !relative_sujet(l,&mots,debut,position,ouverture_relative,virgule)) {
                    if (ouverture_relative) mots.incomplet=true;
                    conclure(l,&mots,debut,alors?debut_mot:position,virgule,
                             condition?CONDITION:suite?CONSEQUENCE:LIBRE,question);
                }
                if (l->partiel) { l->dependances.tronque=true; return 0; }
                mots=(Mots){0};
            }
            if (!condition) { ++l->phrase; l->variable=false; }
            relatif_en_cours=nouvelle_relative;
            suite=condition;
            virgule=ouverture_relative=0;
            negatif=nouvelle_relative && aucun;
            debut=alors ? debut_mot : position;
        } else if (c && wcschr(L"—–-",c) && mots.n<MOTS_PHRASE) {
            strcpy(mots.mot[mots.n],"—");
            mots.borne[mots.n]='-';
            mots.fin[mots.n]=position;
            mots.debut[mots.n++]=position-1;
        } else if (!iswspace((wint_t)c)) mots.incomplet=true;
        if (fin) return 0;
    }
}

/* Un groupe nominal peut être repris si le contexte ne contient qu'un
   référent compatible. La tête porte l'accord, le groupe garde son identité.
   Une autre mention non analysable interdit cette reprise. */
static const Proposition *antecedent_nominal(const Lecture *l, unsigned i)
{
    const Proposition *p=l->texte+i, *choix=NULL;
    unsigned genre=est(p->sujet,"він")?1:est(p->sujet,"вона")?2:est(p->sujet,"воно")?4:8;
    if (p->emploi!=LIBRE || !(genre & flexion_verbe(l->clauses[i].forme))) return NULL;
    while (i) {
        const Clause *c=l->clauses+--i;
        const Proposition *q=l->texte+i;
        if (q->emploi!=LIBRE || q->question || q->variable || q->incertain ||
            q->litteral || c->incertain || c->reprise) break;
        if (c->n!=1 || c->args[0].role!=SUJET || !*q->tete) return NULL;
        unsigned connu=genre_nom(q->tete);
        if (!connu) return NULL;
        if (genre!=connu) continue;
        if (choix && strcmp(choix->sujet,q->sujet)) return NULL;
        choix=q;
    }
    return choix;
}

/* Les pronoms sujets restent locaux au récit. Conserver tous les prénoms
   compatibles, même à l'objet ou au datif. Un homonyme ou une rupture du
   contexte interdit de choisir arbitrairement le dernier sujet cité. */
static void resoudre(Lecture *l)
{
    for (unsigned i=0;i<l->n;++i) {
        Clause *c=l->clauses+i;
        Proposition *p=l->texte+i;
        if (p->emploi==CONDITION || p->variable || p->litteral || p->incertain ||
            c->incertain || !c->n || c->args[0].role!=SUJET || !est(p->sujet,"він вона воно вони")) continue;
        c->reprise=true;
        const Proposition *antecedent=antecedent_nominal(l,i);
        if (antecedent) {
            strcpy(p->sujet,antecedent->sujet);
            strcpy(p->tete,antecedent->tete);
            p->chose=antecedent->chose;
            strcpy(c->args[0].lemme,l->clauses[antecedent-l->texte].args[0].lemme);
            continue;
        }
        if (est(p->sujet,"воно вони")) { c->incertain=p->incertain=true; continue; }
        const char *noms[CLAUSES];
        MentionIR mentions[CLAUSES];
        unsigned n=0;
        bool bloque=false;
        /* En l'absence d'objet direct, une propriété ou une action peut
           concerner l'objet précédent. Son genre n'est pas indexé. */
        bool sans_objet=c->cible!=OBJET && (c->n==1 || c->args[1].role!=OBJET);
        for (unsigned j=i;j && !bloque;--j) {
            const Clause *avant=l->clauses+j-1;
            const Proposition *q=l->texte+j-1;
            if (p->emploi==CONSEQUENCE && q->phrase!=p->phrase) break;
            if (q->question) {
                if (strcmp(q->sujet,p->sujet) && *q->sujet && !avant->reprise) break;
                continue;
            }
            if (q->emploi!=(p->emploi==CONSEQUENCE?CONDITION:LIBRE) ||
                q->variable || q->incertain || q->litteral || avant->incertain) break;
            for (unsigned k=0;k<avant->n;++k) {
                const Argument *a=avant->args+k;
                if (a->role==INFINITIF || a->role==CIRCONSTANCE) continue;
                if (!nom_vesum(a->lemme,'n',NULL)) {
                    if (a->role==SUJET || (sans_objet && a->role==OBJET) ||
                        nom_vesum(a->lemme,'a',NULL) ||
                        etiquette(a->forme) || !*a->lemme) bloque=true;
                    continue;
                }
                char genre=ir_genre(a->lemme);
                if (!genre || n==CLAUSES) { bloque=true; break; }
                unsigned id=0;
                while (id<n && strcmp(noms[id],a->lemme)) ++id;
                if (id==n) {
                    noms[n]=a->lemme;
                    mentions[n]=(MentionIR){(uint16_t)(n+1),genre,false,SUJET_IR};
                    ++n;
                }
            }
        }
        unsigned choix=bloque?0:ir_pronom(mentions,n,p->sujet);
        if (!choix) { c->incertain=p->incertain=true; continue; }
        strcpy(p->sujet,noms[choix-1]);
        strcpy(c->args[0].lemme,p->sujet);
    }
}

static void ecrire_clause(FILE *f, const Clause *c)
{
    static const char *const roles[]={
        "sujet","objet","lieu","genitif","instrument","datif","circonstance","infinitif","sujetOuObjet","inconnu"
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

/* Comparer deux listes déjà triées. La source doit contenir exactement
   un complément de plus. Ne pas supprimer un autre détail de la phrase. */
static const Argument *extraire(const Clause *question, const Clause *source)
{
    if (source->n!=question->n+1 || source->args[0].role!=SUJET ||
        strcmp(source->forme,question->forme) || est(source->verbe,"бути")) return NULL;
    const Argument *trouve=NULL;
    unsigned j=1;
    for (unsigned i=1;i<source->n;++i) {
        const Argument *a=source->args+i;
        if ((a->role==question->cible && (!question->origine || est(a->preposition,"з із зі від"))) ||
            (question->direction && a->role==GENITIF &&
            est(a->preposition,"до"))) {
            if (trouve) return NULL;
            trouve=a;
        } else if (j==question->n || ordre(a,question->args+j++)) return NULL;
    }
    if (!trouve || j!=question->n) return NULL;
    /* Un lieu exige un locatif. Une direction à l’accusatif reste distincte.
       Les questions « що » et « чим » demandent un référent inanimé. */
    const char *tete=strrchr(trouve->forme,' ');
    if (trouve->role==LIEU) {
        const char *mot=trouve->groupe && tete?tete+1:trouve->forme;
        bool lieu=nom_vesum(mot,'Y',NULL) || nom_vesum(mot,'l',NULL) || nom_vesum(mot,'r',NULL);
        if (question->direction ? lieu || !est(trouve->preposition,"у в на") ||
            (!nom_vesum(mot,'z',NULL) && !nom_vesum(mot,'Z',NULL)) : !lieu)
            return NULL;
    }
    if (*question->filtre) {
        const char *nom=*trouve->tete?trouve->tete:tete?tete+1:NULL;
        return trouve->role==OBJET && nom && !strcmp(nom,question->filtre) ? trouve : NULL;
    }
    if (question->anime) {
        if (!nom_vesum(trouve->lemme,'n',NULL) && !nom_vesum(trouve->lemme,'a',NULL)) return NULL;
    } else if (trouve->role==OBJET && !nom_vesum(trouve->lemme,'o',NULL)) {
        /* Un homonyme propre peut supprimer la marque inanimée. Accepter
           la lecture commune seulement si les deux index de cas concordent. */
        char commun[64];
        if (nom_vesum(trouve->lemme,'a',NULL) || nom_vesum(trouve->lemme,'n',NULL) ||
            !analyser(tete?tete+1:trouve->forme,'s',commun) ||
            strcmp(commun,trouve->lemme) ||
            !nom_vesum(trouve->lemme,'q',NULL)) return NULL;
    } else if (trouve->role==INSTRUMENT && !nom_vesum(trouve->lemme,'o',NULL)) return NULL;
    if (trouve->role==INSTRUMENT && *trouve->preposition) return NULL;
    return trouve;
}

/* Le choix d'une valeur ne l'établit pas. Le moteur de déduction examine
   ensuite le fait complet et son contraire pour chaque candidat distinct. */
static bool projeter(const Lecture *l, Projections *choix)
{
    for (unsigned q=0;q<l->n;++q) {
        const Proposition *demande=l->texte+q;
        if (!demande->complement || demande->incertain) continue;
        unsigned debut=choix->n;
        for (unsigned i=0;i<l->n;++i) {
            const Proposition *p=l->texte+i;
            if (p->question || p->incertain || p->litteral || p->emploi==CONDITION ||
                (!p->variable && strcmp(p->sujet,demande->sujet))) continue;
            const Argument *a=extraire(l->clauses+q,l->clauses+i);
            if (!a) continue;
            unsigned j=debut;
            while (j<choix->n && strcmp(p->predicat,l->texte[choix->lignes[j].source].predicat)) ++j;
            if (j<choix->n) continue;
            if (choix->n==CLAUSES) return false;
            Projection *r=choix->lignes+choix->n++;
            r->question=q;
            r->source=i;
            snprintf(r->nom,sizeof r->nom,"%s%s%s",a->preposition,*a->preposition?" ":"",a->forme);
        }
    }
    return true;
}

int discours(FILE *sortie, const char *texte, size_t n)
{
    if (!sortie || !texte || n>64000) return 2;
    Clause *cs=calloc(CLAUSES,sizeof *cs);
    if (!cs) return 5;
    Proposition *texte_logique=calloc(CLAUSES,sizeof *texte_logique);
    if (!texte_logique) { free(cs); return 5; }
    Lecture lecture={.clauses=cs,.texte=texte_logique};
    int code=decouper(texte,n,&lecture);
    if (code) { free(texte_logique); free(cs); return code; }
    resoudre(&lecture);
    unsigned nombre=lecture.n;
    Projections choix={0};
    bool partiel=lecture.partiel || !projeter(&lecture,&choix);
    fputs("\nnamespace Discours\n\n"
          "-- Les rôles sont des lectures grammaticales proposées par VESUM.\n"
          "inductive Role where\n"
          "  | sujet | objet | lieu | genitif | instrument | datif | circonstance | infinitif | sujetOuObjet | inconnu\n"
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
    fputs("-- Indices Unicode, lemme, nominatif possible, accusatif possible.\n"
          "-- Un groupe isolé ne constitue pas un fait.\n"
          "def groupesNominaux : List (Nat × Nat × String × Bool × Bool) := [\n",sortie);
    for (unsigned i=0;i<lecture.ng;++i) {
        const Groupe *g=lecture.groupes+i;
        fprintf(sortie,"%s  (%u, %u, \"%s\", %s, %s)",i?",\n":"",g->debut,g->fin,g->lemme,
                g->nominatif?"true":"false",g->accusatif?"true":"false");
    }
    fputs("\n]\n\n",sortie);
    ecrire_dependances(sortie,lecture.groupes,lecture.ng);
    ecrire_rattachements(sortie,&lecture.dependances);
    fputs("-- Les indices commencent à zéro. Un lien indique un lemme partagé.\n"
          "structure Lien where\n  origine : Nat\n  cible : Nat\n  lemme : String\n"
          "  deriving Repr\n\n"
          "def liens : List Lien := [\n",sortie);
    liens(sortie,cs,nombre);
    fputs("\n]\n",sortie);
    for (unsigned i=0;i<nombre;++i) {
        if (cs[i].reprise)
            fprintf(sortie,"-- %s %u %s %s\n",cs[i].incertain?"Уточніть займенник":"Займенник",
                    i+1,cs[i].args[0].forme,cs[i].incertain?"?":texte_logique[i].sujet);
        if (cs[i].elliptique) fprintf(sortie,"-- Reprise de la question %u\n",i);
        if (cs[i].implicite && !cs[i].incertain)
            fprintf(sortie,"-- Підмет за дієсловом %u %s\n",i+1,cs[i].args[0].forme);
        if (cs[i].concurrence)
            fprintf(sortie,"-- Уточніть підмет %u «%s» «%s» «%s»\n",
                    i+1,cs[i].forme,cs[i].args[0].forme,cs[i].args[1].forme);
    }
    free(cs);
    fputs("\n"
          "-- Un indice strictement croissant à chaque pas exclut tout cycle.\n"
          "theorem grapheOrdonne : liens.all (fun l =>\n"
          "    decide (l.origine < l.cible ∧ l.cible < clauses.length)) = true := by\n"
          "  decide +kernel\n\n",sortie);
    for (unsigned i=0;i<nombre;++i)
        if (texte_logique[i].litteral) fprintf(sortie,"-- Lecture littérale %u\n",i+1);
    code=inferer(sortie,texte_logique,nombre,partiel,&choix);
    free(texte_logique);
    fputs("\nend Discours\n",sortie);
    return code ? code : ferror(sortie) ? 5 : 0;
}

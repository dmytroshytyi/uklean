/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "composition.h"
#include "noms.h"
#include "scene.h"
#include <string.h>

/* Une ligne est une quantité absolue ou une transformation d'une ligne
   antérieure. Le total indiqué peut également fermer une partition. */
typedef struct {
    unsigned debut, fin, lien;
    RefIR valeur;
    char op;
} LienRecit;

static const char jours[]="понеділок вівторок середу четвер п'ятницю суботу неділю";
static const char total[]="всього усього загалом разом загальна загальну загальний загальною";
static const char plus[]="більше більша більший довше довша товща важча старша старший";
static const char moins[]="менше менша менший коротше коротша тонша легша молодша молодший";

static unsigned borne(const Composition *c, unsigned i)
{
    return i+1<c->n ? c->termes[i+1].debut : c->question;
}

static bool decrire(const Composition *c, unsigned i, LienRecit *r)
{
    TermeRecit t=c->termes[i];
    unsigned fin=borne(c,i);
    r->debut=i?c->termes[i-1].fin:0;
    for (unsigned j=r->debut; j<t.debut; ++j)
        if (ir_est(mot_recit(c,j),". , і та а але")) r->debut=j+1;
    r->valeur=t.valeur;
    r->fin=fin;
    /* Une fraction explicite exige une base désignée par son rang. */
    if (contient(c,t.debut,t.fin,"/")) {
        Rat fraction=c->t.graphe.noeuds[t.valeur].q.valeur;
        if (t.facteur || !i || fraction.d<=1 || fraction.n>=fraction.d ||
            !ir_est(mot_recit(c,t.fin),"від з із") || contient(c,t.fin,fin,"більше менше")) return false;
        for (unsigned j=t.fin;j<fin && strcmp(mot_recit(c,j),".");++j)
            if (ir_est(mot_recit(c,j),"першого першої другого другої третього третьої")) {
                r->op='*';
                r->lien=j;
                r->fin=j;
                return true;
            }
        return false;
    }
    for (unsigned j=t.fin; j<fin; ++j) {
        const char *s=mot_recit(c,j);
        if (ir_est(s,"ніж за") && r->op) {
            r->lien=j+1;
            r->fin=j;
            break;
        }
        if (ir_est(s,". та і а але")) { r->fin=j; break; }
        if (ir_est(s,plus) || ir_est(s,moins)) {
            if (t.lot || r->op || j>t.fin+3) return false;
            bool ajout=ir_est(s,plus);
            if (t.facteur) r->op=ajout?'*':'/';
            else if (!strcmp(mot_recit(c,(int)t.debut-1),"на")) r->op=ajout?'+':'-';
            else return false;
        }
    }
    return r->op || !t.facteur;
}

static int ordinal(const char *s)
{
    if (ir_est(s,"перший першого першої першу першому перша")) return 1;
    if (ir_est(s,"другий другого другої другу другому друга")) return 2;
    if (ir_est(s,"третій третього третьої третю третьому третя")) return 3;
    if (ir_est(s,"четвертий четвертого четвертої четверту четвертому четверта")) return 4;
    return 0;
}

static bool etiquette(const char *s)
{
    return strlen(s)>=6 && !ir_est(s,plus) && !ir_est(s,moins) &&
           !ir_est(s,"ніж коли якщо або тоді для разів рази має мав маєте було були"
                     " кількість більше менше цього усіх всіх який якої які вона він вони його її");
}

/* Parmi les lignes précédentes, ne retenir que les mots qui distinguent
   une ligne. Une référence à deux objets différents reste indécidable. */
static int chercher(const Composition *c, const LienRecit *r, unsigned i,
                    unsigned a, unsigned b, bool reference)
{
    unsigned candidats=0;
    for (unsigned j=a;j<b;++j) {
        const char *s=mot_recit(c,j);
        if (ir_est(s,". , та і а")) break;
        int rang=ordinal(s);
        if (reference && rang) return rang<=(int)i ? rang-1 : -2;
        if (!etiquette(s)) continue;
        /* Un nom générique peut précéder le qualificatif distinctif.
           La répétition du nom avec une autre flexion ne crée pas de lien. */
        if (reference && j+1<b && etiquette(mot_recit(c,j+1)) &&
            !c->t.mots[j].majuscule && !ir_est(mot_recit(c,j+1),"і а та")) continue;
        unsigned masque=0;
        for (unsigned k=0;k<i;++k)
            if (contient(c,r[k].debut,r[k].fin,s)) masque|=1u<<k;
        if (!masque || (masque & (masque-1))) continue;
        candidats|=masque;
    }
    if (candidats && (candidats & (candidats-1))) return -2;
    for (unsigned k=0;k<i;++k) if (candidats==(1u<<k)) return (int)k;
    return -1;
}

/* Une date peut précéder plusieurs verbes dans la même phrase. Elle
   doit identifier une seule quantité, même si les noms ont changé de cas. */
static int jour_precedent(const Composition *c, unsigned i, const char *jour)
{
    int choix=-1;
    for (unsigned k=0;k<i;++k) {
        unsigned debut=k?c->termes[k-1].fin:0;
        unsigned fin=c->termes[k].debut;
        while (fin>debut && strcmp(mot_recit(c,fin-1),".")) --fin;
        bool avant=contient(c,fin,c->termes[k].debut,jour);
        unsigned apres=c->termes[k].fin;
        while (apres<borne(c,k) && !ir_est(mot_recit(c,apres),". , ніж")) ++apres;
        if (!avant && !contient(c,c->termes[k].fin,apres,jour)) continue;
        if (choix>=0) return -1;
        choix=(int)k;
    }
    return choix;
}

static bool accusatif(const Composition *c, const LienRecit *premier, unsigned a, unsigned b)
{
    for (unsigned j=a;j<b && !ir_est(mot_recit(c,j),". ,");++j) {
        char nom[64];
        if (!nom_vesum(mot_recit(c,j),'q',nom)) continue;
        for (unsigned k=premier->debut;k<premier->fin;++k) {
            char lemme[64];
            if (nom_vesum(mot_recit(c,k),'z',lemme) && !strcmp(lemme,nom)) return true;
        }
    }
    return false;
}

static int antecedent(const Composition *c, const LienRecit *r, unsigned i)
{
    if (!i) return -1;
    unsigned a=r[i].lien;
    int objet=chercher(c,r,i,c->termes[i].fin,r[i].fin,false);
    if (a) {
        if (ir_est(mot_recit(c,a),"у в") && ir_est(mot_recit(c,a+1),"попередньому минулому") &&
            ir_est(mot_recit(c,a+2),"році")) {
            int annee=-1;
            for (unsigned j=0;j<i;++j) {
                if (!contient(c,r[j].debut,r[j].fin,"минулого")) continue;
                if (annee>=0) return -1;
                annee=(int)j;
            }
            return annee;
        }
        int lien=chercher(c,r,i,a,borne(c,i),true);
        if (ir_est(mot_recit(c,a),"у в") && ir_est(mot_recit(c,a+1),jours))
            return jour_precedent(c,i,mot_recit(c,a+1));
        /* Un propriétaire commun peut avoir plusieurs sortes de biens. */
        if (c->t.mots[a].majuscule && lien<0) return -1;
        if (objet>=0 && r[objet].op==0 && !ir_est(mot_recit(c,a),"перший другий третій") &&
            (ir_est(mot_recit(c,a),"на у в") || c->t.mots[a].majuscule)) {
            if (lien>=0 && (objet<lien || contient(c,r[lien].fin,r[objet].fin,"."))) return -1;
            return objet;
        }
        if (lien!=-1) return lien;
        if (i==1 && accusatif(c,r,a,borne(c,i))) return 0;
        if (!ir_est(mot_recit(c,a),"він вона його них нього неї") &&
            !(ir_est(mot_recit(c,a),"у в") && ir_est(mot_recit(c,a+1),"нього неї них"))) return -1;
    }
    if (objet!=-1) return objet;
    return i==1 ? 0 : -1;
}

/* Dans « більше, ніж X, який має N », la valeur de X est donnée
   après la comparaison. Les intervalles disjoints restent acycliques. */
static bool relative(const Composition *c, const LienRecit *r, unsigned i, unsigned n)
{
    unsigned a=r[i].lien, b=borne(c,i);
    return i+1<n && a && a+3<b && !r[i+1].op && c->t.mots[a].majuscule &&
           !strcmp(mot_recit(c,a+1),",") && ir_est(mot_recit(c,a+2),"який яка які") &&
           !contient(c,a+3,b,". ніж і а та");
}

static bool compatible(const Composition *c)
{
    Grandeur unite={0};
    for (unsigned i=0;i<c->n;++i) {
        Grandeur q=ir_unite(mot_recit(c,c->termes[i].fin));
        if (!q.valeur.d) continue;
        if (unite.valeur.d && (!ir_meme_dim(q.dim,unite.dim) ||
            !rat_egal(q.valeur,unite.valeur))) return false;
        unite=q;
    }
    for (unsigned j=c->question+1;j<c->t.n;++j) {
        Grandeur q=ir_unite(mot_recit(c,j));
        if (unite.valeur.d && q.valeur.d && strlen(mot_recit(c,j))>2 &&
            (!ir_meme_dim(q.dim,unite.dim) || !rat_egal(q.valeur,unite.valeur))) return false;
    }
    return true;
}

/* Deux déclarations sur le même propriétaire peuvent former une équation
   ou une contradiction. Elles relèvent du lecteur de systèmes linéaires. */
static bool proprietaires_distincts(const Composition *c, const LienRecit *r, unsigned n)
{
    for (unsigned i=0;i<n;++i) {
        for (unsigned j=r[i].debut;j<c->termes[i].debut;++j) {
            if (!c->t.mots[j].majuscule || !ir_est(mot_recit(c,(int)j-1),"у в")) continue;
            for (unsigned k=0;k<i;++k)
                if (contient(c,r[k].debut,c->termes[k].debut,mot_recit(c,j))) return false;
        }
    }
    return true;
}

static bool meme_bien(const Composition *c, unsigned debut, unsigned fin, const char *forme)
{
    if (contient(c,debut,fin,forme)) return true;
    char nom[64];
    if (!nom_vesum(forme,'m',nom)) return false;
    for (unsigned j=debut;j<fin;++j) {
        char lemme[64];
        if ((nom_vesum(mot_recit(c,j),'f',lemme) || nom_vesum(mot_recit(c,j),'s',lemme)) &&
            !strcmp(lemme,nom)) return true;
    }
    return false;
}

/* Un même nom peut revenir à chaque date. Des propriétaires distincts
   interdisent de cumuler les apports au profit d'une seule personne. */
static bool meme_collecteur(const Composition *c, const char *nom)
{
    if (!contient(c,0,c->question,"збирає зібрав зібрала")) return false;
    bool present=false;
    for (unsigned j=0;j<c->question;++j) {
        if (!c->t.mots[j].majuscule) continue;
        const char *s=mot_recit(c,j);
        if (!strcmp(s,nom)) present=true;
        else if (!ir_est(s,"потім цього того наступного минулого у в на два три чотири")) return false;
    }
    return present;
}

/* Une question de possession ne demande pas toujours la somme.
   Identifier un même stock, des apports distincts ou une période
   couverte par le récit avant de cumuler les lignes. */
static bool cumul_demande(const Composition *c)
{
    unsigned q=c->question, fin=c->t.n, a=c->termes[0].debut;
    if (contient(c,q,fin,total) || contient(c,q,fin,"всі усі обидва обидві")) return true;
    if (contient(c,q,fin,"залишилось залишилися залишилося стало раніше буде")) return false;
    const char *bien=mot_recit(c,q+1);
    if (!etiquette(bien)) return false;
    if (c->n==2 && contient(c,q,fin,"дві два обох") &&
        contient(c,c->termes[0].fin,q,"другий друга друге") &&
        contient(c,c->termes[1].fin,q,"перший перша перше") &&
        contient(c,a,q,bien)) return true;
    if (contient(c,q,fin,"зараз тепер")) {
        bool naissance=contient(c,0,q,"народила народили") && contient(c,0,q,bien);
        bool capital=contient(c,q,fin,"капіталу грошей") && contient(c,0,q,"спочатку") &&
                     contient(c,0,q,"дав дала дали отримав отримала") &&
                     contient(c,0,q,"доларів гривень");
        if (naissance || capital) return true;
    }
    if (!contient(c,q,fin,"має зібрав зібрала колекції") ||
        !contient(c,0,q,"збирає зібрав зібрала зібрали")) return false;
    for (unsigned i=0;i<c->n;++i)
        if (!meme_bien(c,c->termes[i].fin,borne(c,i),bien)) return false;
    for (unsigned j=q+1;j<fin;++j)
        if (c->t.mots[j].majuscule && !meme_collecteur(c,mot_recit(c,j))) return false;
    return contient(c,a,q,jours) || contient(c,a,q,"року");
}

/* Le mot « ensemble » ne dit pas ce qu'il faut compter. Chaque nom
   explicite doit désigner la classe demandée ou l'un de ses membres. */
static bool inclure(const Composition *c, const char *nom, const char *classe)
{
    if (meme_classe(nom,classe)) return true;
    if (!strcmp(classe,"дерево")) return ir_est(nom,"груша слива вишня черешня абрикос персик");
    if (ir_est(classe,"квіти квітка")) return ir_est(nom,"петунія гераніум");
    if (!strcmp(classe,"учень") && contient(c,0,c->question,"учень учні учнів"))
        return ir_est(nom,"учениця хлопець дівчина хлопчик дівчинка");
    if (!strcmp(classe,"прилад") && contient(c,c->question,c->t.n,"столових"))
        return ir_est(nom,"тарілка чашка склянка ложка ніж виделка");
    if (!strcmp(classe,"блок") && contient(c,0,c->question,"набір набору") &&
        contient(c,0,c->question,"конструктора lego")) return !strcmp(nom,"частина");
    return false;
}

static bool nom_compte(const char *s, char nom[64])
{
    if (!strcmp(s,"гераніумів")) { strcpy(nom,"гераніум"); return true; }
    return nom_vesum(s,'m',nom) || nom_vesum(s,'f',nom) ||
           nom_vesum(s,'s',nom) || nom_vesum(s,'i',nom);
}

/* Une part ou un complément porte sur un objet déjà annoncé.
   Les montants génériques sont autorisés si la devise est explicite. */
bool objet_annonce(const Composition *c)
{
    unsigned q=c->question;
    if (!strcmp(mot_recit(c,q+1),",")) q+=2;
    if (strcmp(mot_recit(c,q),"скільки")) return true;
    ++q;
    while (q<c->t.n && (ir_est(mot_recit(c,q),total) || descriptif(mot_recit(c,q)))) ++q;
    const char *s=mot_recit(c,q);
    char objet[64];
    if (ir_est(s,"він вона вони у в")) return true;
    if (!strcmp(s,"грошей") && contient(c,0,c->question,"гривень доларів $ ₴ євро")) return true;
    if (!nom_vesum(s,'m',objet)) return contient(c,0,c->question,s);
    for (unsigned i=0;i<c->question;++i) {
        char nom[64];
        if (nom_compte(mot_recit(c,i),nom) && !strcmp(nom,objet)) return true;
    }
    return false;
}

/* Les qualificatifs et les adverbes précèdent parfois le nom.
   Un terme sans nom après une virgule hérite de son antécédent. */
static bool objet_du_total(const Composition *c)
{
    unsigned q=c->question+1;
    bool depense=false;
    while (q<c->t.n) {
        const char *mot=mot_recit(c,q);
        if (ir_est(mot,"витрачає витратив витратила витратили заплатив заплатила")) depense=true;
        else if (!ir_est(mot,total) && !ir_est(mot,"кількість усіх всіх вони він вона столових") &&
                 !nom_vesum(mot,'v',NULL)) break;
        ++q;
    }
    const char *s=mot_recit(c,q);
    if (!strcmp(s,"?") && depense) s="грошей";
    char classe[64];
    Grandeur unite=ir_unite(s);
    bool argent=ir_est(s,"грошей капіталу");
    bool longueur=ir_est(s,"товщина довжина висота ширина");
    /* Une question restreinte par un adjectif exige un sous-total. */
    if (descriptif(s) && nom_vesum(mot_recit(c,q+1),'m',NULL)) return false;
    if (!argent && !longueur && !unite.valeur.d && !nom_vesum(s,'m',classe))
        return !strcmp(s,"?") && contient(c,c->question,c->t.n,total);
    unsigned reconnus=0;
    for (unsigned i=0;i<c->n;++i) {
        unsigned j=c->termes[i].fin, fin=borne(c,i);
        while (j<fin && (ir_est(mot_recit(c,j),plus) || ir_est(mot_recit(c,j),moins) ||
                         descriptif(mot_recit(c,j)))) ++j;
        if (j==fin || ir_est(mot_recit(c,j),". , ніж у в на за і та а від з із")) continue;
        const char *mot=mot_recit(c,j);
        Grandeur mesure=ir_unite(mot);
        if (argent || longueur) {
            if (!mesure.dim.exposant[argent?ARGENT_IR:LONGUEUR_IR]) return false;
        } else if (unite.valeur.d) {
            if (!mesure.valeur.d || !ir_meme_dim(mesure.dim,unite.dim) ||
                !rat_egal(mesure.valeur,unite.valeur)) return false;
        } else {
            char nom[64];
            if (!nom_compte(mot,nom)) {
                if (nom_vesum(mot,'v',NULL) || nom_vesum(mot,'y',NULL)) continue;
                return false;
            }
            if (!inclure(c,nom,classe)) return false;
        }
        ++reconnus;
    }
    return reconnus>0;
}

bool relations_composees(Composition *c)
{
    RecitIR *t=&c->t;
    RegistreIR *g=&t->graphe;
    if (contient(c,0,t->n,"кожен")) {
        unsigned debut=c->termes[c->n-1].fin;
        if (contient(c,0,debut,"кожен") || !contient(c,debut,c->question,"лише тільки") ||
            !contient(c,debut,c->question,"одній одному") ||
            !contient(c,debut,c->question,"групі класі загоні")) return false;
    }
    if (contient(c,0,t->n,"% щодня щотижня кожного кожної кожну по кожна кожне"
                 " половина половину чверть третину третина відсотків відсотки"
                 " залишилося залишилось залишилися залишився витратив продав продала віддав віддала"
                 " різниця різницю решту решта середньому подвоїв подвоїла подвоює відсоток половиною щоденно") || !compatible(c)) return false;
    for (unsigned j=0;j<t->n;++j) {
        if (strcmp(mot_recit(c,j),"/")) continue;
        bool fraction=false;
        for (unsigned i=0;i<c->n;++i)
            if (j>c->termes[i].debut && j+1<c->termes[i].fin) fraction=true;
        if (!fraction) return false;
    }
    if (contient(c,c->question,t->n,"наскільки порівняно менше більше різних через вага вагу маса масу ціна ціною вартість") ||
        contient(c,c->termes[0].fin,c->question,"загальна загальний загальну") ||
        contient(c,c->termes[0].fin,c->question,"стільки однаково разом")) return false;
    bool somme=cumul_demande(c);
    if (!(somme ? objet_du_total(c) : objet_annonce(c))) return false;
    unsigned n=c->n;
    RefIR tout=0;
    if (!somme) {
        if (n<3) return false;
        if (!c->termes[n-1].facteur &&
            contient(c,c->termes[n-2].fin,c->termes[n-1].debut,total)) {
            tout=c->termes[--n].valeur;
        } else if (c->termes[0].lot && contient(c,0,c->termes[0].debut,"сховав сховала заховали") &&
                   contient(c,c->question,t->n,"заховано залишилося")) {
            tout=c->termes[0].valeur;
            --n;
            memmove(c->termes,c->termes+1,n*sizeof *c->termes);
            c->n=n;
        } else if (!c->termes[0].facteur && !c->termes[1].facteur &&
                   contient(c,0,c->termes[0].debut,"міститься містяться містить всього усього") &&
                   contient(c,c->termes[0].fin,c->termes[1].debut,"з із них якщо")) {
            tout=c->termes[0].valeur;
            --n;
            memmove(c->termes,c->termes+1,n*sizeof *c->termes);
            c->n=n;
        } else return false;
    }
    LienRecit r[TERMES_MAX]={0};
    for (unsigned i=0;i<n;++i)
        if (!decrire(c,i,&r[i]) || (r[i].lien && r[i].lien>=borne(c,i))) return false;
    if (tout && contient(c,c->termes[0].fin,c->question,"продали втратили загубили")) return false;
    if (!proprietaires_distincts(c,r,n)) return false;
    bool comparaison=false;
    RefIR zero=ir_constante(g,rat(0,1)), cumul=zero;
    for (unsigned i=0;i<n;++i) {
        TermeRecit x=c->termes[i];
        /* Une question portant sur une seule personne ne demande pas le
           total du groupe. Le nom doit être commun à toutes les lignes. */
        for (unsigned j=c->question+1;j<t->n;++j)
            if (t->mots[j].majuscule && contient(c,c->termes[0].fin,c->question,mot_recit(c,j))
                && !contient(c,r[i].debut,r[i].fin,mot_recit(c,j))
                && !meme_collecteur(c,mot_recit(c,j))) return false;
        g->ancre=(AncreIR){t->mots[x.debut].ancre.debut,t->mots[r[i].fin-1].ancre.fin};
        if (r[i].op) {
            if (x.facteur && g->noeuds[x.valeur].q.valeur.n<=g->noeuds[x.valeur].q.valeur.d) return false;
            int k=relative(c,r,i,n)?(int)i+1:antecedent(c,r,i);
            if (k<0) return false;
            comparaison=true;
            r[i].valeur=ir_calcul(g,r[k].valeur,r[i].op,x.valeur);
            if (!ir_controle(g,zero,'L',r[i].valeur)) return false;
        }
        if (g->noeuds[r[i].valeur].q.valeur.d!=1) return false;
        cumul=ir_calcul(g,cumul,'+',r[i].valeur);
    }
    if (!comparaison) return false;
    g->ancre=(AncreIR){t->mots[c->question].ancre.debut,t->mots[t->n-1].ancre.fin};
    if (somme) t->cible=cumul;
    else {
        t->cible=ir_calcul(g,tout,'-',cumul);
        if (!ir_controle(g,zero,'L',t->cible) ||
            !ir_controle(g,ir_calcul(g,cumul,'+',t->cible),'=',tout)) return false;
    }
    return !g->erreur;
}

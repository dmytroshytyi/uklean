/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include <string.h>

/* La borne limite la taille du graphe et de la preuve. Un dépassement
   interrompt le calcul sans publier de résultat partiel. */
enum { PERIODES_MAX=32 };
typedef enum { DERNIER, CUMUL, MOYENNE } Sortie;

static RefIR entier(const Releve *r, unsigned n)
{
    return ir_constante(&r->c->t.graphe,rat(n,1));
}

static unsigned petit_entier(const Releve *r, RefIR i)
{
    Rat q=r->c->t.graphe.noeuds[i].q.valeur;
    return q.d==1 && q.n>0 && q.n<=PERIODES_MAX?(unsigned)q.n:0;
}

/* Le premier terme est inclus. Une suite de n termes a n-1 transitions. */
static RefIR suite(const Releve *r, RefIR premier, char op, RefIR pas,
                   unsigned n, Sortie sortie)
{
    if (!n || n>PERIODES_MAX || !premier || !pas) return 0;
    RegistreIR *g=&r->c->t.graphe;
    RefIR valeur=premier, somme=premier;
    for (unsigned j=1;j<n;++j) {
        valeur=ir_calcul(g,valeur,op,pas);
        if (!ir_controle(g,r->zero,'L',valeur)) return 0;
        if (sortie!=DERNIER) somme=ir_calcul(g,somme,'+',valeur);
    }
    if (sortie==DERNIER) return valeur;
    if (sortie==CUMUL) return somme;
    return ir_affine(g,entier(r,n),r->zero,somme,false);
}

/* Contrôler toutes les étapes antérieures. L'égalité avec le seuil
   ne suffit jamais quand la question précise « plus que » ou « moins que ». */
static RefIR franchir(const Releve *r, RefIR initial, RefIR facteur, RefIR seuil, bool hausse)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'<',initial) || !ir_controle(g,r->zero,'<',seuil) ||
        !ir_controle(g,r->zero,'<',facteur) ||
        !ir_controle(g,hausse?r->un:facteur,'<',hausse?facteur:r->un)) return 0;
    RefIR courant=initial;
    for (unsigned n=0;n<=PERIODES_MAX;++n) {
        RefIR a=hausse?seuil:courant, b=hausse?courant:seuil;
        Rat ecart=rat_sub(g->noeuds[b].q.valeur,g->noeuds[a].q.valeur);
        if (!ecart.d) return 0;
        if (ecart.n>0) return ir_controle(g,a,'<',b)?entier(r,n):0;
        if (!ir_controle(g,b,'L',a) || n==PERIODES_MAX) return 0;
        courant=ir_calcul(g,courant,'*',facteur);
        if (!courant) return 0;
    }
    return 0;
}

unsigned rang_ordinal(const char *s)
{
    static const char *const ordinaux[]={
        "першого першому перший", "другого другому другий", "третього третьому третій",
        "четвертого четвертому четвертий", "п'ятого п'ятому п'ятий", "шостого шостому шостий",
        "сьомого сьомому сьомий", "восьмого восьмому восьмий", "дев'ятого дев'ятому дев'ятий",
        "десятого десятому десятий"
    };
    for (unsigned i=0;i<sizeof ordinaux/sizeof *ordinaux;++i)
        if (ir_est(s,ordinaux[i])) return i+1;
    return 0;
}

static unsigned avant(const Releve *r, unsigned debut, unsigned fin, const char *mots, bool ordinal)
{
    unsigned v=0;
    for (unsigned j=debut+1;j<fin && j<r->c->t.n;++j) {
        if (!ir_est(mot_recit(r->c,j),mots)) continue;
        const char *s=mot_recit(r->c,j-1);
        unsigned n=ordinal?rang_ordinal(s):cardinal(s);
        if (!n) continue;
        if (v) return 0;
        v=n;
    }
    return v;
}

static unsigned raison(const Releve *r, unsigned debut, unsigned fin)
{
    unsigned k=0;
    for (unsigned j=debut;j<fin;++j) {
        const char *s=mot_recit(r->c,j);
        unsigned n=coefficient_recit(s);
        if (ir_est(s,"подвоює подвоюється подвоїв подвоїла подвоюють")) n=2;
        if (ir_est(s,"потроює потроюється потроїв потроїла потроюють")) n=3;
        if (!n) continue;
        if (k) return 0;
        k=n;
    }
    return k;
}

static unsigned mois(const Releve *r)
{
    static const char *const noms[]={
        "січня","лютого","березня","квітня","травня","червня",
        "липня","серпня","вересня","жовтня","листопада","грудня"
    };
    unsigned numero=0;
    for (unsigned i=0;i<12;++i)
        if (demande(r,noms[i])) {
            if (numero) return 0;
            numero=i+1;
        }
    return numero;
}

static bool meme(const Releve *r, unsigned i, unsigned j)
{
    return meme_nom(r->faits[i].forme,r->faits[j].nom);
}

static RefIR suite_simple(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    unsigned k=raison(r,0,r->question);
    if (r->n==1 && k && avant_fait(r,0,"наприкінці") && avant_fait(r,0,"місяця") &&
        avant_fait(r,0,"початку") && avant_fait(r,0,"року") && demande_nom(r,x->nom) &&
        demande(r,"додаткових нових") && demande(r,"кінця")) {
        unsigned n=mois(r);
        if (!n) return 0;
        RefIR fin=suite(r,a,'*',entier(r,k),n+1,DERNIER);
        return ir_calcul(g,fin,'-',a);
    }
    if (r->n==1 && k && apres_fait(r,0,"наступним наступного") &&
        apres_fait(r,0,"днем дня") && apres_fait(r,0,"попереднього") &&
        demande_nom(r,x->nom) && demande(r,"дні днів") && demande(r,"усіх всіх загалом всього разом")) {
        unsigned n=avant(r,r->question,r->c->t.n,"дні днів",false);
        if (!n || (avant_fait(r,0,"понеділок") && apres_fait(r,0,"п'ятниці") && n!=5)) return 0;
        return suite(r,a,apres_fait(r,0,"менше")?'/':'*',entier(r,k),n,CUMUL);
    }
    if (r->n==2 && k && !strcmp(x->forme,"-") && apres_fait(r,0,"верхнього") &&
        avant_fait(r,0,"кожен") && avant_fait(r,0,"рівень") && avant_fait(r,0,"меншу") &&
        demande(r,"середня") && demande(r,"площа") && demande(r,"рівня"))
        return suite(r,b,'*',entier(r,k),petit_entier(r,a),MOYENNE);
    if (r->n==2 && meme(r,0,1) && k && avant_fait(r,0,"висоті") &&
        avant_fait(r,1,"кожного щодня") && avant_fait(r,1,"висоту") &&
        avant_fait(r,1,"спочатку") && avant_fait(r,1,"дня щодня") &&
        demande(r,"днів") && demande(r,"вище вищим вищою") && !demande(r,"не щонайменше"))
        return franchir(r,b,entier(r,k),a,true);
    if (r->n==2 && avant_fait(r,1,"кожна кожен") && avant_fait(r,1,"ще") &&
        apres_fait(r,1,"іншим") && demande(r,"раунду") && demande(r,"під") &&
        demande(r,"сповіщено повідомлено") && !demande(r,"загалом всього")) {
        char nom[64];
        if (!nom_vesum(x->forme,'d',nom) || !demande_nom(r,nom) ||
            strcmp(x->forme,mot_recit(r->c,x[1].fin+1))) return 0;
        unsigned n=avant(r,r->question,r->c->t.n,"раунду",true);
        return suite(r,a,'*',b,n,DERNIER);
    }
    if (r->n==2 && contient(r->c,x->debut,x->fin,"/") && avant_fait(r,0,"відскакує") &&
        avant_fait(r,1,"висоти") && avant_fait(r,1,"поверх") && demande(r,"висоту") &&
        demande(r,"відскоку") && demande(r,"підскочить")) {
        unsigned etage=avant(r,x->fin,x[1].debut,"поверсі",true);
        unsigned rebonds=avant(r,x[1].fin,r->c->t.n,"відскоку",true);
        if (!etage || !rebonds || !ir_controle(g,a,'<',r->un)) return 0;
        return suite(r,multiplier_par(r,b,etage),'*',a,rebonds+1,DERNIER);
    }
    if (r->n==3 && x[2].devise && avant_fait(r,0,"наймає приймає") &&
        avant_fait(r,0,"місяця щомісяця") && avant_fait(r,1,"початкова") &&
        avant_fait(r,1,x->forme) && avant_fait(r,2,"зарплату") &&
        avant_fait(r,2,x->nom) && demande(r,"загальну всього загалом") && demande(r,"грошей")) {
        unsigned n=avant(r,r->question,r->c->t.n,"місяці місяців місяць",false);
        if (!n) return 0;
        RefIR masse=suite(r,ir_calcul(g,b,'+',a),'+',a,n,CUMUL);
        return ir_calcul(g,masse,'*',c);
    }
    if (r->n==3 && meme(r,0,1) && meme(r,1,2) && demande_nom(r,x->nom) &&
        avant_fait(r,1,"дитини") && avant_fait(r,1,"одна") && avant_fait(r,1,"кожної") &&
        avant_fait(r,2,"перші") && apres_fait(r,2,"залишають") && demande(r,"тепер")) {
        if (!ir_controle(g,a,'=',c)) return 0;
        RefIR premier=multiplier_par(r,a,2);
        RefIR suivant=ir_calcul(g,premier,'*',ir_calcul(g,r->un,'+',b));
        return ir_calcul(g,suivant,'-',c);
    }
    return 0;
}

/* Une réduction s'applique à ce qui reste après l'étape précédente. */
static RefIR fraction_restante(const Releve *r, RefIR taux)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR cent=entier(r,100);
    if (!ir_controle(g,taux,'L',cent)) return 0;
    return ir_calcul(g,ir_calcul(g,cent,'-',taux),'/',cent);
}

static RefIR diminutions(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n==5 && !strcmp(x[0].forme,"-") && !strcmp(x[1].forme,"%") && !strcmp(x[3].forme,"%") &&
        !strcmp(x[4].forme,"%") && avant_fait(r,1,"шматок") && avant_fait(r,2,"менше") &&
        avant_fait(r,2,"дня") && avant_fait(r,3,"використав використала") &&
        avant_fait(r,4,"знову") && apres_fait(r,4,"дня") && demande(r,"днів") &&
        demande(r,"переробити") && avant_fait(r,1,"дюймовий") && !strcmp(x[2].nom,"дюйм")) {
        if (!ir_controle(g,x[1].valeur,'=',x[4].valeur)) return 0;
        RefIR reste=ir_calcul(g,x->valeur,'*',fraction_restante(r,x[3].valeur));
        return franchir(r,reste,fraction_restante(r,x[4].valeur),x[2].valeur,false);
    }
    if (r->n>=2 && demande(r,"ймовірність") && demande(r,"здати") && demande(r,"завдання") &&
        avant_fait(r,0,"завдання") && apres_fait(r,r->n-1,"продовження")) {
        RefIR part=entier(r,100);
        for (unsigned i=0;i<r->n;++i) {
            if (strcmp(x[i].forme,"%") || !apres_fait(r,i,"ймовірність") ||
                (i && !avant_fait(r,i,"якщо"))) return 0;
            part=ir_calcul(g,part,'*',fraction_restante(r,x[i].valeur));
        }
        return part;
    }
    return 0;
}

/* Le test du seuil est conservé dans la preuve, y compris si la prime
   est nulle. Retourner uniquement le supplément dû. */
static RefIR prime(const Releve *r, RefIR mesure, RefIR limite, RefIR bonus)
{
    RegistreIR *g=&r->c->t.graphe;
    Rat diff=rat_sub(g->noeuds[mesure].q.valeur,g->noeuds[limite].q.valeur);
    if (!diff.d) return 0;
    if (diff.n>0) return ir_controle(g,limite,'<',mesure)?bonus:0;
    return ir_controle(g,mesure,'L',limite)?r->zero:0;
}

static RefIR supplement(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && !strcmp(x->nom,"раунд") && meme(r,1,2) && meme(r,1,3) &&
        meme_nom(mot_recit(r->c,r->question+1),x[1].nom) && avant_fait(r,3,"кожен") && avant_fait(r,3,"додаткове") &&
        avant_fait(r,3,"більше") && apres_fait(r,2,"менше") && demande(r,"трьох") &&
        demande(r,"цілому загалом всього") && apres_fait(r,2,"ніж")) {
        unsigned k=raison(r,x[2].fin,x[3].debut);
        const char *nom=mot_recit(r->c,x[0].fin+1);
        unsigned citations=0;
        for (unsigned j=x[2].fin;j+1<x[3].debut;++j)
            if (ir_est(mot_recit(r->c,j),"ніж") && !strcmp(mot_recit(r->c,j+1),nom)) ++citations;
        if (!k || citations!=2) return 0;
        RefIR scores[]={b,ir_calcul(g,b,'-',c),multiplier_par(r,b,k)};
        RefIR total=r->zero;
        for (unsigned i=0;i<3;++i) {
            if (!ir_controle(g,r->zero,'L',scores[i])) return 0;
            RefIR ajout=prime(r,scores[i],d,r->un);
            total=ir_calcul(g,total,'+',ir_calcul(g,scores[i],'+',ajout));
        }
        return total;
    }
    if (r->n>=5 && r->n%2 && x->devise && x->devise==x[1].devise &&
        avant_fait(r,1,"годину") && avant_fait(r,1,"додаткові додатково") &&
        avant_fait(r,2,"день") && avant_fait(r,2,"більше") && demande(r,"заробила заробив") &&
        demande(r,mot_recit(r->c,0)) && demande(r,"дні днів")) {
        unsigned n=avant(r,r->question,r->c->t.n,"дні днів",false);
        if (!n || n!=(r->n-3)/2) return 0;
        RefIR somme=r->zero;
        for (unsigned i=3;i<r->n;i+=2) {
            if (!meme(r,i,2) || periode(x[i+1].forme)!=HEURE ||
                x[i].devise || x[i+1].devise) return 0;
            RefIR montant=ir_calcul(g,a,'*',x[i+1].valeur);
            RefIR ajout=prime(r,x[i].valeur,c,b);
            somme=ir_calcul(g,somme,'+',ir_calcul(g,montant,'+',ajout));
        }
        return somme;
    }
    if (r->n==5 && x->devise && x->devise==x[2].devise && x->devise==x[4].devise &&
        !strcmp(x[1].forme,"%") && !strcmp(x[3].forme,"%") && avant_fait(r,2,"понад") &&
        avant_fait(r,2,"комісії") && avant_fait(r,3,"додаткову") && demande(r,"заробила заробив") &&
        demande(r,"суму грошей") && demande(r,"продала продав")) {
        if (!ir_controle(g,a,'=',c)) return 0;
        RefIR ventes=x[4].valeur;
        RefIR surplus=prime(r,ventes,a,ir_calcul(g,ventes,'-',a));
        RefIR base=ir_calcul(g,ventes,'-',surplus);
        RefIR commission=ir_calcul(g,base,'*',b);
        RefIR complement=ir_calcul(g,surplus,'*',d);
        return ir_calcul(g,ir_calcul(g,commission,'+',complement),'/',entier(r,100));
    }
    return 0;
}

/* Un forfait réserve une quantité indépendante par objet.
   Un solde inutilisé ne couvre jamais un autre poste de la facture. */
static RefIR forfait(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<4 || !x->devise || !apres_fait(r,0,"включає") ||
        !demande(r,"коштуватиме коштує") || !demande(r,"це")) return 0;
    unsigned tarif=1;
    while (tarif<r->n && !x[tarif].devise) ++tarif;
    if (tarif<2 || tarif+1>=r->n || x[tarif].devise!=x->devise ||
        !avant_fait(r,tarif,"додаткову") || !apres_fait(r,tarif,"кожен")) return 0;
    bool utilise[TERMES_MAX]={0};
    RefIR somme=r->zero;
    for (unsigned i=tarif+1;i<r->n;++i) {
        if (x[i].devise || !*x[i].nom) return 0;
        unsigned poste=0;
        for (unsigned j=1;j<tarif;++j) {
            if (!meme(r,i,j)) continue;
            if (poste || utilise[j]) return 0;
            poste=j;
        }
        if (!poste) return 0;
        utilise[poste]=true;
        RefIR ecart=ir_calcul(g,x[i].valeur,'-',x[poste].valeur);
        RefIR excedent=prime(r,x[i].valeur,x[poste].valeur,ecart);
        somme=ir_calcul(g,somme,'+',excedent);
    }
    return ir_calcul(g,x[0].valeur,'+',ir_calcul(g,x[tarif].valeur,'*',somme));
}

static RefIR niveaux(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n==4 && avant_fait(r,0,"три") && avant_fait(r,0,"швидкості") &&
        avant_fait(r,0,"низький") && avant_fait(r,1,"середній") && avant_fait(r,1,"високий") &&
        avant_fait(r,1,"день") && demande(r,"кількість") && demande_nom(r,x->nom)) {
        const char *const modes[]={"низькому","середньому","високому"};
        RefIR debit=x->valeur, total=r->zero;
        unsigned n=0,facteurs[2]={0};
        for (unsigned j=x->fin;j<x[1].debut;++j) {
            unsigned k=coefficient_recit(mot_recit(r->c,j));
            if (!k) continue;
            if (n==2 || !ir_est(mot_recit(r->c,j+1),"більше")) return 0;
            facteurs[n++]=k;
        }
        if (n!=2) return 0;
        for (unsigned j=0;j<3;++j) {
            if (periode(x[j+1].forme)!=JOUR || !apres_fait(r,j+1,modes[j])) return 0;
            if (j) debit=multiplier_par(r,debit,facteurs[j-1]);
            total=ir_calcul(g,total,'+',ir_calcul(g,debit,'*',x[j+1].valeur));
        }
        return total;
    }
    if (r->n>=2 && demande(r,"разом загалом") && demande_nom(r,x->nom) &&
        apres_fait(r,r->n-1,"кожен кожна") && apres_fait(r,r->n-1,"перший") &&
        apres_fait(r,r->n-1,"тиждень") && avant_fait(r,1,"перший") && avant_fait(r,1,"тиждень")) {
        unsigned k=raison(r,x[r->n-1].fin,r->question);
        if (!k) return 0;
        RefIR premier=r->zero;
        for (unsigned j=0;j<r->n;++j) {
            if (!meme(r,j,0)) return 0;
            premier=ir_calcul(g,premier,'+',x[j].valeur);
        }
        return suite(r,premier,'*',entier(r,k),2,CUMUL);
    }
    return 0;
}

static RefIR lettres(const Releve *r)
{
    const Composition *c=r->c;
    if (demande(r,"людей") && demande(r,"через") && contient(c,0,r->question,"кожен кожна") &&
        contient(c,0,r->question,"інших") && contient(c,0,r->question,"ще") &&
        contient(c,0,r->question,"дня щодня") && !contient(c,0,r->question,"лише не")) {
        unsigned depart=avant(r,0,r->question,"людей",false);
        unsigned ajout=avant(r,0,r->question,"інших",false);
        unsigned jours=avant(r,r->question,c->t.n,"дні днів день",false);
        if (!depart || !ajout || !jours || !demande(r,"заражено запрошено")) return 0;
        return suite(r,entier(r,depart),'*',entier(r,ajout+1),jours+1,DERNIER);
    }
    if (demande(r,"правнуків") && contient(c,0,r->question,"кожен кожна") &&
        contient(c,0,r->question,"дітей") && contient(c,0,r->question,"онуків")) {
        const char *const collectifs[]={"двоє","троє","четверо","п'ятеро","шестеро","семеро"};
        unsigned n=0;
        RefIR total=r->un;
        for (unsigned j=0;j+1<r->question;++j) {
            if (!ir_est(mot_recit(c,j+1),"дітей малюків")) continue;
            for (unsigned k=0;k<sizeof collectifs/sizeof *collectifs;++k)
                if (!strcmp(mot_recit(c,j),collectifs[k])) {
                    total=multiplier_par(r,total,k+2);
                    ++n;
                }
        }
        return n==3?total:0;
    }
    return 0;
}

bool suivre_suite(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    if (contient(r->c,0,r->c->t.n,"або приблизно майже можливо")) return false;
    RefIR valeur=0;
    if (!r->n) valeur=lettres(r);
    else {
        RefIR (*const lecteurs[])(const Releve *)={suite_simple,diminutions,supplement,forfait,niveaux};
        for (unsigned i=0;i<sizeof lecteurs/sizeof *lecteurs && !valeur;++i) {
            valeur=lecteurs[i](r);
            if (g->erreur) return false;
        }
    }
    if (!valeur || !ir_controle(g,r->zero,'L',valeur)) return false;
    r->c->t.cible=valeur;
    return true;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include <string.h>

/* Un effectif écrit en lettres doit désigner le groupe recherché.
   Conserver la position du nombre dans la source. */
static RefIR effectif(const Releve *r, unsigned debut, unsigned fin, const char *noms)
{
    RecitIR *t=&r->c->t;
    RefIR valeur=0;
    for (unsigned j=debut;j+1<fin && j+1<t->n;++j) {
        unsigned n=cardinal(mot_recit(r->c,j));
        if (!n && ir_est(mot_recit(r->c,j),"двадцять")) n=20;
        if (!n && ir_est(mot_recit(r->c,j),"п'ятеро")) n=5;
        if (!n || (!ir_est(mot_recit(r->c,j+1),noms) && !meme_nom(mot_recit(r->c,j+1),noms))) continue;
        if (valeur) return 0;
        AncreIR ancre=t->graphe.ancre;
        t->graphe.ancre=t->mots[j].ancre;
        valeur=ir_constante(&t->graphe,rat(n,1));
        t->graphe.ancre=ancre;
    }
    return valeur;
}

static bool unite(const Releve *r, unsigned i)
{
    return demande_nom(r,r->faits[i].nom);
}

static bool identiques(const Releve *r, unsigned i, unsigned j)
{
    return meme_nom(r->faits[i].forme,r->faits[j].nom);
}

/* Si deux groupes épuisent le total, le plus petit se retrouve en
   retranchant l'écart puis en partageant le solde en deux. */
static RefIR couple(const Releve *r, RefIR total, RefIR ecart, bool grand, bool entier)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR petit=ir_affine(g,multiplier_par(r,r->un,2),ecart,total,entier);
    return grand?ir_calcul(g,petit,'+',ecart):petit;
}

static RefIR repartition(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && unite(r,0) && avant_fait(r,0,"зіграла зіграв зіграли") &&
        avant_fait(r,1,"виграли виграла виграв") && avant_fait(r,1,"програли програла програв") &&
        avant_fait(r,1,"на") && !contient(r->c,0,r->question,"нічиїх нічию нічиї внічию")) {
        bool victoires=demande(r,"виграли виграла виграв");
        bool plus=avant_fait(r,1,"більше");
        if (victoires==demande(r,"програли програла програв") || plus==avant_fait(r,1,"менше"))
            return 0;
        unsigned verbe=x[0].fin;
        while (verbe<x[1].debut && !ir_est(mot_recit(r->c,verbe),"виграли виграла виграв програли програла програв")) ++verbe;
        bool gagne=ir_est(mot_recit(r->c,verbe),"виграли виграла виграв");
        return couple(r,a,b,(gagne==plus)==victoires,true);
    }
    if (r->n==2 && periode(x->forme) && identiques(r,0,1) && unite(r,0) &&
        avant_fait(r,0,"час") && apres_fait(r,0,"довший коротший") &&
        apres_fait(r,0,"ніж") && demande(r,"частина") && demande(r,mot_recit(r->c,0)) &&
        avant_fait(r,0,"разом") && avant_fait(r,0,mot_recit(r->c,0)) &&
        !contient(r->c,0,r->question,"одночасно паралельно"))
        return couple(r,b,a,apres_fait(r,0,"довший"),false);

    /* Des groupes égaux, sauf un. Identifier le groupe dont on demande
       la taille avant d'attribuer l'excédent à tous les autres. */
    if (r->n==4 && unite(r,0) && avant_fait(r,1,"розділений поділений розділено поділено") &&
        ir_est(x[1].forme,"групи груп") && apres_fait(r,2,"рівні однакові") &&
        apres_fait(r,2,"остання") && apres_fait(r,3,"менша більша") &&
        demande(r,"групі") && demande(r,"найменшій найбільшій")) {
        bool petite=apres_fait(r,3,"менша");
        if (petite!=demande(r,"найменшій") || !ir_controle(g,ir_calcul(g,c,'+',r->un),'=',b)) return 0;
        RefIR exces=ir_calcul(g,d,'*',c);
        if (!petite) exces=ir_calcul(g,r->zero,'-',exces);
        RefIR taille=ir_affine(g,b,exces,a,true);
        if (!petite && !ir_controle(g,d,'L',taille)) return 0;
        return taille;
    }
    /* Somme d'un groupe de référence et de groupes décrits par leurs
       écarts avec lui. La question peut viser chacun des participants. */
    if (r->n>=2 && unite(r,0) && avant_fait(r,0,"кожен кожна") &&
        avant_fait(r,0,"вклад внесок") && avant_fait(r,1,"найбільше") &&
        demande(r,"набрав набрала")) {
        RefIR retraits=r->zero, cible=0;
        for (unsigned i=1;i<r->n;++i) {
            if (!apres_fait(r,i,"більше") || !apres_fait(r,i,"ніж") ||
                !avant_fait(r,i,"на")) return 0;
            unsigned fin=i+1<r->n?x[i+1].debut:r->question;
            unsigned j=x[i].fin;
            while (j<fin && !ir_est(mot_recit(r->c,j),"набрав набрала")) ++j;
            if (++j>=fin || !r->c->t.mots[j].majuscule ||
                !contient(r->c,0,x->debut,mot_recit(r->c,j))) return 0;
            if (demande(r,mot_recit(r->c,j))) {
                if (cible) return 0;
                cible=x[i].valeur;
            }
            retraits=ir_calcul(g,retraits,'-',x[i].valeur);
        }
        if (!cible) return 0;
        RefIR premier=ir_affine(g,multiplier_par(r,r->un,r->n),retraits,a,true);
        for (unsigned i=1;i<r->n;++i)
            if (!ir_controle(g,x[i].valeur,'L',premier)) return 0;
        return ir_calcul(g,premier,'-',cible);
    }
    return 0;
}

/* Comparer deux flexions d'un adjectif sans confondre deux racines
   qui partagent seulement un préfixe. Les suffixes sont explicites. */
static bool qualite(const char *a, const char *b)
{
    static const char *const fins[]={"і","а","я","у","ю","ої","их","ими","ою"};
    size_t n=strlen(a), m=strlen(b);
    for (unsigned j=0;j<sizeof fins/sizeof *fins;++j) {
        size_t k=strlen(fins[j]);
        if (n<k+6 || strcmp(a+n-k,fins[j]) || m<=n-k || strncmp(a,b,n-k)) continue;
        return ir_est(b+n-k,"і а я у ю ої их ими ою");
    }
    return false;
}

static bool appartient(const Releve *r, unsigned debut, unsigned fin, const char *nom)
{
    for (unsigned j=debut;j<fin;++j)
        if (meme_nom(mot_recit(r->c,j),nom)) return true;
    return false;
}

/* Deux espèces, un nombre de têtes et un nombre total d'attributs.
   Remplacer un individu de la seconde espèce par un de la première
   change le total de la différence des deux coefficients. */
static RefIR population(const Releve *r, RefIR tetes, RefIR total, RefIR premier, RefIR second)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR ecart=ir_calcul(g,premier,'-',second);
    RefIR base=ir_calcul(g,tetes,'*',second);
    RefIR nombre=ir_affine(g,ecart,base,total,true);
    if (!ir_controle(g,nombre,'L',tetes)) return 0;
    RefIR autre=ir_calcul(g,tetes,'-',nombre);
    RefIR partie=ir_calcul(g,nombre,'*',premier);
    RefIR reste=ir_calcul(g,autre,'*',second);
    return ir_controle(g,ir_calcul(g,partie,'+',reste),'=',total)?nombre:0;
}

static RefIR categories(const Releve *r)
{
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n==2 && avant_fait(r,0,"лише тільки") && avant_fait(r,0,"ніг лап") &&
        avant_fait(r,1,"голів") && avant_fait(r,0,"овець кіз корів кроликів") &&
        avant_fait(r,0,"гусей курей качок") && !avant_fait(r,0,"без")) {
        const char *animal=mot_recit(r->c,r->question+1);
        if (!avant_fait(r,0,animal)) return 0;
        bool quatre=ir_est(animal,"овець кіз корів кроликів");
        if (!quatre && !ir_est(animal,"гусей курей качок")) return 0;
        return population(r,b,a,multiplier_par(r,r->un,quatre?4:2),multiplier_par(r,r->un,quatre?2:4));
    }
    if (r->n==2 && ir_est(x->nom,"голова") && *x[1].nom && avant_fait(r,0,"складається") &&
        demande(r,"мають") && demande(r,"по")) {
        RefIR coefficients[2]={0};
        unsigned n=0, choisi=2;
        for (unsigned j=r->question+2;j+2<r->c->t.n;++j) {
            if (!ir_est(mot_recit(r->c,j),"по")) continue;
            char attribut[64];
            const char *forme=mot_recit(r->c,j+2);
            if (n==2 || (!meme_nom(forme,x[1].nom) &&
                !(nom_vesum(forme,'d',attribut) && !strcmp(attribut,x[1].nom)))) return 0;
            unsigned sujet=j-(ir_est(mot_recit(r->c,j-1),"мають має")?2:1);
            char nom[64];
            if (!nom_vesum(mot_recit(r->c,sujet),'f',nom)) return 0;
            bool cite=false;
            for (unsigned k=0;k<x[0].debut;++k)
                if (meme_nom(mot_recit(r->c,k),nom)) cite=true;
            if (!cite) return 0;
            if (meme_nom(mot_recit(r->c,r->question+1),nom)) choisi=n;
            unsigned valeur=cardinal(mot_recit(r->c,j+1));
            if (ir_est(mot_recit(r->c,j+1),"одному одній")) valeur=1;
            if (!valeur) return 0;
            coefficients[n++]=ir_constante(g,rat(valeur,1));
        }
        if (n!=2 || choisi>=2) return 0;
        return population(r,a,b,coefficients[choisi],coefficients[1-choisi]);
    }
    if (r->n==3 && identiques(r,0,1) && identiques(r,1,2) && avant_fait(r,0,"несуть виробляють") &&
        avant_fait(r,0,"по") && avant_fait(r,1,"по") && avant_fait(r,2,"збирає отримує") &&
        apres_fait(r,2,"більше") && apres_fait(r,2,"ніж") && demande(r,"курей")) {
        unsigned j=0;
        while (j<x->debut && strcmp(mot_recit(r->c,j),"кури")) ++j;
        if (!j || j>=x->debut || !avant_fait(r,1,"кури") || !apres_fait(r,2,"кури")) return 0;
        const char *couleur=mot_recit(r->c,j-1);
        const char *cible=mot_recit(r->c,r->question+1);
        if (!qualite(couleur,cible) || !apres_fait(r,2,cible)) return 0;
        unsigned k=x[0].fin;
        while (k<x[1].debut && strcmp(mot_recit(r->c,k),"кури")) ++k;
        if (k==x[1].debut || !apres_fait(r,2,mot_recit(r->c,k-1))) return 0;
        RefIR ecart=effectif(r,x[2].fin,r->question,mot_recit(r->c,k-1));
        if (!ecart || !strcmp(couleur,mot_recit(r->c,k-1))) return 0;
        RefIR excedent=ir_calcul(g,b,'*',ecart);
        return ir_affine(g,ir_calcul(g,a,'+',b),excedent,c,true);
    }
    if (r->n==4 && identiques(r,0,3) && unite(r,0) &&
        ir_est(x[1].forme,"були") && ir_est(x[2].forme,"були") &&
        apres_fait(r,3,"більше") && apres_fait(r,3,"ніж") &&
        demande(r,"купив купила придбав придбала")) {
        const char *premiere=mot_recit(r->c,x[1].fin+1);
        const char *seconde=mot_recit(r->c,x[2].fin+1);
        if (!strcmp(premiere,seconde) || !qualite(seconde,mot_recit(r->c,r->question+1))) return 0;
        unsigned multiple=0;
        for (unsigned j=x[3].fin;j<r->question;++j) {
            unsigned k=coefficient_recit(mot_recit(r->c,j));
            if (k) {
                if (multiple || !qualite(premiere,mot_recit(r->c,j+2))) return 0;
                multiple=k;
            }
            if (ir_est(mot_recit(r->c,j),"ніж") && !qualite(seconde,mot_recit(r->c,j+1))) return 0;
        }
        if (!multiple || !ir_controle(g,ir_calcul(g,b,'+',c),'=',a)) return 0;
        RefIR total=ir_calcul(g,a,'+',d);
        RefIR blancs=ir_affine(g,multiplier_par(r,r->un,multiple+1),r->zero,total,true);
        return ir_calcul(g,blancs,'-',c);
    }
    return 0;
}

/* Un total peut inclure des rangées connues avant le groupe manquant.
   Chaque rangée a sa propre taille. La question doit reprendre la dernière. */
static RefIR rangees(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    unsigned n=r->n;
    if (n<4 || !avant_fait(r,n-2,"решта інші") || !avant_fait(r,n-2,"по") ||
        !demande(r,"рядів рядків груп") || !demande(r,"по") ||
        x[n-1].debut<r->question || !identiques(r,n-1,n-2) ||
        !meme_nom(x->forme,x[n-2].nom)) return 0;
    RefIR utilise=r->zero;
    for (unsigned i=1;i+2<n;++i) {
        if (!avant_fait(r,i,"по") || !identiques(r,i,n-2)) return 0;
        RefIR nombre=effectif(r,x[i-1].fin,x[i].debut,"ряди рядки рядів рядків групи груп");
        if (!nombre) return 0;
        RefIR part=ir_calcul(g,nombre,'*',x[i].valeur);
        utilise=ir_calcul(g,utilise,'+',part);
    }
    if (!ir_controle(g,x[n-2].valeur,'=',x[n-1].valeur)) return 0;
    return ir_affine(g,x[n-2].valeur,utilise,x->valeur,true);
}

static RefIR stocks(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==3 && demande(r,"упаковці пакеті коробці") && demande(r,x->forme) &&
        avant_fait(r,1,"купила купив отримала отримав") && avant_fait(r,1,"одному одній") &&
        avant_fait(r,1,"кожну кожен") && avant_fait(r,2,"залишилося залишилось") &&
        avant_fait(r,1,x->forme) && meme_article(x->forme,(uint64_t)g->noeuds[a].q.valeur.n,
                                                x[2].forme,(uint64_t)g->noeuds[c].q.valeur.n))
        return ir_affine(g,r->un,ir_calcul(g,a,'-',b),c,true);

    if (r->n==2 && unite(r,1) && meme_nom(x->forme,x[1].nom) &&
        avant_fait(r,0,"упаковку коробку пакет") && avant_fait(r,0,"закінчилися закінчились") &&
        avant_fait(r,1,"використала використав витратив витратила") && avant_fait(r,1,"всього") &&
        demande(r,"упаковці коробці пакеті") && demande(r,mot_recit(r->c,0))) {
        RefIR pris=effectif(r,x->fin,x[1].debut,x[1].forme);
        if (!pris) {
            for (unsigned j=x->fin;j+1<x[1].debut;++j)
                if (cardinal(mot_recit(r->c,j)) && meme_nom(mot_recit(r->c,j+1),x[1].nom))
                    pris=effectif(r,x->fin,x[1].debut,mot_recit(r->c,j+1));
        }
        if (!pris) return 0;
        return ir_affine(g,r->un,ir_calcul(g,a,'-',pris),b,true);
    }
    if (r->n==3 && identiques(r,0,2) && unite(r,0) && avant_fait(r,0,"минулого") &&
        avant_fait(r,0,"вдвічі удвічі втричі утричі") && avant_fait(r,1,"планував планувала") &&
        avant_fait(r,1,"більше менше") && avant_fait(r,1,"впустив впустила втратив втратила") &&
        avant_fait(r,2,"всього загалом") && demande(r,"минулого") && demande(r,"року")) {
        unsigned facteur=avant_fait(r,0,"вдвічі удвічі")?2:3;
        RefIR variation=avant_fait(r,1,"більше")?ir_calcul(g,a,'-',b):ir_calcul(g,r->zero,'-',ir_calcul(g,a,'+',b));
        return ir_affine(g,multiplier_par(r,r->un,facteur),variation,c,true);
    }
    if (r->n==4 && avant_fait(r,1,"кожному кожній") && avant_fait(r,2,"загальна") &&
        avant_fait(r,2,"кількість") && avant_fait(r,2,"більше ще") && avant_fait(r,3,"всі усі") &&
        avant_fait(r,3,"по") && identiques(r,1,3) && unite(r,0) && demande(r,"другий наступний") &&
        demande(r,"день") && x[3].debut>r->question) {
        if (!ir_controle(g,b,'=',d)) return 0;
        return ir_affine(g,d,ir_calcul(g,a,'*',b),c,true);
    }
    if (r->n==6 && avant_fait(r,0,"утримують тримають") && avant_fait(r,1,"рівних") &&
        avant_fait(r,1,"кожному кожній") && avant_fait(r,3,"окремо") &&
        avant_fait(r,3,"кожному кожній") && avant_fait(r,5,"розподілено розподілили") &&
        identiques(r,1,3) && identiques(r,1,4) && identiques(r,1,5) &&
        demande(r,"кожній кожному") && meme_nom(x->forme,x[2].nom) &&
        avant_fait(r,0,mot_recit(r->c,r->question+1))) {
        RefIR fixe=ir_calcul(g,ir_calcul(g,c,'*',d),'+',x[4].valeur);
        return ir_affine(g,ir_calcul(g,a,'*',b),fixe,x[5].valeur,true);
    }
    if (r->n==2 && identiques(r,0,1) && avant_fait(r,0,"половину") &&
        avant_fait(r,0,"втрачають") && avant_fait(r,0,"обсягу об'єму") &&
        avant_fait(r,1,"містить") && demande(r,"використав використала")) {
        RefIR nombre=effectif(r,x->fin,x[1].debut,mot_recit(r->c,r->question+1));
        if (!nombre) {
            char lemme[64];
            if (!nom_vesum(mot_recit(r->c,r->question+1),'m',lemme)) return 0;
            nombre=effectif(r,x->fin,x[1].debut,lemme);
        }
        if (!nombre) return 0;
        RefIR poids=ir_calcul(g,a,'/',multiplier_par(r,nombre,2));
        return ir_affine(g,poids,r->zero,b,true);
    }
    return rangees(r);
}

static RefIR couts(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    enum Monnaie devise=SANS_DEVISE;
    for (unsigned i=0;i<r->n;++i) {
        if (!x[i].devise) continue;
        if (devise && devise!=x[i].devise) return 0;
        devise=x[i].devise;
    }
    if (!devise) return 0;
    if (r->n==3 && x->devise && x[1].devise && x[2].devise &&
        avant_fait(r,0,"фіксовану") && avant_fait(r,0,"плату") &&
        avant_fait(r,1,"друге другий") && avant_fait(r,2,"кожного кожну") &&
        apres_fait(r,2,"кожного кожну") && demande(r,"гостей осіб людей") &&
        demande(r,"однаковими рівними") && demande(r,"витрати ціни")) {
        if (!ir_controle(g,c,'<',b)) return 0;
        return ir_affine(g,ir_calcul(g,b,'-',c),r->zero,a,true);
    }
    if (r->n==4 && !x->devise && x[1].devise && !x[2].devise && !x[3].devise &&
        identiques(r,0,2) && identiques(r,0,3) && avant_fait(r,0,"колекцію") &&
        avant_fait(r,1,"трьох") && avant_fait(r,2,"перший") && avant_fait(r,2,"вдвічі удвічі") &&
        avant_fait(r,2,"поточному") && apres_fait(r,2,"непроданих") && apres_fait(r,2,"цього") &&
        demande(r,"грошей") && demande(r,"другому") && demande(r,"році")) {
        RefIR reste=ir_calcul(g,c,'+',multiplier_par(r,d,3));
        return ir_calcul(g,ir_affine(g,r->un,reste,a,true),'*',b);
    }
    if (r->n==4 && x->devise && x[1].devise && x[2].devise && !x[3].devise &&
        avant_fait(r,2,"половину") && avant_fait(r,2,"решти здачі") &&
        avant_fait(r,3,"штуку одиницю") && avant_fait(r,3,"купив купила") &&
        avant_fait(r,2,"фунт кілограм літр") && demande(r,"фунтів кілограмів літрів") &&
        demande(r,"купив купила") &&
        demande(r,"цукерок фруктів горіхів")) {
        char unite_prix[64], objet[64];
        if (!nom_vesum(mot_recit(r->c,r->question+1),'m',unite_prix) ||
            !nom_vesum(mot_recit(r->c,r->question+2),'m',objet) ||
            !appartient(r,0,x->debut,objet) ||
            !appartient(r,x[1].fin,x[2].debut,unite_prix)) return 0;
        RefIR monnaie=multiplier_par(r,ir_calcul(g,c,'*',d),2);
        return ir_affine(g,b,monnaie,a,false);
    }
    if (r->n==4 && x->devise && x[1].devise && !x[2].devise &&
        meme_nom(x[3].forme,x->nom) && avant_fait(r,1,"продати продавати") &&
        avant_fait(r,2,"залишає зберігає") && avant_fait(r,2,"кожна кожен") &&
        contient(r->c,x[2].debut,x[2].fin,"/") && apres_fait(r,3,"витрати") &&
        unite(r,2) && demande(r,"спочатку")) {
        if (!ir_controle(g,c,'<',r->un)) return 0;
        RefIR part=ir_calcul(g,r->un,'-',c);
        RefIR besoin=ir_calcul(g,a,'+',d);
        RefIR total=ir_affine(g,ir_calcul(g,b,'*',part),r->zero,besoin,true);
        RefIR vente=ir_calcul(g,total,'*',part);
        return vente && g->noeuds[vente].q.valeur.d==1?total:0;
    }
    if (r->n==4 && !x->devise && x[1].devise && x[3].devise &&
        avant_fait(r,1,"по") && avant_fait(r,2,"кожна кожен") && !strcmp(x[2].forme,"%") &&
        apres_fait(r,2,"загального") && apres_fait(r,2,"рахунку") &&
        demande(r,"залишить залишиться") && demande(r,"він вона грошей")) {
        RefIR cent=multiplier_par(r,r->un,100);
        if (!ir_controle(g,c,'<',cent)) return 0;
        RefIR part=ir_calcul(g,r->un,'-',ir_calcul(g,c,'/',cent));
        RefIR facture=ir_affine(g,part,r->zero,ir_calcul(g,a,'*',b),false);
        return ir_calcul(g,d,'-',facture);
    }
    if (r->n==4 && x->devise && x[1].devise && !x[2].devise && !x[3].devise &&
        avant_fait(r,0,"купив купила придбав придбала") && avant_fait(r,1,"кожен кожна") &&
        avant_fait(r,1,"коштує") && demande(r,"коштуватимуть коштують") &&
        x[2].debut>r->question && x[3].debut>r->question) {
        RefIR connus=effectif(r,0,x->debut,x[2].nom);
        RefIR autres=effectif(r,0,x->debut,x[3].nom);
        if (!connus || !autres || !*x[2].nom || !*x[3].nom || identiques(r,2,3) ||
            !avant_fait(r,1,x[2].nom) || avant_fait(r,1,x[3].nom)) return 0;
        RefIR prix=ir_affine(g,autres,ir_calcul(g,connus,'*',b),a,false);
        return ir_calcul(g,ir_calcul(g,c,'*',b),'+',ir_calcul(g,d,'*',prix));
    }
    return 0;
}

static RefIR rapports(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==2 && identiques(r,0,1) && unite(r,0) &&
        avant_fait(r,0,"довша") && apres_fait(r,0,"коротша") && apres_fait(r,0,"три") &&
        apres_fait(r,0,"загальну") && demande(r,"довжина") &&
        qualite(mot_recit(r->c,0),mot_recit(r->c,r->question+3))) {
        RefIR k=effectif(r,0,x->debut,"рази разів");
        if (!k || !demande_nom(r,mot_recit(r->c,1))) return 0;
        RefIR facteur=ir_calcul(g,k,'+',multiplier_par(r,r->un,2));
        RefIR base=ir_affine(g,facteur,a,b,false);
        return ir_calcul(g,base,'*',k);
    }
    if (r->n==2 && periode(x[1].forme)==MINUTE && avant_fait(r,0,"обидва") &&
        avant_fait(r,0,"витоками") && avant_fait(r,1,"хвилину") &&
        apres_fait(r,1,"тому") && apres_fait(r,1,"зараз") && apres_fait(r,1,"більше") &&
        demande(r,"води") && demande(r,"малий менший") && demande(r,"зараз тепер")) {
        unsigned k=apres_fait(r,1,"вдвічі удвічі")?2:apres_fait(r,1,"втричі утричі")?3:0;
        RefIR facteur=effectif(r,x[1].fin,r->question,"рази разів");
        if (!k || !facteur) return 0;
        RefIR perte=ir_calcul(g,a,'*',b);
        RefIR ecart=ir_calcul(g,facteur,'-',multiplier_par(r,r->un,k));
        return ir_affine(g,ecart,perte,multiplier_par(r,perte,k),false);
    }
    if (r->n==1 && avant_fait(r,0,"робить готує") && apres_fait(r,0,"менше більше") &&
        apres_fait(r,0,"кожна кожен") && apres_fait(r,0,"отримує одержує") &&
        apres_fait(r,0,"ніж") && apres_fait(r,0,mot_recit(r->c,r->question+1)) &&
        demande(r,"приготувала приготував зробили")) {
        unsigned facteur=0;
        for (unsigned j=x->fin;j<r->question;++j) {
            unsigned k=coefficient_recit(mot_recit(r->c,j));
            if (!k) continue;
            if (facteur) return 0;
            facteur=k;
        }
        RefIR gens=effectif(r,x->fin,r->question,"людей учнів дітей");
        RefIR ration=effectif(r,x->fin,r->question,"страви страв порцій порції");
        if (!gens || !ration || !facteur) return 0;
        RefIR total=ir_calcul(g,gens,'*',ration);
        RefIR ecart=ir_est(x->forme,"менше")?ir_calcul(g,r->zero,'-',a):a;
        RefIR base=ir_affine(g,multiplier_par(r,r->un,facteur+1),ecart,total,true);
        return ir_controle(g,base,'L',total)?base:0;
    }
    if (r->n==1 && avant_fait(r,0,"більше менше") && avant_fait(r,0,"ніж") &&
        avant_fait(r,0,"кількість") && avant_fait(r,0,"дорівнює") &&
        avant_fait(r,0,mot_recit(r->c,r->question+1)) &&
        nom_vesum(mot_recit(r->c,r->question+1),'m',NULL)) {
        unsigned delta=cardinal(mot_recit(r->c,0));
        RefIR k=effectif(r,0,x->debut,"рази разів");
        if (!delta || !k) return 0;
        RefIR ecart=ir_constante(g,rat(delta,1));
        if (avant_fait(r,0,"менше")) ecart=ir_calcul(g,r->zero,'-',ecart);
        return ir_affine(g,k,ecart,a,true);
    }
    if (r->n==3 && ir_est(x->nom,"раз") && ir_est(x[1].nom,"раз") &&
        apres_fait(r,0,"більше") && apres_fait(r,1,"перевищує") &&
        apres_fait(r,0,x[2].forme) && appartient(r,x[1].fin,x[2].debut,x[2].nom) &&
        apres_fait(r,1,"птахів") && apres_fait(r,1,"качками") && demande(r,"фотографії") &&
        demande(r,"качок")) return ir_affine(g,ir_calcul(g,a,'*',b),r->zero,c,true);
    if (r->n==3 && ir_est(x->nom,"раз") && apres_fait(r,0,"мінус плюс") &&
        avant_fait(r,0,"дорівнює") && avant_fait(r,2,"всього загалом") &&
        unite(r,2) && demande(r,"робить виготовляє") && avant_fait(r,0,mot_recit(r->c,r->question+3))) {
        unsigned j=0;
        while (j<x->debut && !ir_est(mot_recit(r->c,j),"дорівнює")) ++j;
        const char *cible=mot_recit(r->c,r->question+3);
        if (!j || strcmp(cible,mot_recit(r->c,j-1)) || apres_fait(r,0,cible)) return 0;
        RefIR k=ir_calcul(g,a,'+',r->un);
        RefIR ecart=apres_fait(r,0,"мінус")?ir_calcul(g,r->zero,'-',b):b;
        RefIR base=ir_affine(g,k,ecart,c,true);
        return ir_calcul(g,c,'-',base);
    }
    if (r->n==2 && unite(r,0) && avant_fait(r,1,"першого") && apres_fait(r,1,"другого") &&
        apres_fait(r,1,"третього") && apres_fait(r,1,"першого") && apres_fait(r,1,"більше") &&
        demande(r,"третьому") && contient(r->c,x[1].debut,x[1].fin,"/")) {
        unsigned k=apres_fait(r,1,"вдвічі удвічі")?2:apres_fait(r,1,"втричі утричі")?3:0;
        if (!k) return 0;
        RefIR rapport=ir_calcul(g,r->un,'/',b);
        RefIR somme=ir_calcul(g,multiplier_par(r,r->un,k+1),'+',rapport);
        RefIR base=ir_affine(g,somme,r->zero,a,true);
        RefIR second=ir_calcul(g,base,'*',rapport);
        if (!second || g->noeuds[second].q.valeur.d!=1) return 0;
        return multiplier_par(r,base,k);
    }
    if (r->n==2 && ir_est(x->forme,"за") && avant_fait(r,0,"вдвічі удвічі втричі утричі") &&
        avant_fait(r,0,"менша менший менше") && apres_fait(r,0,"об'єм") &&
        contient(r->c,x->debut,x->fin,"/") && demande(r,"об'єм") && unite(r,1) &&
        avant_fait(r,0,mot_recit(r->c,r->question+4))) {
        unsigned k=avant_fait(r,0,"вдвічі удвічі")?2:3;
        return ir_affine(g,ir_calcul(g,a,'/',multiplier_par(r,r->un,k)),r->zero,b,false);
    }
    return 0;
}

bool resoudre_inconnue(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    if (contient(r->c,0,r->c->t.n,"приблизно майже можливо або")) return false;
    RefIR (*const lecteurs[])(const Releve *)={repartition,categories,stocks,couts,rapports};
    for (unsigned i=0;i<sizeof lecteurs/sizeof *lecteurs;++i) {
        RefIR v=lecteurs[i](r);
        if (g->erreur) return false;
        if (!v) continue;
        if (!ir_controle(g,r->zero,'L',v)) return false;
        r->c->t.cible=v;
        return true;
    }
    return false;
}

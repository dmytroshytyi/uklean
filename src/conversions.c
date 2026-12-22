/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <stdint.h>
#include <string.h>

/* Une unité est un sommet. Une égalité entre deux quantités est une arête.
   Les quantités à convertir restent distinctes des rapports déclarés. */
enum { UNITES=32, TERMES_LUS=26 };
typedef struct { int num, den; } Rapport;
typedef struct { char ref[12]; Rapport valeur; } Nombre;
typedef struct { int nom; Nombre quantite; } Mesure;
typedef struct { Mesure gauche, droite; } Lien;
typedef struct {
    int nom, contenant;
    char produit[TERMES_LUS*6];
    Rapport valeur;
    bool retrait;
    Mesure groupe, contenu;
} Lot;
typedef struct {
    char lemme[64];
    bool connu;
    Rapport valeur;
    int suivant;
    Nombre multiplier, diviser;
} Unite;
typedef struct {
    Unite u[UNITES];
    Lien liens[TERMES_LUS];
    Lot stocks[TERMES_LUS];
    int nb, relations, stocks_lus, cible, dernier, rang, singulier;
    bool decimal, par_lot, total, bilan, variation;
} GrapheUnites;

typedef struct {
    Ligne lignes[LIGNE/LONGUEUR+1];
    const char *m[MOTS];
    Nombre chiffres[TERMES_LUS];
    int n, nb, courant;
} Lecture;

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

static const char *mot(const Lecture *l, int i)
{
    return i<0 || i>=l->n ? "" : l->m[i];
}

static bool chiffre(char c) { return c>='0' && c<='9'; }

/* La valeur sert uniquement à contrôler les chemins concurrents.
   Le programme Lean reçoit toujours le paramètre d'origine. */
static Rapport reduire(int64_t n, int64_t d)
{
    if (!n || !d) return (Rapport){0};
    int64_t a=n,b=d;
    while (b) { int64_t reste=a%b; a=b; b=reste; }
    if (n/a>INT32_MAX || d/a>INT32_MAX) return (Rapport){0};
    return (Rapport){(int)(n/a),(int)(d/a)};
}

static Rapport multiplier(Rapport x, Rapport y)
{
    return reduire((int64_t)x.num*y.num,(int64_t)x.den*y.den);
}

static Nombre entier(unsigned valeur)
{
    Nombre x={.valeur={(int)valeur,1}};
    snprintf(x.ref,sizeof x.ref,"%u",valeur);
    return x;
}

static bool lire_mots(Lecture *l, const char *texte, size_t taille, bool *decimal)
{
    char copie[LIGNE];
    size_t k=0;
    for (size_t i=0;i<taille;) {
        if (chiffre(texte[i])) {
            if (l->nb==TERMES_LUS) return false;
            int64_t n=0,d=1;
            while (i<taille && chiffre(texte[i])) {
                n=n*10+texte[i++]-'0';
                if (n>INT32_MAX) return false;
            }
            if (i+1<taille && (texte[i]==',' || texte[i]=='.') && chiffre(texte[i+1])) {
                *decimal=true;
                ++i;
                while (i<taille && chiffre(texte[i])) {
                    n=n*10+texte[i++]-'0';
                    d*=10;
                    if (n>INT32_MAX || d>INT32_MAX) return false;
                }
            }
            if (!n) return false;
            Nombre *x=l->chiffres+l->nb;
            x->valeur=reduire(n,d);
            x->ref[0]=(char)('a'+l->nb++);
            copie[k++]='1';
        } else {
            char c=texte[i++];
            copie[k++]=strchr("!?.;:\r\n",c)?',':c;
        }
    }
    copie[k]=0;
    size_t debut=0;
    for (size_t i=0;debut<k;++i) {
        if (i>=sizeof l->lignes/sizeof *l->lignes) return false;
        size_t fin=debut+LONGUEUR-32;
        if (fin>=k) fin=k;
        else while (fin>debut && copie[fin]!=' ') --fin;
        if (fin==debut) return false;
        copie[fin]=0;
        Ligne *ligne=l->lignes+i;
        if (normaliser_calcul(copie+debut,ligne)) return false;
        debut=fin+1;
        char *suite=NULL;
        for (char *m=strtok_r(ligne->texte," ",&suite);m;m=strtok_r(NULL," ",&suite)) {
            if (l->n==MOTS || est(m,"* / ( ) не або менше більше решта решту кілька")) return false;
            l->m[l->n++]=m;
        }
    }
    return true;
}

/* Pour un terme inventé, conserver son orthographe et ne reconnaître
   que les désinences régulières. Deux lemmes VESUM distincts restent séparés. */
static size_t base(const char *s)
{
    static const char *const finales[]={"ами","ями","ів","ах","ях","ам","ям","и","і","у","а","я","ь"};
    size_t n=strlen(s);
    for (size_t i=0;i<sizeof finales/sizeof *finales;++i) {
        size_t k=strlen(finales[i]);
        if (n>=6+k && !strcmp(s+n-k,finales[i])) return n-k;
    }
    return n;
}

static int identifier(GrapheUnites *g, const char *s, char role)
{
    if (!*s || strlen(s)>=64 || est(s,"1 , - = + є по в у на за з із до від кожний кожен кожна кожне"))
        return -1;
    char lemme[64];
    bool connu=nom_vesum(s,role,lemme) || nom_vesum(s,'m',lemme) ||
               nom_vesum(s,'f',lemme) || nom_vesum(s,'s',lemme) || nom_vesum(s,'l',lemme);
    if (!connu) {
        strcpy(lemme,s);
        /* Le locatif pluriel n'est pas toujours dans l'index condensé.
           Retrouver alors le nominatif pluriel avant d'inventer une unité. */
        size_t k=base(s);
        if (!strcmp(s+k,"ах") || !strcmp(s+k,"ам")) {
            char pluriel[64];
            memcpy(pluriel,s,k);
            strcpy(pluriel+k,"и");
            connu=nom_vesum(pluriel,'f',lemme);
        }
    }
    int candidat=-1;
    for (int i=0;i<g->nb;++i) {
        Unite *u=g->u+i;
        if (!strcmp(u->lemme,lemme)) return i;
        if (connu && u->connu) continue;
        size_t k=base(lemme);
        if (k==base(u->lemme) && !memcmp(lemme,u->lemme,k)) {
            if (candidat>=0) return -1;
            candidat=i;
        }
    }
    if (candidat>=0) return candidat;
    if (g->nb==UNITES) return -1;
    Unite *u=g->u+g->nb;
    strcpy(u->lemme,lemme);
    u->connu=connu;
    return g->nb++;
}

static int nom(GrapheUnites *g, const char *s)
{
    return identifier(g,s,'m');
}

/* Le cardinal précise le rôle d'une forme homonyme. */
static char accord(Rapport x)
{
    int v=x.num%100;
    if (x.den!=1 || (v>=11 && v<=14)) return 'm';
    if (v%10==1) return 's';
    return v%10>=2 && v%10<=4 ? 'f' : 'm';
}

/* Le numéral fléchi peut introduire une unité au locatif. */
static int cardinal(Lecture *l, int i, int fin, Nombre *x)
{
    if (est(mot(l,i),"1")) {
        if (l->courant>=l->nb) return 0;
        *x=l->chiffres[l->courant++];
        return 1;
    }
    unsigned v=0;
    int lus=(int)lire_numeral(l->m+i,(unsigned)(fin-i),&v);
    if (!lus) {
        static const char *const formes[]={"одному одній одного однієї","двох","трьох","чотирьох",
            "п'яти","шести","семи","восьми","дев'яти","десяти"};
        for (unsigned j=0;j<sizeof formes/sizeof *formes;++j)
            if (est(mot(l,i),formes[j])) { v=j+1; lus=1; break; }
    }
    if (!v) return 0;
    *x=entier(v);
    return lus;
}

static bool ajouter(char *s, size_t max, const char *terme)
{
    size_t i=strlen(s), k=strlen(terme);
    if (i+k>=max) return false;
    memcpy(s+i,terme,k+1);
    return true;
}

static bool relier(GrapheUnites *g, Mesure de, Mesure vers)
{
    if (de.nom<0 || vers.nom<0 || de.nom==vers.nom || g->relations==TERMES_LUS)
        return false;
    g->liens[g->relations++]=(Lien){de,vers};
    return true;
}

static bool egal(const char *s)
{
    if (est(s,"= - це еквівалентні еквівалентний еквівалентна")) return true;
    char verbe[64];
    return nom_vesum(s,'v',verbe) &&
           est(verbe,"дорівнювати становити відповідати містити вміщувати складатися давати обмінювати");
}

static bool chacun(const char *s)
{
    return est(s,"кожний кожен кожна кожне кожну кожній кожному кожного кожної");
}

/* « У кожній по ... » reprend le dernier nom. Une unité explicite
   remplace cette anaphore, même si les faits ne sont pas dans l'ordre. */
static int origine(GrapheUnites *g, const Lecture *l, int a, int b)
{
    for (int i=a;i<b;++i) {
        const char *s=mot(l,i);
        if (chacun(s)) {
            const char *suivant=mot(l,i+1);
            if (i+1==b || est(suivant,"є з із по має містить")) return g->dernier;
            return nom(g,suivant);
        }
        if (i>a && egal(s)) return nom(g,mot(l,i-1));
        if (i>=a+2 && est(s,"по") && est(mot(l,i-2),"у в на за")) return nom(g,mot(l,i-1));
    }
    return -1;
}

static bool question(GrapheUnites *g, const Lecture *l, int q, int fin)
{
    if (g->cible>=0) return false;
    bool conversion=est(mot(l,q),"переведи переведіть перетвори перетворіть вирази виразіть");
    int i=q+1;
    if (conversion) {
        while (i<fin && !est(mot(l,i),"у в")) ++i;
        ++i;
    } else {
        while (i<fin && est(mot(l,i),"всього усього загалом разом буде є становить становлять")) ++i;
    }
    if (i>=fin) return false;
    g->cible=nom(g,mot(l,i));
    /* Une capacité impose un nombre entier de contenants. Laisser le
       registre vérifier les deux bornes avant de donner un résultat. */
    if (g->cible>=0 && est(mot(l,i+1),"потрібно треба необхідно можна"))
        for (int j=1;j<l->n;++j)
            if (est(mot(l,j),"вміщує вміщують містить містять") &&
                nom(g,mot(l,j-1))==g->cible) return false;
    /* Un verbe devant une quantité précise la question. Seuls les rapports
       déclarés entre les deux noms autorisent ensuite le calcul. */
    bool produit=false;
    if (nom_vesum(mot(l,i+1),'v',NULL)) {
        for (int j=i+2;j<fin && !produit;++j) {
            unsigned nombre;
            produit=lire_numeral(l->m+j,(unsigned)(fin-j),&nombre)>0;
        }
    }
    for (int j=q+1;j<fin;++j) {
        const char *s=mot(l,j);
        if (est(s,"залишиться залишилося залишилось лишилося лишилось стало тепер зараз")) {
            g->bilan=true;
            continue;
        }
        if (est(s,"у в") && j+2<fin) {
            const char *rang=mot(l,j+1);
            if (chacun(rang) || est(rang,"першому першій")) g->rang=1;
            if (est(rang,"другому другій")) g->rang=2;
            if (est(rang,"третьому третій")) g->rang=3;
            if (g->rang) {
                g->singulier=nom(g,mot(l,j+2));
                return g->singulier>=0 && j+3==fin;
            }
        }
        if (est(s,"всього усього загалом разом")) g->total=true;
        if (!g->total && j>i+1 && !conversion && !produit && !est(mot(l,i+1),"у в на з із для має мають буде потрібно є") &&
            !est(mot(l,j),"разом усього всього загалом")) return false;
        if (chacun(s) || est(s,"першому першій другому другій порівну решти з'їли продали разів")) return false;
    }
    return g->cible>=0;
}

/* Deux opérations de composition.
   Un lot de n objets à m éléments donne n*m éléments. Cette information
   reste locale au lot. Une équivalence déclarée lie deux unités partout. */
static bool clause(GrapheUnites *g, Lecture *l, int debut, int fin)
{
    int nb=0, premier=-1, fin_nom=-1;
    Mesure precedent={0};
    Lot lot={.nom=-1,.contenant=-1};
    bool rapport=false, demande=false;
    for (int i=debut;i<fin;) {
        const char *s=mot(l,i);
        if (g->cible>=0 && est(s,"всього усього загалом разом")) g->total=true;
        if (est(s,"скільки переведи переведіть перетвори перетворіть вирази виразіть")) {
            if (!question(g,l,i,fin)) return false;
            demande=true;
        }
        Nombre x;
        int lus=cardinal(l,i,fin,&x);
        if (!lus) { ++i; continue; }
        if (i+lus>=fin) return false;
        int id=identifier(g,mot(l,i+lus),accord(x.valeur));
        if (id<0) return false;
        Mesure m={id,x};
        if (!nb) {
            premier=i;
            int parent=demande ? -1 : origine(g,l,debut,i);
            if (parent>=0) {
                if (!relier(g,(Mesure){parent,entier(1)},m)) return false;
                rapport=true;
            } else {
                lot.nom=id;
                lot.valeur=x.valeur;
                strcpy(lot.produit,x.ref);
            }
        } else {
            bool po=false, lien=false;
            for (int j=fin_nom;j<i;++j) {
                const char *t=mot(l,j);
                if (est(t,"по")) po=true;
                else if (egal(t) || est(t,"є має мають")) lien=true;
            }
            if (po && !rapport && !lien) {
                if (!ajouter(lot.produit,sizeof lot.produit,"*") ||
                    !ajouter(lot.produit,sizeof lot.produit,x.ref)) return false;
                if (nb==1) {
                    lot.groupe=precedent;
                    lot.contenu=m;
                } else lot.groupe.quantite.valeur.den=0;
                lot.nom=id;
                lot.valeur=multiplier(lot.valeur,x.valeur);
                g->par_lot=true;
            } else if (!demande && (nb==1 || rapport) &&
                       (lien || (est(mot(l,debut),"у в на") && est(mot(l,premier),"одному одній")))) {
                if (!relier(g,precedent,m)) return false;
                rapport=true;
            } else return false;
        }
        i+=lus+1;
        fin_nom=i;
        precedent=m;
        ++nb;
    }
    if (!nb) return demande;
    if (!rapport) {
        if (g->stocks_lus==TERMES_LUS) return false;
        char verbe[64];
        bool variation=false;
        for (int j=debut;j<premier && !demande;++j) {
            if (!nom_vesum(mot(l,j),'v',verbe)) continue;
            bool moins=est(verbe,"продати віддати забрати витратити з'їсти використати вилучити");
            if (!moins && !est(verbe,"додати привезти принести докласти покласти отримати")) continue;
            if (variation) return false;
            lot.retrait=moins;
            variation=true;
        }
        if (variation) g->variation=true;
        if (!variation && !demande && premier>debut && !est(mot(l,debut),"у в на до") &&
            !est(mot(l,premier-1),"є має мають було придбали отримали купили привезли ще стало взяли всього загалом"))
            return false;
        /* « У ящику 3 пакети » décrit tantôt un stock, tantôt une capacité.
           Attendre les autres clauses avant de décider. */
        if (!demande && nb==1 && est(mot(l,debut),"у в на") &&
            (premier==debut+2 || (premier==debut+3 && est(mot(l,premier-1),"є"))) &&
            !nom_vesum(mot(l,debut+1),'p',NULL))
            lot.contenant=nom(g,mot(l,debut+1));
        g->stocks[g->stocks_lus++]=lot;
    }
    g->dernier=precedent.nom;
    return true;
}

/* Un lieu se lit comme une unité si une autre clause en dénombre
   les exemplaires. Ainsi les déclarations peuvent changer d'ordre. */
static bool contenants(GrapheUnites *g)
{
    bool compte[UNITES]={0};
    for (int i=0;i<g->stocks_lus;++i) compte[g->stocks[i].nom]=true;
    for (int i=0;i<g->relations;++i) compte[g->liens[i].droite.nom]=true;
    int n=0;
    for (int i=0;i<g->stocks_lus;++i) {
        Lot x=g->stocks[i];
        if (x.contenant<0 || !compte[x.contenant]) {
            g->stocks[n++]=x;
            continue;
        }
        /* Deux stocks séparés d'un même objet ne justifient pas de
           multiplier le premier par le nombre total de contenants. */
        for (int j=0;j<g->stocks_lus;++j)
            if (i!=j && g->stocks[j].nom==x.nom && !g->variation) return false;
        Nombre nb={.valeur=x.valeur};
        if (strlen(x.produit)>=sizeof nb.ref) return false;
        strcpy(nb.ref,x.produit);
        if (!relier(g,(Mesure){x.contenant,entier(1)},(Mesure){x.nom,nb})) return false;
    }
    g->stocks_lus=n;
    return n>0;
}

static bool relations(GrapheUnites *g, Lecture *l)
{
    int a=0;
    for (int i=0;i<=l->n;++i) {
        if (i!=l->n && !est(mot(l,i),", + і та й а якщо то")) continue;
        if (i>a && !clause(g,l,a,i)) return false;
        if (g->cible>=0 && est(mot(l,i),"+ і та й")) g->total=true;
        a=i+1;
    }
    return l->courant==l->nb && g->cible>=0 && contenants(g) &&
           (g->relations || g->par_lot) && (g->stocks_lus==1 || g->total ||
           (g->bilan && g->variation));
}

/* Depuis la cible, fixer la valeur de chaque unité rencontrée.
   Un deuxième chemin n'est valide que s'il donne le même rapport exact. */
static bool visiter(GrapheUnites *g, int depart, int arrivee, Nombre haut, Nombre bas,
                    int file[UNITES], int *fin)
{
    Rapport k=multiplier(haut.valeur,(Rapport){bas.valeur.den,bas.valeur.num});
    Rapport valeur=multiplier(g->u[depart].valeur,k);
    if (!valeur.den) return false;
    Unite *u=g->u+arrivee;
    if (u->valeur.den) return valeur.num==u->valeur.num && valeur.den==u->valeur.den;
    u->valeur=valeur;
    u->suivant=depart;
    u->multiplier=haut;
    u->diviser=bas;
    file[(*fin)++]=arrivee;
    return true;
}

static bool propager(GrapheUnites *g)
{
    int file[UNITES]={g->cible}, fin=1;
    g->u[g->cible].valeur=(Rapport){1,1};
    for (int i=0;i<fin;++i) {
        int cible=file[i];
        for (int j=0;j<g->relations;++j) {
            Lien lien=g->liens[j];
            if (lien.gauche.nom!=cible && lien.droite.nom!=cible) continue;
            Mesure ici=lien.gauche.nom==cible ? lien.gauche : lien.droite;
            Mesure autre=lien.gauche.nom==cible ? lien.droite : lien.gauche;
            if (!visiter(g,cible,autre.nom,ici.quantite,autre.quantite,file,&fin)) return false;
        }
        /* Le système de mesures complète les seules unités réellement citées. */
        for (int j=0;j<g->nb;++j) {
            int haut,bas;
            if (j!=cible && rapport_mesure(g->u[j].lemme,g->u[cible].lemme,&haut,&bas) &&
                !visiter(g,cible,j,entier((unsigned)haut),entier((unsigned)bas),file,&fin)) return false;
        }
    }
    for (int j=0;j<g->relations;++j) if (!g->u[g->liens[j].gauche.nom].valeur.den) return false;
    return true;
}

static bool composer(const GrapheUnites *g, Ligne *f)
{
    char *s=f->texte;
    if (g->decimal) strcpy(s,"?decimal ");
    /* Une distribution uniforme donne directement le contenu d'un lot,
       seulement si le rang demandé existe et que ce lot est identifiable. */
    if (g->rang) {
        const Lot *lot=g->stocks;
        Rapport effectif=lot->groupe.quantite.valeur;
        if (g->stocks_lus!=1 || g->relations || g->bilan || g->total || effectif.den!=1 ||
            g->rang>effectif.num || lot->groupe.nom!=g->singulier || lot->contenu.nom!=g->cible)
            return false;
        return ajouter(s,LONGUEUR,lot->contenu.quantite.ref);
    }
    if (g->bilan && !g->variation) return false;
    bool applique=g->par_lot;
    Rapport total={0,1};
    for (int i=0;i<g->stocks_lus;++i) {
        const Lot *lot=g->stocks+i;
        Rapport part=multiplier(lot->valeur,g->u[lot->nom].valeur);
        if (!part.den) return false;
        if (lot->retrait && (!i || !g->bilan)) return false;
        int64_t delta=(int64_t)part.num*total.den;
        int64_t reste=(int64_t)total.num*part.den+(lot->retrait?-delta:delta);
        if (reste<0) return false;
        total=reste ? reduire(reste,(int64_t)part.den*total.den) : (Rapport){0,1};
        if (!total.den) return false;
        if ((i && !ajouter(s,LONGUEUR,lot->retrait?"-":"+")) || !ajouter(s,LONGUEUR,lot->produit)) return false;
        for (int j=lot->nom;j!=g->cible;j=g->u[j].suivant) {
            const Unite *u=g->u+j;
            if (!u->valeur.den) return false;
            applique=true;
            if (strcmp(u->multiplier.ref,"1") &&
                (!ajouter(s,LONGUEUR,"*") || !ajouter(s,LONGUEUR,u->multiplier.ref))) return false;
            if (strcmp(u->diviser.ref,"1") &&
                (!ajouter(s,LONGUEUR,"/") || !ajouter(s,LONGUEUR,u->diviser.ref))) return false;
        }
    }
    return applique;
}

int conversions(const char *texte, size_t taille, Ligne *f)
{
    Lecture l={0};
    GrapheUnites g={.cible=-1,.dernier=-1};
    Ligne resultat={0};
    if (!texte || !f || !taille || taille>=LIGNE || memchr(texte,0,taille) ||
        !lire_mots(&l,texte,taille,&g.decimal) || !relations(&g,&l)) return 2;
    /* Un rang absent ou un rapport contradictoire ne doit pas se
       transformer en demande de total chez le lecteur suivant. */
    if (!propager(&g) || !composer(&g,&resultat))
        return (g.rang && g.par_lot) || memchr(texte,'=',taille) ? 3 : 2;
    *f=resultat;
    return 0;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "scene.h"
#include "noms.h"
#include <limits.h>
#include <string.h>

/* Un volume se compte en millilitres. La capacité borne le stock,
   elle ne constitue jamais une quantité versée. */
static unsigned unite(const char *m)
{
    if (parmi(m,"л літр літра літри літрів літрах літрами літром літру")) return 1000;
    if (parmi(m,"мл мілілітр мілілітра мілілітри мілілітрів мілілітрах мілілітрами мілілітром")) return 1;
    return 0;
}

static bool entier(const char *debut,const char *fin,unsigned *v)
{
    *v=0;
    for (const char *p=debut;p<fin;++p) {
        unsigned d=(unsigned)(*p-'0');
        if (d>9 || *v>(UINT_MAX-d)/10) return false;
        *v=*v*10+d;
    }
    return debut!=fin;
}

/* Rejeter une fraction non représentable en millilitres. */
static bool decimal(const char *m,unsigned *volume)
{
    const char *p=strchr(m,'.');
    unsigned a,b;
    if (!p || !entier(m,p,&a) || !entier(p+1,m+strlen(m),&b)) return false;
    size_t n=strlen(p+1);
    if (n>3) return false;
    while (n++<3) b*=10;
    if (a>(UINT_MAX-b)/1000) return false;
    *volume=1000*a+b;
    return true;
}

/* Le préfixe numérique d'un adjectif de capacité reste indépendant
   de sa terminaison et du nom du récipient. */
static unsigned contenance(const char *m)
{
    const char *p=strstr(m,"літров");
    if (!p) return 0;
    if (p>m && p[-1]=='-') {
        unsigned v;
        if (entier(m,p-1,&v) && v<=UINT_MAX/1000) return v*1000;
        char nombre[32];
        size_t k=(size_t)(p-1-m);
        if (k>=sizeof nombre) return 0;
        memcpy(nombre,m,k);
        nombre[k]=0;
        return decimal(nombre,&v)?v:0;
    }
    static const char *const racines[]={"пів","", "дво","три","чотири","п'яти",
        "шести","семи","восьми","дев'яти","десяти"};
    for (unsigned i=0;i<sizeof racines/sizeof *racines;++i)
        if ((size_t)(p-m)==strlen(racines[i]) && !strncmp(m,racines[i],p-m))
            return i?1000*i:500;
    return 0;
}

static bool identifier(char nom[64],const char *lemme)
{
    if (*nom) return !strcmp(nom,lemme);
    strcpy(nom,lemme);
    return true;
}

/* L'accusatif après un mouvement distingue notamment банку de банк.
   Le locatif désigne le contenant d'un stock déjà présent. */
static bool recipient(Bilan *b,const char *m,const char *prep,bool question)
{
    char l[64];
    if (parmi(m,"неї нього ньому ній")) return *b->support!=0;
    if (parmi(prep,"із з зі до")) {
        if (!nom_vesum(m,'g',l)) return false;
    } else if (question) {
        if (!nom_vesum(m,'l',l)) {
            /* Un locatif ambigu peut confirmer le radical déjà connu. */
            size_t n=strlen(m),k=strlen("і");
            if (n<=k || n>=sizeof l || strcmp(m+n-k,"і") || !nom_vesum(m,'u',NULL)) return false;
            memcpy(l,m,n-k);
            l[n-k]=0;
            if (!nom_vesum(l,'s',NULL)) return false;
        }
    } else if (!nom_vesum(m,'z',l) && !nom_vesum(m,'l',l) && !nom_vesum(m,'s',l))
        return false;
    return identifier(b->support,l);
}

static bool est_vide(const char *m)
{
    return parmi(m,"пусте пуста пустий пусту пустому пустій пустого пустої "
                   "порожній порожня порожнє порожню порожньому порожнього порожньої");
}

static bool substance(const char *m,char l[64])
{
    if (nom_vesum(m,'g',l)) return true;
    /* Au pluriel seul, préserver la forme si le singulier change de sens. */
    if (!nom_vesum(m,'m',l)) return false;
    strcpy(l,m);
    return true;
}

enum Action { AUCUNE, STOCK, APPORT, RETRAIT, TRANSFERT };

static enum Action mouvement(const char *m)
{
    char l[64];
    if (!nom_vesum(m,'v',l) && !nom_vesum(m,'t',l)) return AUCUNE;
    if (parmi(l,"бути містити перебувати залишатися")) return STOCK;
    if (parmi(l,"перелити вилити переливати виливати")) return TRANSFERT;
    if (parmi(l,"наповнити заповнити налити налляти наливати влити улити долити додати підлити залити прилити набрати набирати"))
        return APPORT;
    if (parmi(l,"відлити випити витратити взяти забрати злити зачерпнути "
                "витекти використати розлити випаруватися пролити відібрати відчерпнути черпнути")) return RETRAIT;
    return AUCUNE;
}

/* Une unité au singulier sans cardinal vaut un. Les fractions lexicales
   sont exactes et ne nécessitent aucune arithmétique flottante. */
static unsigned quantite(const Scene *s,unsigned i,unsigned *volume,unsigned *echelle)
{
    const char *m=s->m[i];
    unsigned v=1,k=nombre_scene(s,i,&v);
    size_t debut_unite=strspn(m,"0123456789.");
    if (debut_unite && unite(m+debut_unite)) {
        *echelle=unite(m+debut_unite);
        if (entier(m,m+debut_unite,&v) && v<=UINT_MAX / *echelle) {
            *volume=v * *echelle;
            return 1;
        }
        char litrage[32];
        if (debut_unite>=sizeof litrage || *echelle!=1000) return 0;
        memcpy(litrage,m,debut_unite);
        litrage[debut_unite]=0;
        return decimal(litrage,volume)?1:0;
    }
    if (!strcmp(m,"півлітра")) {
        *volume=500;
        *echelle=1000;
        return 1;
    }
    if (strchr(m,'.') && i+1<s->q && !s->coupure[i+1]) {
        *echelle=unite(s->m[i+1]);
        return *echelle==1000 && decimal(m,volume)?2:0;
    }
    bool demi=parmi(m,"пів півтора");
    if (demi) k=1;
    const char *u=mot_scene(s,i+k);
    *echelle=unite(u);
    if (!*echelle || i+k>=s->q || (k && s->coupure[i+k])) return 0;
    if (demi) {
        if (*echelle!=1000) return 0;
        *volume=!strcmp(m,"пів")?500:1500;
    } else {
        if ((!k && !parmi(u,"літр мілілітр")) || v>UINT_MAX / *echelle) return 0;
        *volume=v * *echelle;
    }
    return k+1;
}

/* Seule la proposition du transfert fixe son sens. Quand ses deux
   extrémités sont citées, comparer chacune avec le récipient suivi.
   « У баку » indique une position, « у бак » une destination. */
static enum Action orienter(const Scene *s,unsigned i,const char *support,bool vide)
{
    bool vers=false,depuis=false,entre=false,sort=false;
    unsigned a=i;
    while (a && !s->coupure[a] && mouvement(s->m[a-1])==AUCUNE) --a;
    for (unsigned j=a;j<s->q;++j) {
        const char *m=s->m[j];
        if (j>i && (s->coupure[j] || mouvement(m)!=AUCUNE)) break;
        if (!parmi(m,"з із зі в у до туди")) continue;
        bool origine=parmi(m,"з із зі");
        bool reprise=!strcmp(m,"туди");
        const char *nom=m;
        if (!reprise) {
            do {
                if (++j>=s->q || s->coupure[j]) return AUCUNE;
                nom=s->m[j];
            } while (est_vide(nom) || contenance(nom) || descriptif(nom));
            reprise=parmi(nom,"нього неї");
        }
        char l[64];
        if (!reprise && !nom_vesum(nom,origine || !strcmp(m,"до")?'g':'z',l)) return AUCUNE;
        bool correspond=reprise || !strcmp(l,support);
        if (origine) {
            if (depuis) return AUCUNE;
            depuis=true;
            sort=correspond;
        } else {
            if (vers) return AUCUNE;
            vers=true;
            entre=correspond;
        }
    }
    if (vide) return vers && !sort ? APPORT : AUCUNE;
    if (entre==sort) return AUCUNE;
    return entre?APPORT:RETRAIT;
}

/* Un second contenant n'est admis que dans un transfert dont le sens
   est déjà déterminé par le nom de notre récipient. */
static bool autre_extremite(const Scene *s,unsigned i,const char *support)
{
    unsigned a=i;
    while (a && !s->coupure[a]) --a;
    bool transfert=false;
    for (unsigned j=a;j<s->q && (j==a || !s->coupure[j]);++j) {
        enum Action action=mouvement(s->m[j]);
        if (action==AUCUNE) continue;
        if (transfert || (action!=TRANSFERT && action!=APPORT) ||
            orienter(s,j,support,false)==AUCUNE) return false;
        transfert=true;
    }
    return transfert;
}

/* Un nom de contenant compté peut être au pluriel ou au génitif. */
static bool contenants(const char *m,char l[64])
{
    return nom_vesum(m,'f',l) || nom_vesum(m,'m',l) || nom_vesum(m,'z',l) || nom_vesum(m,'g',l);
}

static bool question(const Scene *s,Bilan *b)
{
    unsigned attente=0;
    bool chaque=false,retrait=false;
    for (unsigned i=s->q+1;i<s->n;++i) {
        const char *m=s->m[i];
        if (unite(m)) {
            if (attente && attente!=unite(m)) return false;
            attente=unite(m);
        } else if (b->parts && parmi(m,"в у до") && i+2<s->n &&
                   parmi(s->m[i+1],"кожній кожному кожен кожну кожне кожної кожного")) {
            bool position=parmi(s->m[i+1],"кожній кожному");
            if (chaque || !recipient(b,s->m[i+2],m,position)) return false;
            i+=2;
            chaque=true;
        } else if (b->variation && mouvement(m)==RETRAIT) {
            retrait=true;
        } else if (mouvement(m)==APPORT || mouvement(m)==TRANSFERT ||
                   (b->parts && mouvement(m)==RETRAIT)) {
            if (!parmi(mot_scene(s,s->n-2),"повної повного")) b->apports=true;
        } else if (parmi(m,"вільного вільний") && parmi(mot_scene(s,i+1),"місця об'єм обсяг")) {
            b->espace_libre=true;
            ++i;
        } else if (!strcmp(m,"до") && parmi(mot_scene(s,i+1),"повної повного") && i+2<s->n) {
            if (!recipient(b,s->m[i+2],m,true)) return false;
            i+=2;
            b->espace_libre=true;
        } else if (parmi(m,"ще можна треба потрібно долити додати доливати")) {
            if (!b->espace_libre && !parmi(mot_scene(s,s->n-2),"повної повного")) return false;
        } else if (parmi(m,"містить містять") && i+1<s->n) {
            char l[64];
            if (!nom_vesum(s->m[++i],'s',l) || strcmp(l,b->support)) return false;
        } else if (parmi(m,"в у до") && i+1<s->n) {
            if (!unite(s->m[i+1]) && !recipient(b,s->m[++i],m,!b->apports)) return false;
        } else if (!parmi(m,"об'єм обсяг кількість загальний загальна загалом разом "
                       "всього усього тепер зараз там ньому ній стало є буде лишилося "
                       "залишилося залишилось лишилось залишиться міститься опинилося опинилось "
                       "рідини наявний після цього")) {
            char l[64];
            if (!substance(m,l) || strcmp(l,b->objet)) return false;
        }
    }
    if ((b->espace_libre && (!b->capacite || b->variation || b->apports || b->parts)) ||
        (b->parts && !chaque) || (b->variation && b->apports)) return false;
    if (b->variation && !retrait) {
        /* Pour une demande de stock, la seconde observation est le
           volume final. Reconstituer le prélèvement pour le bilan. */
        if (b->n!=2 || b->facteur[0] || b->facteur[1] || b->termes[1]>b->termes[0]) return false;
        b->termes[1]=b->termes[0]-b->termes[1];
        b->variation=false;
    }
    if (b->parts) b->apports=false;
    if (attente) b->diviseur=attente;
    strcpy(b->unite,b->diviseur==1000?"л":"мл");
    return true;
}

/* Une division demande à la fois un partage explicite et une question
   sur chaque récipient. L'ordre entre dose, verbe et lieu est libre. */
static int partager(const Scene *s,Bilan *b)
{
    bool action=false;
    Bilan v={.nature=CONTENU_MESURE};
    for (unsigned i=0;i<s->q;++i) {
        const char *m=s->m[i];
        if (parmi(m,"порівну однаково")) continue;
        if (!strcmp(m,"для") && i+1<s->q &&
            (nom_vesum(s->m[i+1],'g',NULL) || nom_vesum(s->m[i+1],'c',NULL))) {
            ++i;
            continue;
        }
        if (parmi(m,"в у по на")) {
            unsigned k=nombre_scene(s,i+1,&v.parts);
            if (*v.support || !k || !v.parts) return 3;
            i+=k+1;
            while (i<s->q && (descriptif(s->m[i]) || parmi(s->m[i],"однакових рівних"))) ++i;
            if (i>=s->q || !contenants(s->m[i],v.support)) return 3;
            continue;
        }
        char l[64];
        if (nom_vesum(m,'v',l) && parmi(l,"поділити розподілити розділити розлити налити перелити")) {
            if (action) return 3;
            action=true;
            continue;
        }
        unsigned k=quantite(s,i,&v.termes[0],&v.diviseur);
        if (!k || v.n) return 3;
        ++v.n;
        i+=k-1;
        if (i+1<s->q && substance(s->m[i+1],v.objet)) ++i;
    }
    if (!v.n || !action || !v.parts || !question(s,&v) || v.parts>UINT_MAX/v.diviseur) return 3;
    *b=v;
    return 0;
}

/* Un groupe suivi de « по » mesure la dose de chaque contenant. */
static unsigned lot(const Scene *s,unsigned i,unsigned *facteur,unsigned *volume,unsigned *echelle)
{
    unsigned n,k=nombre_scene(s,i,&n);
    if (!k || !n) return 0;
    unsigned j=i+k;
    while (j<s->q && (descriptif(s->m[j]) || parmi(s->m[j],"повних однакових"))) ++j;
    char l[64];
    if (j+2>=s->q || !contenants(s->m[j],l) || strcmp(s->m[j+1],"по")) return 0;
    k=quantite(s,j+2,volume,echelle);
    if (!k || *volume>UINT_MAX/n) return 0;
    *facteur=n;
    return j+2+k-i;
}

int contenu(const Scene *s,Bilan *b)
{
    if (s->q>=s->n || !parmi(s->m[s->q],"скільки який яка визнач знайди обчисли порахуй")) return 2;
    /* Quand « туди » reprend un lieu décrit dans la question, rétablir
       cette description avant le mouvement pour lire son état initial. */
    if (!strcmp(s->m[0],"туди")) {
        for (unsigned i=s->q+1;i+2<s->n;++i) {
            if (!parmi(s->m[i],"у в") || !est_vide(s->m[i+1])) continue;
            Scene t={0};
            for (unsigned j=i;j<s->n;++j) {
                if (!strcmp(s->m[j],"на") && !strcmp(mot_scene(s,j+1),"початку")) { ++j; continue; }
                t.m[t.n++]=s->m[j];
            }
            t.q=t.n+s->q-1;
            for (unsigned j=1;j<i;++j) {
                t.coupure[t.n]=s->coupure[j];
                t.m[t.n++]=s->m[j];
            }
            return contenu(&t,b);
        }
    }
    bool mesure=false,lieu=false,vide_initial=false,destination=false,partage=false;
    unsigned mouvements=0;
    for (unsigned i=0;i<s->q;++i) {
        const char *m=s->m[i];
        if (parmi(m,"кожне кожен кожна кожній кожному кожного кожну")) return 2;
        /* Un débit par distance et une collecte proportionnelle au solde
           exigent un produit. Le bilan de volumes ne sait que les cumuler. */
        if (!strcmp(m,"кожні") && i && !strcmp(s->m[i-1],"за")) {
            unsigned distance=0,k=nombre_scene(s,i+1,&distance);
            if (k && distance && parmi(mot_scene(s,i+1+k),"фут фути футів милі миль метри метрів"))
                return 2;
        }
        if (!strcmp(m,"зібрати") && !vide_initial && !partage) {
            for (unsigned j=i+1;j+2<s->q;++j)
                if (parmi(s->m[j],"вдвічі удвічі втричі утричі") &&
                    !strcmp(s->m[j+1],"більше") && !strcmp(s->m[j+2],"ніж") &&
                    !strcmp(mot_scene(s,j+3),"залишилося")) return 2;
        }
        /* Un débit par unité de temps décrit une cadence. */
        if (!strcmp(m,"на") && parmi(mot_scene(s,i+1),"секунду хвилину годину день тиждень"))
            return 2;
        partage|=!strcmp(m,"порівну");
        mesure|=unite(m+strspn(m,"0123456789."))!=0 || !strcmp(m,"півлітра") || contenance(m)!=0;
        vide_initial|=est_vide(m);
        destination|=parmi(m,"у в до");
        mouvements+=mouvement(m)>=APPORT;
        lieu|=parmi(m,"у в до з із зі містило містить місткістю об'ємом ємністю");
    }
    if (mesure && partage) return partager(s,b);
    if (!mesure || (!lieu && !vide_initial))
        return 2;
    /* Une question de durée ou un nombre de récipients relève d'un autre lecteur. */
    const char *demande=mot_scene(s,s->q+1);
    if (!unite(demande) && nom_vesum(demande,'m',NULL) && !nom_vesum(demande,'g',NULL) && !vide_initial)
        return 2;
    for (unsigned i=s->q+1;i<s->n;++i) {
        unsigned n;
        if (nombre_scene(s,i,&n) || parmi(s->m[i],"днів дні годин хвилин тижнів місяців"))
            return 2;
    }
    Bilan v={.nature=CONTENU_MESURE};
    enum Action action=AUCUNE;
    const char *prep="";
    /* Avec un seul mouvement vers un contenant vide, la dose peut
       précéder le verbe ou son complément de destination. */
    bool unique=mouvements==1 && vide_initial;
    bool vide=false,attente=false,capacite=false,antepose=false;
    unsigned fraction=0,derniere_unite=0;
    char source[64]={0},prelevement[64]={0};
    bool partie=false,prelever=false;
    for (unsigned i=0;i<s->q;++i) {
        const char *m=s->m[i];
        unsigned vol,echelle;
        if (parmi(m,"там туди ж ще і й та а потім далі спочатку згодом знову "
                    "додатково також вже уже спершу тоді")) continue;
        if (!strcmp(m,"для") && i+1<s->q && nom_vesum(s->m[i+1],'g',NULL)) { ++i; continue; }
        if (v.n==1 && !strcmp(m,"після") && !strcmp(mot_scene(s,i+1),"того") &&
            !strcmp(mot_scene(s,i+2),"як")) { i+=2; continue; }
        if (v.n==1 && !strcmp(m,"частину") && !partie) {
            partie=true;
            char l[64];
            if (i+1<s->q && substance(s->m[i+1],l)) {
                if (strcmp(l,v.objet)) return 3;
                ++i;
            }
            continue;
        }
        if (v.n==1 && attente && action==RETRAIT && !v.variation) {
            char l[64];
            if (nom_vesum(m,'v',l) && parmi(l,"залишитися лишитися")) {
                v.variation=true;
                continue;
            }
        }
        if (unique && action==APPORT && attente && !fraction) {
            if ((!strcmp(m,"до") && parmi(mot_scene(s,i+1),"краю верху вінця")) ||
                (!strcmp(m,"по") && parmi(mot_scene(s,i+1),"вінця краї"))) {
                fraction=1;
                ++i;
                continue;
            }
            if (parmi(m,"наполовину повністю вщерть")) {
                fraction=!strcmp(m,"наполовину")?2:1;
                continue;
            }
        }
        if (parmi(m,"в у із зі з до")) {
            if (*prep) return 3;
            prep=m;
            continue;
        }
        if (est_vide(m)) {
            if ((v.n && !unique && !antepose) || parmi(prep,"із з зі")) return 3;
            if (action==STOCK && attente) {
                attente=false;
                action=AUCUNE;
            }
            vide=true;
            antepose=false;
            continue;
        }
        unsigned limite=contenance(m);
        if (limite) {
            if (v.capacite) return 3;
            v.capacite=limite;
            continue;
        }
        if (parmi(m,"місткість ємність об'єм") && !*prep && !v.capacite && (!*v.support || fraction)) {
            capacite=true;
            prep="до";
            continue;
        }
        if (capacite && parmi(m,"становить складає дорівнює є")) continue;
        if (parmi(m,"розрахований розрахована розраховане") && !strcmp(mot_scene(s,i+1),"на")) continue;
        if (parmi(m,"місткістю об'ємом ємністю на вміщує уміщує")) {
            if (v.capacite || capacite || !*v.support || attente) return 3;
            capacite=true;
            continue;
        }
        if (*prep) {
            if (!*v.support && descriptif(m) && i+1<s->q && !s->coupure[i+1] &&
                mouvement(s->m[i+1])==AUCUNE) continue;
            if (unique && destination && parmi(prep,"із з зі")) {
                if (*source || !nom_vesum(m,'g',source)) return 3;
            } else if (!recipient(&v,m,prep,parmi(prep,"у в") && mouvement(mot_scene(s,i+1))==STOCK) &&
                       (!v.n || !autre_extremite(s,i,v.support))) return 3;
            prep="";
            continue;
        }
        enum Action a=mouvement(m);
        if (a!=AUCUNE) {
            if (attente || capacite) return 3;
            if (a==TRANSFERT) {
                a=orienter(s,i,v.support,unique);
                if (a==AUCUNE) return 3;
            } else if (a==APPORT && v.n && orienter(s,i,v.support,false)==RETRAIT) {
                a=RETRAIT;
            }
            char verbe[64];
            prelever=a==APPORT && v.n && nom_vesum(m,'v',verbe) &&
                     parmi(verbe,"набрати набирати") && orienter(s,i,v.support,false)==AUCUNE;
            if (a==RETRAIT) nom_vesum(m,'v',prelevement);
            if (antepose && !vide) {
                if (a!=APPORT) return 3;
                continue;
            }
            action=a;
            attente=true;
            continue;
        }
        unsigned facteur=0;
        unsigned k=quantite(s,i,&vol,&echelle);
        if (!k && attente && (action==APPORT || action==RETRAIT)) {
            bool contenu_lot=!strcmp(m,"вміст");
            k=lot(s,i+contenu_lot,&facteur,&vol,&echelle);
            if (k && contenu_lot) ++k;
            if (k && prelever && !contenu_lot) action=RETRAIT;
            if (k && action==APPORT && v.n && !contenu_lot) return 3;
        }
        /* La dose suivante peut reprendre l’unité de la précédente.
           Ne pas confondre un autre nom compté avec cette ellipse. */
        if (!k && derniere_unite && (action==APPORT || action==RETRAIT) &&
            (attente || (i && !strcmp(s->m[i-1],"ще")))) {
            unsigned valeur;
            k=nombre_scene(s,i,&valeur);
            if (k) {
                if ((i+k<s->q && !s->coupure[i+k]) || valeur>UINT_MAX/derniere_unite) return 3;
                vol=valeur*derniere_unite;
                echelle=derniere_unite;
            }
        }
        if (!k) {
            char l[64];
            if ((nom_vesum(m,'n',l) || nom_vesum(m,'a',l) || parmi(m,"я ми ти ви він вона вони") ||
                (*v.support && parmi(m,"його її"))) && mouvement(mot_scene(s,i+1))!=AUCUNE) continue;
            if (unique && attente && action==APPORT && !*v.objet && nom_vesum(m,'i',l) &&
                !nombre_scene(s,i,&vol) && identifier(v.objet,l)) continue;
            if ((!*v.support || (vide && v.capacite)) && !v.n && !strstr(m,"літров") &&
                nom_vesum(m,'s',l) && identifier(v.support,l)) continue;
            return 3;
        }
        if (v.vide_suppose && !attente && (i==0 || !parmi(s->m[i-1],"і й та ще"))) return 3;
        i+=k-1;
        if (capacite) {
            if (!vol) return 3;
            v.capacite=vol;
            capacite=false;
            continue;
        }
        derniere_unite=echelle;
        if (!v.diviseur) v.diviseur=echelle;
        /* Un groupe mesuré en tête précède parfois son verbe de versement. */
        if (!v.n && !vide && vide_initial && mouvements && action==AUCUNE) {
            antepose=true;
            action=APPORT;
        }
        if (!v.n && (vide || antepose || unique)) v.termes[v.n++]=0;
        if (!v.n && action==APPORT && !v.capacite && *v.support) {
            v.vide_suppose=true;
            v.termes[v.n++]=0;
        }
        if ((action==APPORT && !v.n) || (action==RETRAIT && (!v.n || v.vide_suppose))) return 3;
        if ((action==STOCK || action==AUCUNE) && v.n) return 3;
        if (v.n>=sizeof v.termes/sizeof *v.termes) return 3;
        v.facteur[v.n]=facteur;
        v.retrait[v.n]=action==RETRAIT;
        v.termes[v.n++]=vol;
        attente=false;
        char l[64];
        while (i+2<s->q && !s->coupure[i+1] && !s->coupure[i+2] &&
               (descriptif(s->m[i+1]) || parmi(s->m[i+1],"такого самого тієї самої")) &&
               !nom_vesum(s->m[i+1],'g',NULL)) ++i;
        if (i+1<s->q && !s->coupure[i+1] && substance(s->m[i+1],l)) {
            if (!identifier(v.objet,l)) return 3;
            ++i;
        }
    }
    /* Un remplissage relatif exige une capacité connue et une mesure
       exacte en millilitres, même si la capacité est énoncée ensuite. */
    if (fraction) {
        if (v.n || !attente || !v.capacite || v.capacite%fraction || !*v.objet) return 3;
        v.termes[v.n++]=0;
        v.termes[v.n++]=v.capacite/fraction;
        v.diviseur=1000;
        attente=false;
    }
    if (!v.n || !*v.support || attente || capacite || *prep || !strcmp(source,v.support)) return 3;
    if (!*v.objet) strcpy(v.objet,"рідина");
    if ((partie && !v.variation) || !question(s,&v)) return 3;
    if (v.vide_suppose && !v.apports && (v.n<3 || v.capacite)) return 3;
    if (v.apports) {
        if (v.termes[0] || v.variation) return 3;
        /* Un verbe précis peut viser une seule étape. Ne cumuler les
           étapes que si la demande porte sur l'ensemble des apports. */
        for (unsigned i=s->q+1;i<s->n;++i) {
            char l[64];
            if (mouvement(s->m[i])>=APPORT && (!nom_vesum(s->m[i],'v',l) ||
                !parmi(l,"налити налляти наливати влити улити перелити вилити"))) return 3;
        }
        v.vide_suppose=false;
    }
    if (v.variation) {
        if (v.n!=2 || !*prelevement || v.facteur[0] || v.facteur[1]) return 3;
        for (unsigned i=s->q+1;i<s->n;++i) {
            char l[64];
            if (mouvement(s->m[i])==RETRAIT &&
                (!nom_vesum(s->m[i],'v',l) || strcmp(l,prelevement))) return 3;
        }
    }
    unsigned reste=0;
    for (unsigned i=0;i<v.n;++i) {
        unsigned x=v.termes[i]*(v.facteur[i]?v.facteur[i]:1);
        if (v.apports && v.retrait[i]) return 3;
        if (v.retrait[i]?x>reste:x>UINT_MAX-reste) return 3;
        reste=v.retrait[i]?reste-x:reste+x;
        if (v.capacite && reste>v.capacite) return 3;
    }
    *b=v;
    return 0;
}

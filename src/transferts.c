/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "don.h"
#include "noms.h"
#include "numeraux.h"
#include <limits.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Un compte est défini par un propriétaire et un lemme d'objet.
   Un transfert interne débite et crédite la même quantité. */
enum { PERSONNES = 12, COMPTES = 24 };
typedef struct {
    int qui, solde;
    char objet[64], calcul[256];
} Compte;
typedef struct {
    char texte[LIGNE], noms[PERSONNES][64];
    const char *mots[MOTS];
    bool majuscule[MOTS];
    Compte comptes[COMPTES];
    int n, personnes, comptes_n, sujet, param, actions, jour;
    char action;
    char dernier[64];
    bool externe[PERSONNES], incoherent, mouvement;
    /* Un transfert occupe au moins deux mots, même dans une ellipse. */
    EtapeDon dons[MOTS/2];
    int nb_dons, transferts, initial, demande, interrogation;
    bool ponctuation_inconnue;
} Journal;

static bool est(const char *s, const char *mots)
{
    while (*mots) {
        size_t n=strcspn(mots," ");
        if (!strncmp(s,mots,n) && !s[n]) return true;
        mots+=n+(mots[n]!=0);
    }
    return false;
}

static bool decouper(Journal *j, const char *s, size_t taille)
{
    mbstate_t entree={0}, sortie={0};
    size_t k=0;
    bool ouvert=false, nombre=false;
    for (size_t i=0;i<taille;) {
        if (j->n>=MOTS || k+8>=sizeof j->texte) return false;
        wchar_t c;
        size_t lu=mbrtowc(&c,s+i,taille-i,&entree);
        if (!lu || lu>taille-i) return false;
        i+=lu;
        if (c==0x2019 || c==0x02bc) c=39;
        bool chiffre=c>='0' && c<='9';
        if (iswalpha(c) || chiffre || c==39) {
            if (ouvert && chiffre!=nombre) return false;
            if (!ouvert) {
                j->majuscule[j->n]=iswupper(c)!=0;
                j->mots[j->n++]=j->texte+k;
            }
            ouvert=true;
            nombre=chiffre;
            char octets[MB_LEN_MAX];
            size_t m=wcrtomb(octets,(wchar_t)towlower(c),&sortie);
            if (m>4) return false;
            memcpy(j->texte+k,octets,m);
            k+=m;
        } else {
            if (ouvert && nombre && (c==',' || c=='.') && i<taille && s[i]>='0' && s[i]<='9')
                return false;
            if (ouvert) j->texte[k++]=0;
            ouvert=false;
            if (c==L'?' && !j->interrogation) j->interrogation=j->n+1;
            else if (!wcschr(L" .\t\r\n",c) && c!=0xa0 && c!=0x202f)
                j->ponctuation_inconnue=true;
            if (iswspace(c) || c==0xa0 || c==0x202f || c==0x2014) continue;
            if (!wcschr(L".,;?!",c)) return false;
            j->mots[j->n++]=c==',' ? "," : ".";
        }
    }
    j->texte[k]=0;
    return j->n!=0;
}

static bool objet(const char *s, char lemme[64])
{
    if (est(s,"гривень гривні гривню гривня грн")) { strcpy(lemme,"гривня"); return true; }
    if (est(s,"доларів долари долар")) { strcpy(lemme,"долар"); return true; }
    return nom_vesum(s,'m',lemme) || nom_vesum(s,'f',lemme) || nom_vesum(s,'s',lemme);
}

static bool famille(const char *s)
{
    return est(s,"мама тато батько дідусь бабуся брат сестра син дочка дівчинка хлопчик");
}

static int jour(const char *mot)
{
    static const char *const jours[]={"понеділок","вівторок","середу","четвер","п'ятницю","суботу","неділю"};
    for (int i=0;i<7;++i) if (!strcmp(mot,jours[i])) return i+1;
    return 0;
}

static char verbe(const char *s)
{
    if (est(s,"має мав мала маю було були був була є маєш")) return '=';
    char lemme[64];
    if (!nom_vesum(s,'v',lemme)) return 0;
    if (est(lemme,"лежати стояти зберігатися")) return '=';
    if (est(lemme,"дати давати віддати віддавати передати передавати подарувати дарувати переслати")) return '>';
    if (est(s,"поклали додали насипали принесли")) return '+';
    if (est(s,"взяли забрали прибрали вийняли")) return '-';
    if (est(lemme,"отримати отримувати одержати одержувати купити купувати знайти знаходити додати зібрати заробити виграти")) return '+';
    if (est(lemme,"загубити втратити загублювати втрачати з'їсти їсти з'їдати витратити витрачати продати використати викинути роздати позбутися")) return '-';
    return 0;
}

/* Un pronom doit désigner une seule personne compatible. */
static int pronom(const Journal *j, const char *s, int sauf)
{
    bool femme=est(s,"вона їй неї");
    int id=-1;
    for (int i=0;i<j->personnes;++i) {
        const char *nom=j->noms[i];
        if (i==sauf || est(nom,"я")) continue;
        size_t n=strlen(nom);
        bool feminin=n>=2 && est(nom+n-2,"а я") && !est(nom,"микола ілля кузьма микита хома");
        if (est(nom,"саша женя валя слава")) return -1;
        if (feminin!=femme) continue;
        if (id!=-1) return -1;
        id=i;
    }
    return id;
}

static int personne(Journal *j, const char *nom)
{
    for (int i=0;i<j->personnes;++i)
        if (!strcmp(nom,j->noms[i])) return i;
    if (j->personnes>=PERSONNES || strlen(nom)>=64) return -1;
    strcpy(j->noms[j->personnes],nom);
    return j->personnes++;
}

static int nommer(Journal *j, int i, bool genitif, int sauf)
{
    const char *s=j->mots[i];
    if (est(s,"він вона нього неї йому їй")) return pronom(j,s,sauf);
    if (est(s,"я мене мені")) return personne(j,"я");
    char nom[64];
    if (nom_vesum(s,genitif?'p':'n',nom)) return personne(j,nom);
    if (genitif && genitif_precise(s,j->mots,(unsigned)j->n,nom)) return personne(j,nom);
    if (genitif && nom_vesum(s,'l',nom)) return personne(j,nom);
    if (famille(s)) return personne(j,s);
    if (genitif && objet(s,nom) && famille(nom)) return personne(j,nom);
    if (j->majuscule[i] && strlen(s)<64) return personne(j,s);
    return -1;
}

static Compte *compte(Journal *j, int qui, const char *quoi)
{
    for (int i=0;i<j->comptes_n;++i) {
        Compte *c=&j->comptes[i];
        if (c->qui==qui && !strcmp(quoi,c->objet)) return c;
    }
    return NULL;
}

/* Un même datif peut appartenir à plusieurs prénoms. Un seul titulaire
   déjà cité peut le préciser. Sans titulaire, garder la forme de surface
   et vérifier le solde pour chaque candidat. Deux comptes possibles
   exigent une précision. La chaîne vide signale ce dernier cas. */
static const struct { const char *forme, *nom; } homonymes[] = {
#include "datifs.inc"
};

static const char *datif_contextuel(const Journal *j, const char *s)
{
    const char *unique=destinataire(s);
    if (unique || !j->comptes_n) return unique;
    const char *choix=NULL;
    bool connu=false;
    for (size_t i=0;i<sizeof homonymes/sizeof *homonymes;++i) {
        if (strcmp(s,homonymes[i].forme)) continue;
        connu=true;
        const char *nom=homonymes[i].nom;
        for (int k=0;k<j->comptes_n;++k)
            if (!strcmp(nom,j->noms[j->comptes[k].qui])) {
                if (choix && strcmp(nom,choix)) return "";
                choix=nom;
            }
    }
    return choix ? choix : connu ? s : NULL;
}

static bool mouvement(Journal *j, int qui, const char *quoi, char op, int v, const char *ref)
{
    Compte *c=compte(j,qui,quoi);
    if (op=='=') {
        if (c || j->comptes_n>=COMPTES || j->externe[qui]) return false;
        c=&j->comptes[j->comptes_n++];
        c->qui=qui;
        strcpy(c->objet,quoi);
    }
    if (!c) return false;
    if (op=='-' && c->solde<v) {
        j->incoherent=true;
        return false;
    }
    c->solde+=op=='-' ? -v : v;
    size_t n=strlen(c->calcul);
    if (n+strlen(ref)+2>sizeof c->calcul) return false;
    if (n) c->calcul[n++]=op;
    strcpy(c->calcul+n,ref);
    return true;
}

/* Pour une ellipse, le compte doit suffire à déterminer l'objet. */
static bool completer(const Journal *j, int qui, char quoi[64])
{
    if (*quoi) return true;
    for (int i=0;i<j->comptes_n;++i) {
        if (j->comptes[i].qui!=qui) continue;
        if (*quoi) return false;
        strcpy(quoi,j->comptes[i].objet);
    }
    return *quoi!=0;
}

static bool evenement(Journal *j, int debut, int fin, bool suite)
{
    int sujet=-1, cible=-1, valeur=-1, source=-1, unite=1;
    char op=0, quoi[64]="", ref[16];
    bool possession=false, impersonnel=false;
    const char *forme_dative=NULL;
    for (int i=debut;i<fin;++i) {
        const char *s=j->mots[i];
        if (i==debut && est(s,"якщо")) continue;
        if (i==debut && i+1<fin && j->majuscule[i+1] && nom_vesum(j->mots[i+1],'n',NULL) &&
            nom_vesum(s,'s',NULL) && !nom_vesum(s,'n',NULL) && !famille(s)) continue;
        if (i+1<fin && est(s,"у в") && jour(j->mots[i+1])) {
            int date=jour(j->mots[++i]);
            if (date<j->jour) return false;
            j->jour=date;
            continue;
        }
        if (i+1<fin && est(s,"нових нові нову") && est(j->mots[i+1],"пар пари пару")) continue;
        if (valeur>=0 && unite==1 && est(s,"пар пари пара пару дюжину дюжин дюжини")) {
            unite=est(s,"пар пари пара пару") ? 2 : 12;
            continue;
        }
        if (est(s,"спочатку потім тоді згодом ще далі сьогодні вчора тепер пізніше також нарешті")) continue;
        if (i+1<fin && ((est(s,"до після") && est(j->mots[i+1],"сніданку обіду вечері"))
            || (est(s,"по") && est(j->mots[i+1],"обіді вечері сніданку")))) {
            ++i;
            continue;
        }
        if (est(s,"від")) {
            if (++i>=fin || source!=-1) return false;
            source=nommer(j,i,true,sujet);
            if (source<0) return false;
            continue;
        }
        if (est(s,"у в з зі із на")) {
            if (++i>=fin || sujet!=-1) return false;
            sujet=nommer(j,i,true,-1);
            if (sujet<0) return false;
            possession=est(s,"у в на");
            continue;
        }
        unsigned v;
        int n=(int)lire_numeral(j->mots+i,(unsigned)(fin-i),&v);
        if (n) {
            if (valeur>=0 || v>9999) return false;
            valeur=(int)v;
            if (*s>='0' && *s<='9') {
                if (j->param>=23) return false;
                snprintf(ref,sizeof ref,"%c",'a'+j->param++);
            } else snprintf(ref,sizeof ref,"%u",v);
            i+=n-1;
            continue;
        }
        char action=verbe(s);
        if (action) {
            if (op) return false;
            op=action;
            impersonnel=est(s,"дали подарували передали віддали надіслали");
            continue;
        }
        const char *datif=j->majuscule[i] ? datif_contextuel(j,s) : destinataire(s);
        if (datif && !*datif) {
            j->incoherent=true;
            return false;
        }
        /* Après un nombre, « олені » peut être le pluriel de « олень ».
           L'accord et la minuscule distinguent cet objet du prénom. */
        if (datif && valeur>=0 && !*quoi && !j->majuscule[i] &&
            nom_vesum(s,accord_nombre((unsigned)valeur),quoi)) continue;
        /* Le titulaire d'un stock est sujet. Dans un don, la présence
           d'un autre datif univoque départage un prénom invariable. */
        if (datif && sujet<0 && nom_vesum(s,'n',NULL)) {
            if (cible>=0 || op=='=') datif=NULL;
            for (int k=i+1;datif && k<fin;++k) {
                const char *autre=j->mots[k];
                if (verbe(autre)=='=' ||
                    (datif_contextuel(j,autre) && !nom_vesum(autre,'n',NULL))) datif=NULL;
            }
        }
        char proche[64];
        bool parent=nom_vesum(s,'l',proche) && famille(proche);
        if (datif || parent || est(s,"їй йому мені")) {
            if (cible!=-1) {
                if (j->comptes_n && (datif || forme_dative)) j->incoherent=true;
                return false;
            }
            if (datif) forme_dative=s;
            cible=datif || parent ? personne(j,datif ? datif : proche) : nommer(j,i,false,sujet);
            if (cible<0) return false;
            continue;
        }
        if (est(s,"він вона я") || famille(s) || nom_vesum(s,'n',NULL) ||
            (j->majuscule[i] && !objet(s,(char[64]){0}))) {
            if (sujet<0) sujet=nommer(j,i,false,-1);
            else if (cible<0 && (op=='>' || (!op && suite && j->action=='>'))) {
                /* Deux nominatifs ne justifient pas un datif. */
                if (nom_vesum(s,'n',NULL)) {
                    j->incoherent=true;
                    return false;
                }
                cible=nommer(j,i,false,sujet);
            }
            else return false;
            if (sujet<0) return false;
            continue;
        }
        if (est(s,"другу подрузі друзям дітям")) {
            if (cible!=-1) return false;
            cible=-2;
            continue;
        }
        if (*quoi || !objet(s,quoi)) return false;
    }
    if (valeur<0) return false;
    if (unite>1) {
        valeur*=unite;
        size_t k=strlen(ref);
        snprintf(ref+k,sizeof ref-k,"*%d",unite);
    }
    if (!op) op=possession ? '=' : suite ? j->action : 0;
    if (op=='>' && sujet<0 && cible>=0 && impersonnel) {
        if (forme_dative) j->mouvement=true;
        sujet=cible;
        cible=-1;
        op='+';
    }
    if (sujet<0 && suite) sujet=j->sujet;
    if (sujet<0 && j->personnes==1 && j->actions) sujet=j->sujet;
    if (sujet<0 || !op || (op!='>' && cible!=-1)) return false;
    if (sujet==cible) {
        j->incoherent=true;
        return false;
    }
    if (source>=0 && (op!='+' || source==sujet)) return false;
    if (op=='=' && suite && !*quoi && sujet!=j->sujet && unite==1) strcpy(quoi,j->dernier);
    if (!completer(j,sujet,quoi)) {
        /* Plusieurs stocks chez le donneur ne permettent aucune ellipse. */
        if (*quoi) {
            j->incoherent=true;
            return false;
        }
        if (cible<0 || !completer(j,cible,quoi)) return false;
    }
    if (source>=0) {
        j->mouvement=true;
        if (compte(j,source,quoi)) {
            if (!mouvement(j,source,quoi,'-',valeur,ref)) return false;
        } else j->externe[source]=true;
    }
    /* « A donne à B » et « B reçoit de A » désignent le même mouvement.
       Si un seul compte est connu, seul son solde peut être demandé. */
    if (!j->actions && op=='=') j->initial=valeur;
    if (op=='>' && j->comptes_n && !compte(j,sujet,quoi) && !compte(j,cible,quoi)) {
        j->incoherent=true;
        return false;
    }
    if (op=='>') ++j->transferts;
    if (op=='>' && forme_dative) {
        if (j->nb_dons>=MOTS/2) return false;
        const char *lemme=datif_contextuel(j,forme_dative);
        if (!lemme || strcmp(lemme,j->noms[cible])) return false;
        j->dons[j->nb_dons++]=(EtapeDon){
            .debut=debut, .fin=fin, .quantite=valeur,
            .donneur=j->noms[sujet], .datif=forme_dative, .beneficiaire=lemme,
            .alternatives=lemme==forme_dative, .signe=compte(j,sujet,quoi)?'-':'+'
        };
        if (!compte(j,sujet,quoi) || !compte(j,cible,quoi)) j->mouvement=true;
    }
    if (op=='>' && cible>=0 && !compte(j,sujet,quoi) && compte(j,cible,quoi))
        j->externe[sujet]=true;
    else if (!mouvement(j,sujet,quoi,op=='>'?'-':op,valeur,ref)) return false;
    if (cible>=0) {
        if (compte(j,cible,quoi)) {
            if (!mouvement(j,cible,quoi,'+',valeur,ref)) return false;
        } else j->externe[cible]=true;
    }
    j->action=op;
    j->sujet=sujet;
    strcpy(j->dernier,quoi);
    ++j->actions;
    return true;
}

static bool interroger(Journal *j, int i, Ligne *f)
{
    /* Une condition finale décrit un mouvement avant le solde demandé. */
    int fin=j->n;
    for (int k=i;k+1<fin;++k)
        if (est(j->mots[k],",") && est(j->mots[k+1],"якщо")) {
            if (!evenement(j,k+2,fin,false)) return false;
            fin=k;
            break;
        }
    bool inclus[PERSONNES]={0}, ensemble=false, genitif=false;
    int cites=0;
    char quoi[64]="";
    for (;i<fin;++i) {
        const char *s=j->mots[i];
        if (i+1<fin && est(s,"у в") && jour(j->mots[i+1])) {
            if (jour(j->mots[++i])<j->jour) return false;
            continue;
        }
        if (est(s,".")) return false;
        if (est(s,"на") && i+1<fin && est(j->mots[i+1],"двох трьох чотирьох")) {
            int n=est(j->mots[i+1],"двох") ? 2 : est(j->mots[i+1],"трьох") ? 3 : 4;
            if ((cites ? cites : j->personnes)!=n) {
                j->incoherent=true;
                return false;
            }
            ++i;
            ensemble=true;
            continue;
        }
        if (est(s,"у в на")) { genitif=true; continue; }
        if (est(s,"і й та")) continue;
        if (est(s,"разом всього усього загалом сумарно них обох всіх усіх")) {
            if (est(s,"обох") && (cites ? cites : j->personnes)!=2) return false;
            ensemble=true;
            continue;
        }
        if (est(s,"тепер зараз ще залишилось залишилося залишилися залишились залишиться буде є має мають стало лишилося лишилось")) continue;
        if (est(s,"він вона я мене нього неї") || famille(s) || nom_vesum(s,genitif?'p':'n',NULL) ||
            (genitif && (!cites || est(j->mots[i-1],"і й та у в на"))) || j->majuscule[i]) {
            int id=nommer(j,i,genitif,-1);
            if (id<0 || inclus[id] || j->externe[id]) return false;
            inclus[id]=true;
            ++cites;
        } else if (*quoi || !objet(s,quoi)) return false;
    }
    if (!cites && !ensemble && j->personnes!=1) return false;
    size_t k=0;
    bool explicite=*quoi!=0;
    for (int p=0;p<j->personnes;++p) {
        if (cites && !inclus[p]) continue;
        if (j->externe[p]) return false;
        char nom[64];
        strcpy(nom,explicite ? quoi : "");
        if (!completer(j,p,nom)) return false;
        if (!*quoi) strcpy(quoi,nom);
        if (strcmp(nom,quoi)) return false;
        Compte *c=compte(j,p,nom);
        if (!c) return false;
        j->demande=p;
        int n=snprintf(f->texte+k,sizeof f->texte-k,"%s%s",k?"+":"",c->calcul);
        if (n<0 || (size_t)n>=sizeof f->texte-k) return false;
        k+=(size_t)n;
    }
    /* Les questions de simple lecture relèvent du lecteur d'inventaire. */
    return k>0 && strpbrk(f->texte,"+-")!=NULL;
}

/* Une seule phrase peut énumérer plusieurs sorties du même stock.
   Le journal vérifie le titulaire, chaque débit et la personne interrogée.
   Ici, chaque groupe doit fournir un nombre et un destinataire. */
static bool enumeration(const Journal *j)
{
    const char *const *m=j->mots;
    const Compte *c=j->comptes;
    if (j->transferts<2 || j->demande!=c->qui || j->interrogation!=j->n+1 ||
        j->n<9 || j->dons[0].debut!=6 || !j->majuscule[1] || strcmp(m[5],".")) return false;
    bool possession=est(m[0],"у в") && est(m[2],"є було");
    bool titre=nom_vesum(m[0],'s',NULL) && !nom_vesum(m[0],'n',NULL) && est(m[2],"має мав мала");
    if ((!possession && !titre) || !est(m[6],"він вона")) return false;
    if (!est(m[7],"віддає дає дарує передає") &&
        !est(m[7],est(m[6],"він") ? "віддав дав подарував передав" :
                                     "віддала дала подарувала передала")) return false;
    char nom[64];
    if (!nom_vesum(m[4],accord_nombre((unsigned)j->initial),nom) || strcmp(nom,c->objet))
        return false;
    int pos=8;
    for (int k=0;k<j->transferts;++k) {
        if (k && (pos>=j->n || !est(m[pos++],"і й та ,"))) return false;
        if (pos>=j->n) return false;
        unsigned valeur;
        int n=(int)lire_numeral(m+pos,(unsigned)(j->n-pos),&valeur);
        if (!n || !valeur || pos+n>=j->n) return false;
        pos+=n;
        /* L'objet doit être nommé au premier groupe. Il peut être repris
           ensuite avec l'accord qui correspond au nouveau nombre. */
        if (nom_vesum(m[pos],accord_nombre(valeur),nom) && !strcmp(nom,c->objet)) ++pos;
        else if (!k) return false;
        if (pos>=j->n) return false;
        const char *datif=destinataire(m[pos]);
        bool proche=nom_vesum(m[pos],'d',nom) && famille(nom);
        if (!(j->majuscule[pos] && datif) && !proche) return false;
        ++pos;
    }
    if (pos+5>j->n || strcmp(m[pos],".") || strcmp(m[pos+1],"скільки") ||
        !nom_vesum(m[pos+2],'m',nom) || strcmp(nom,c->objet)) return false;
    pos+=3;
    bool reste=est(m[pos],"залишилось залишилося");
    if (reste) ++pos;
    if (pos+2>j->n || !est(m[pos],"у в") || !j->majuscule[pos+1]) return false;
    pos+=2;
    return pos==j->n || (!reste && pos+1==j->n && est(m[pos],"залишилось залишилося"));
}

/* Transmettre la proposition du journal sans modifier le texte source. */
static int preuve_don(const Journal *j, const char *texte, size_t taille, FILE *sortie)
{
    if (j->ponctuation_inconnue || (j->interrogation && j->interrogation!=j->n+1)) return 3;
    if (j->nb_dons!=j->transferts) return 3;
    const Compte *c=j->comptes;
    DonPropose d={
        .mots=j->mots, .n=j->n, .etapes=j->dons, .nombre=j->nb_dons,
        .titulaire=j->noms[c->qui], .objet=c->objet, .cible=j->noms[j->demande],
        .initial=j->initial, .resultat=c->solde
    };
    return proposer_don(&d,texte,taille,sortie);
}

/* Une proposition mal comprise peut encore désigner un don. Si un
   compte est déjà ouvert, ignorer cette proposition fausserait le solde. */
static bool don_incomplet(const Journal *j, int debut)
{
    if (!j->comptes_n) return false;
    bool transfert=false, datif=false;
    for (int i=debut;i<j->n && !est(j->mots[i],". скільки");++i) {
        const char *s=j->mots[i];
        if (verbe(s)=='>') transfert=true;
        /* Un prénom invariable, à lui seul, ne prouve pas la présence
           d'un bénéficiaire. Un autre lecteur peut résoudre la phrase. */
        if (datif_contextuel(j,s) && !nom_vesum(s,'n',NULL)) datif=true;
    }
    return transfert && datif;
}

static int journal(const char *texte, size_t taille, Ligne *formule, bool prioritaire, FILE *sortie)
{
    Journal j={.sujet=-1, .initial=-1, .demande=-1};
    if (!texte || !formule || taille>=LIGNE || !decouper(&j,texte,taille)) return 2;
    if (est(j.mots[j.n-1],".")) --j.n;
    int debut=0;
    bool suite=false;
    for (int i=0;i<j.n;++i) {
        const char *s=j.mots[i];
        bool question=est(s,"скільки");
        if (!question && !est(s,". , і й та а потім згодом тоді")) continue;
        if (i>debut && !evenement(&j,debut,i,suite))
            return j.incoherent || (j.nb_dons && j.mouvement) || don_incomplet(&j,debut) ? 3 : 2;
        if (question) {
            /* Si un don externe est établi, une cible indéterminée ne doit
               jamais retomber sur le seul nombre connu de l'inventaire. */
            if (j.actions<2 || i+1>=j.n || !interroger(&j,i+1,formule))
                return j.incoherent || (j.nb_dons && j.mouvement) ? 3 : 2;
            /* Toute la suite doit être couverte. Aucun préfixe isolé ne
               peut fournir une preuve pour le récit complet. */
            if (j.nb_dons && j.actions==j.transferts+1 && j.comptes_n==1 &&
                j.initial>=0 && j.demande>=0) {
                if (enumeration(&j)) return sortie ? 3 : 0;
                int code=preuve_don(&j,texte,taille,sortie);
                if (code || sortie) return code;
                strcpy(formule->texte,"?don");
                return 0;
            }
            if (sortie) return 2;
            return prioritaire && !j.mouvement ? 2 : 0;
        }
        if (est(s,".")) suite=false;
        else if (i>debut) suite=true;
        debut=i+1;
    }
    return 2;
}

/* Le transfert avec donneur explicite prime sur la lecture du seul stock initial. */
int mouvements_explicites(const char *texte, size_t taille, Ligne *formule)
{
    return journal(texte,taille,formule,true,NULL);
}

int transferts(const char *texte, size_t taille, Ligne *formule)
{
    return journal(texte,taille,formule,false,NULL);
}

/* Le marqueur ?don ne contient ni rôles ni résultat. Tout est relu. */
int certifier_don(const char *texte, size_t taille, FILE *sortie)
{
    Ligne formule={0};
    return journal(texte,taille,&formule,true,sortie);
}

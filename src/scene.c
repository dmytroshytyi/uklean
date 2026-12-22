/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "scene.h"
#include "noms.h"
#include "numeraux.h"
#include <limits.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

const char *mot_scene(const Scene *s, unsigned i)
{
    return i<s->n?s->m[i]:"";
}

bool parmi(const char *s, const char *liste)
{
    size_t n=strlen(s);
    while (*liste) {
        size_t k=strcspn(liste," ");
        if (k==n && !memcmp(s,liste,k)) return true;
        liste+=k+(liste[k]!=0);
    }
    return false;
}

unsigned nombre_scene(const Scene *s, unsigned i, unsigned *valeur)
{
    if (i>=s->n) return 0;
    unsigned limite=1;
    while (i+limite<s->n && limite<5 && !s->coupure[i+limite]) ++limite;
    unsigned n=lire_numeral(s->m+i,limite,valeur);
    if (n) return n;
    if (limite>1 && parmi(s->m[i],"пара пару парою") && nom_vesum(s->m[i+1],'m',NULL)) {
        *valeur=2;
        return 1;
    }
    /* Les quantités à l'instrumental et les collectifs sont des cardinaux.
       Le cas du nom et la relation détermineront leur rôle. */
    static const char *const formes[]={
        "", "одним однією одною одному одній одного одну", "двома двом двоє двох",
        "трьома трьом троє трьох", "чотирма чотирьом четверо чотирьох",
        "п'ятьма п'ятьома п'ятеро п'яти", "шістьма шістьома шестеро шести",
        "сьома сімома семеро семи", "вісьмома вісьма восьмеро восьми",
        "дев'ятьма дев'ятьома дев'ятеро дев'яти", "десятьма десятьома десятеро десяти",
        "одинадцятьма одинадцятьома", "дванадцятьма дванадцятьома"
    };
    for (unsigned j=1;j<sizeof formes/sizeof *formes;++j)
        if (parmi(s->m[i],formes[j])) { *valeur=j; return 1; }
    if (!strcmp(s->m[i],"ста")) {
        unsigned suite=0, k=0;
        if (limite>1 && strcmp(s->m[i+1],"ста")) k=nombre_scene(s,i+1,&suite);
        if (k && suite>=100) return 0;
        *valeur=100+suite;
        return k+1;
    }
    static const char *const dizaines[]={
        "тринадцятьма тринадцятьома","чотирнадцятьма чотирнадцятьома",
        "п'ятнадцятьма п'ятнадцятьома","шістнадцятьма шістнадцятьома",
        "сімнадцятьма сімнадцятьома","вісімнадцятьма вісімнадцятьома",
        "дев'ятнадцятьма дев'ятнадцятьома","двадцятьма двадцятьома",
        "тридцятьма тридцятьома","сорока","п'ятдесятьма п'ятдесятьома",
        "шістдесятьма шістдесятьома","сімдесятьма сімдесятьома",
        "вісімдесятьма вісімдесятьома","дев'яноста"
    };
    for (unsigned j=0;j<sizeof dizaines/sizeof *dizaines;++j) {
        if (!parmi(s->m[i],dizaines[j])) continue;
        *valeur=j<7?13+j:(j-5)*10;
        if (j>=7 && limite>1)
            for (unsigned k=1;k<=9;++k)
                if (parmi(s->m[i+1],formes[k])) { *valeur+=k; return 2; }
        return 1;
    }
    return 0;
}

static bool chiffre(wchar_t c)
{
    return c>=L'0' && c<=L'9';
}

/* Séparer les propositions sans perdre les virgules décimales. Toutes
   les positions utilisées par le lecteur renvoient à la même suite de mots. */
static bool decouper_scene(Scene *s, const char *texte, size_t taille, Phrase *p)
{
    mbstate_t entree={0}, sortie={0};
    unsigned k=0;
    bool coupe=false;
    wchar_t precedent=0;
    for (size_t i=0;i<=taille;) {
        wchar_t c=L' ';
        if (i<taille) {
            size_t lu=mbrtowc(&c,texte+i,taille-i,&entree);
            if (!lu || lu>taille-i) return false;
            i+=lu;
            c=(wchar_t)towlower((wint_t)c);
        } else ++i;
        if (c==0x2019 || c==0x02bc) c=39;
        bool decimal=(c==',' || c=='.') && chiffre(precedent) &&
                     i<taille && texte[i]>='0' && texte[i]<='9';
        if (decimal) c='.';
        if (decimal || chiffre(c) || (c=='-' && k && precedent!='-') ||
            wcschr(L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя'",c)) {
            char octets[MB_LEN_MAX];
            size_t n=wcrtomb(octets,c,&sortie);
            if (n>4 || k+n>=OCTETS || s->n==MOTS) return false;
            memcpy(p->texte[s->n]+k,octets,n);
            k+=(unsigned)n;
        } else {
            if (k) {
                s->m[s->n]=p->texte[s->n];
                s->coupure[s->n++]=coupe;
                coupe=false;
                k=0;
            }
            if (wcschr(L".?!,;:\n？—–",c)) coupe=true;
            else if (!iswspace((wint_t)c)) return false;
        }
        precedent=c;
    }
    for (unsigned i=0;i<s->n;++i)
        if (parmi(s->m[i],"скільки скількох яка який яке визнач порахуй обчисли знайди")) {
            if (i) { s->q=i; return i+1<s->n; }
            /* Une question peut précéder les observations, avec une
               condition ou une seconde phrase qui fournit les données. */
            unsigned fin=1;
            while (fin<s->n && !s->coupure[fin] && strcmp(s->m[fin],"якщо")) ++fin;
            unsigned a=fin+(fin<s->n && !strcmp(s->m[fin],"якщо"));
            if (a>=s->n || fin<2) return false;
            Scene t={0};
            for (unsigned j=a;j<s->n;++j) {
                t.m[t.n]=s->m[j];
                t.coupure[t.n++]=j>a && s->coupure[j];
            }
            t.q=t.n;
            for (unsigned j=0;j<fin;++j) {
                t.m[t.n]=s->m[j];
                t.coupure[t.n++]=j==0;
            }
            *s=t;
            return true;
        }
    return false;
}

typedef struct {
    unsigned nombre, debut, nom, fin;
    char lemme[64], action[64], lieu[64], attribut[64], precision[64];
    bool instrumental, distinct;
} Lot;

typedef struct {
    Lot lots[32];
    unsigned n;
    char proprietaire[64], lieu[64], attribut[64], action[64], precision[64];
    bool relation, decor, position, collectif, global, reprise, solde;
} Inventaire;

static bool nom_objet(const char *m, char lemme[64])
{
    return nom_vesum(m,'m',lemme) || nom_vesum(m,'f',lemme) ||
           nom_vesum(m,'s',lemme) || nom_vesum(m,'i',lemme) || nom_vesum(m,'g',lemme) ||
           nom_vesum(m,'c',lemme) || (nom_vesum(m,'w',NULL) && (strcpy(lemme,m),true));
}

/* Les ordinaux distinguent les lieux, même quand le nom commun
   est omis lors de la deuxième mention. */
static bool rang(const char *m)
{
    return parmi(m,"першому першій другому другій третьому третій четвертому четвертій "
                   "п'ятому п'ятій шостому шостій сьомому сьомій восьмому восьмій "
                   "дев'ятому дев'ятій десятому десятій");
}

static bool attribut(const char *mot, char lemme[64])
{
    if (rang(mot)) {
        if (lemme) strcpy(lemme,mot);
        return true;
    }
    if (nom_vesum(mot,'j',lemme)) return true;
    if (parmi(mot,"інших інший іншому іншій інші інша інше")) {
        if (lemme) strcpy(lemme,"інший");
        return true;
    }
    /* Les adjectifs obliques ne sont pas tous indexés. Vérifier la
       présence du nominatif avant de passer au nom qui suit. */
    size_t n=strlen(mot);
    static const char *const fins[]={"ими","іми","ого","ього","ому","ій","ої","у","их","іх","ою"};
    for (unsigned i=0;i<sizeof fins/sizeof *fins;++i) {
        size_t k=strlen(fins[i]);
        if (n<=k || strcmp(mot+n-k,fins[i]) || n-k+sizeof "ий">64) continue;
        char base[64];
        memcpy(base,mot,n-k);
        strcpy(base+n-k,"ий");
        if (nom_vesum(base,'j',lemme)) return true;
        strcpy(base+n-k,"ій");
        if (nom_vesum(base,'j',lemme)) return true;
    }
    return false;
}

bool descriptif(const char *mot)
{
    return attribut(mot,NULL);
}

static bool placer(char lieu[64], const char *nom)
{
    if (*lieu) return !strcmp(nom,lieu);
    strcpy(lieu,nom);
    return true;
}

static bool relier(const char *m, Inventaire *r)
{
    char v[64];
    if (!nom_vesum(m,'j',v) && !nom_vesum(m,'v',v) && !nom_vesum(m,'t',v))
        return false;
    /* Une relation entre un support et son contenu exclut le support
       du décompte. Un instrument d'une autre action ne devient pas un objet fixé. */
    if (parmi(v,"прикрашений прикрасити прикрашати оздоблений оздобити оздоблювати "
                "декорований декорувати увінчаний увінчати оздоблювати обвішаний обвішати "
                "обкладений обкласти всипаний засипаний вкритий укритий вкрити заповнений "
                "наповнений наповнити обладнаний обладнати накрити накритий")) {
        r->decor=r->relation=true;
        return true;
    }
    if (parmi(v,"лежати стояти висіти рости бути містити перебувати знаходитися зберігатися "
                "розмістити розміщений розташований повісити підвісити причепити прикріпити "
                "прикріплений покласти поставити наліпити наклеїти намалювати посадити "
                "розкласти виставити зобразити бачити залишити розвісити")) {
        r->relation=true;
        return true;
    }
    return false;
}

/* Le groupe nominal d'un lieu peut inclure un adjectif ou un propriétaire.
   Un nom de lieu commun à plusieurs lemmes reste sous sa forme littérale. */
static unsigned lieu(const Scene *s, unsigned i, unsigned fin, char nom[64])
{
    unsigned j=i+1;
    while (j+1<fin && !s->coupure[j+1] &&
           (parmi(s->m[j],"одному одній цьому цій цих іншому іншій обох") ||
            (descriptif(s->m[j]) && (!nom_vesum(s->m[j],'l',NULL) ||
             nom_vesum(s->m[j+1],'l',NULL))))) ++j;
    if (j>=fin) return 0;
    const char *m=s->m[j];
    if (parmi(m,"ній ньому нім них неї нього")) return j;
    if (parmi(s->m[i],"до біля")) return nom_vesum(m,'g',nom)?j:0;
    return nom_vesum(m,'l',nom) || nom_vesum(m,'r',nom) || nom_vesum(m,'u',nom) ||
           nom_vesum(m,'z',nom) ? j:0;
}

static bool proprietaire(const Scene *s, unsigned i, char nom[64])
{
    char personne[64];
    if (i>=s->n || !nom_vesum(s->m[i],'p',personne)) return false;
    return placer(nom,personne);
}

static bool generique(const char *m)
{
    return parmi(m,"об'єктів предметів речей елементів одиниць об'єкти предмети речі");
}

/* La question fixe une grandeur et éventuellement un filtre spatial.
   Les nombres d'une proposition de réponse sont séparés des observations. */
static bool cible_scene(const Scene *s, Inventaire *r, Bilan *b)
{
    for (unsigned i=s->q+1;i<s->n;++i) {
        const char *m=s->m[i];
        unsigned v;
        unsigned lus=nombre_scene(s,i,&v);
        if (lus) {
            char autre[64];
            if (b->confirmation || !s->coupure[i] || !*b->objet) return false;
            if (i+lus!=s->n && (i+lus+1!=s->n || !nom_objet(s->m[i+lus],autre) ||
                strcmp(b->objet,autre))) return false;
            b->confirmation=true;
            b->proposition=v;
            break;
        }
        if (parmi(m,"на в у біля до")) {
            if (proprietaire(s,i+1,r->proprietaire)) { ++i; continue; }
            unsigned j=i+1;
            if (parmi(mot_scene(s,j),"цих обох цьому цій")) ++j;
            if (nombre_scene(s,j,&v) || parmi(mot_scene(s,j),"групі зграї гурті ансамблі")) {
                r->collectif=true;
                if (nombre_scene(s,j,&v)) ++j;
                if (j>=s->n) return false;
                i=j;
                continue;
            }
            char filtre[64]={0};
            j=lieu(s,i,s->n,filtre);
            if (!j || (*filtre && !placer(r->lieu,filtre))) return false;
            if (j>i+1 && !parmi(s->m[j-1],"цій цьому цих обох одному одній"))
                attribut(s->m[j-1],r->precision);
            if (parmi(s->m[i+1],"цій цьому цих")) r->reprise=true;
            i=j;
            continue;
        }
        if (parmi(m,"бере беруть") && !strcmp(mot_scene(s,i+1),"участь")) {
            r->collectif=true;
            ++i;
            continue;
        }
        if (generique(m) || (r->decor && parmi(m,"прикрас оздоб оздоблень декорацій"))) {
            r->global=true;
            continue;
        }
        if (parmi(m,"усього всього разом загалом сумарно всіх усіх там тут тоді тепер "
                    "живе живуть мешкає мешкають є було були знаходиться знаходяться "
                    "стоїть стоять лежить лежать висить висять розміщено розташовано "
                    "можна побачити нарахувати налічується налічують має мають стало буде "
                    "працює працюють тренується тренуються описано згадано перелічено названо")) continue;
        if (parmi(m,"залишилося залишилось лишилось лишилося")) {
            r->solde=true;
            continue;
        }
        if (parmi(m,"ще більше менше не чи або з них разів різних")) return false;
        if (proprietaire(s,i,r->proprietaire)) continue;
        char action[64];
        if ((nom_vesum(m,'v',action) || nom_vesum(m,'t',action) || nom_vesum(m,'h',action)) &&
            !nom_vesum(m,'m',NULL) && !descriptif(m)) {
            if (!placer(r->action,action)) return false;
            continue;
        }
        if (!*b->objet && !r->global) {
            if (i+1<s->n && !nom_vesum(m,'m',NULL) && attribut(m,r->attribut)) continue;
            if (nom_objet(m,b->objet)) continue;
        }
        return false;
    }
    if (r->global && *b->objet) return false;
    if (r->global) strcpy(b->objet,"предмет");
    return *b->objet!=0;
}

static bool separateur(const char *m)
{
    return parmi(m,"і й та а або але");
}

static bool lire_lot(const Scene *s, Inventaire *r, unsigned *position)
{
    unsigned i=*position, nombre;
    unsigned lus=nombre_scene(s,i,&nombre);
    bool autre=parmi(s->m[i],"інший інша інше другий друга друге третій третя третє");
    if (autre && r->n) { lus=1; nombre=1; }
    if (!lus || r->n==32 || i+lus>=s->q || s->coupure[i+lus]) return false;
    Lot *x=r->lots+r->n;
    x->nombre=nombre;
    x->debut=i;
    x->distinct=autre || parmi(mot_scene(s,i-1),"інші ще решта інших");
    unsigned j=i+lus;
    if (r->n && parmi(s->m[j],"ще також") && j+1<s->q && nom_vesum(s->m[j+1],'v',NULL)) ++j;
    while (j+1<s->q && !s->coupure[j+1]) {
        if (parmi(s->m[j],"інших інші")) x->distinct=true;
        else {
            char suivant[64];
            if ((separateur(s->m[j+1]) && nom_vesum(s->m[j],'m',NULL)) ||
                (!nom_objet(s->m[j+1],suivant) && !separateur(s->m[j+1]) &&
                 !descriptif(s->m[j+1])) || !attribut(s->m[j],x->attribut)) break;
        }
        ++j;
    }
    if (separateur(s->m[j]) && *x->attribut) {
        /* Le nom peut suivre les deux adjectifs coordonnés. */
        x->nom=j-1;
    } else {
        x->nom=j;
        x->instrumental=nom_vesum(s->m[j],'i',x->lemme);
        if (r->decor && !x->instrumental && nom_vesum(s->m[j],'w',NULL)) {
            x->instrumental=true;
            strcpy(x->lemme,s->m[j]);
        }
        if (!x->instrumental && !(nombre==1 && nom_vesum(s->m[j],'s',x->lemme))
            && !nom_objet(s->m[j],x->lemme)) {
            if (!r->n || (!nom_vesum(s->m[j],'v',NULL) && !nom_vesum(s->m[j],'h',NULL))) return false;
            strcpy(x->lemme,r->lots[r->n-1].lemme);
            x->nom=j-1;
        }
    }
    if (r->n && !*r->lots[r->n-1].lemme) strcpy(r->lots[r->n-1].lemme,x->lemme);
    ++r->n;
    *position=x->nom;
    return true;
}

static bool recenser(const Scene *s, Inventaire *r)
{
    char actif[64]={0}, precision[64]={0};
    unsigned debut=0;
    for (unsigned i=0;i<s->q;++i) {
        const char *m=s->m[i];
        if (s->coupure[i]) debut=i;
        if (parmi(m,"частина частини частину відсотків відсоток половина третина щодня щотижня "
                    "решти решту крім кількох для")) return false;
        if (parmi(m,"зі з із серед") && !strcmp(mot_scene(s,i+1),"них")) return false;
        if (parmi(m,"разом") && i+1<s->q && r->proprietaire[0]) return false;
        if (!strcmp(m,"решта")) {
            unsigned reste;
            if (!nombre_scene(s,i+1,&reste)) return false;
        }
        /* Les reprises explicites ne créent aucun lot supplémentaire. */
        if (r->n==1 && parmi(m,"потім згодом") &&
            parmi(mot_scene(s,i+1),"той та те") && parmi(mot_scene(s,i+2),"самий сама саме")) continue;
        if (r->n==1 && parmi(m,"той та те") && parmi(mot_scene(s,i+1),"самий сама саме")) {
            char l[64];
            if (i+2>=s->q || !nom_vesum(s->m[i+2],'q',l) || strcmp(l,r->lots[0].lemme)) return false;
            i+=2;
            if (i+1<s->q && parmi(s->m[i+1],"потім згодом")) ++i;
            continue;
        }
        /* Une arrivée explicitement nouvelle peut suivre un état
           antérieur. Un simple passage du temps ne crée aucun groupe. */
        if (parmi(m,"згодом потім") && i+3<s->q && !strcmp(s->m[i+2],"ще")) {
            char v[64];
            if (nom_vesum(s->m[i+1],'v',v) && parmi(v,"прийти прибути приєднатися з'явитися")) continue;
        }
        if (parmi(m,"не ні немає кожен кожна кожне кожному кожній рази раз разів "
                    "згодом потім раніше пізніше після спершу спочатку вчора сьогодні "
                    "самий сама саме самі той ці через або приблизно близько кілька декілька "
                    "більше менше дехто одночасно обох")) return false;
        if (!strcmp(m,"по") && i+1<s->q && (nom_vesum(s->m[i+1],'m',NULL) ||
            strspn(s->m[i+1],"0123456789"))) return false;
        if (parmi(m,"на у в до біля")) {
            if (proprietaire(s,i+1,r->proprietaire)) { ++i; continue; }
            if (!strcmp(mot_scene(s,i+1),"обох")) return false;
            char nom[64]={0};
            if (actif[0] && rang(mot_scene(s,i+1)) &&
                i+2<s->q && !nom_vesum(s->m[i+2],'l',NULL)) {
                strcpy(precision,s->m[++i]);
                continue;
            }
            unsigned j=lieu(s,i,s->q,nom);
            if (!j) continue;
            if (*nom && !(actif[0] && !strcmp(m,"біля"))) {
                char qualite[64]={0};
                if (j>i+1) attribut(s->m[j-1],qualite);
                if (r->n && r->lots[r->n-1].debut>=debut && !separateur(mot_scene(s,i-1))) {
                    if (!*actif) {
                        strcpy(r->lots[r->n-1].lieu,nom);
                        strcpy(r->lots[r->n-1].precision,qualite);
                    }
                } else {
                    strcpy(actif,nom);
                    strcpy(precision,qualite);
                }
                r->position=true;
            }
            i=j;
            if (i+1<s->q && !s->coupure[i+1] && nom_vesum(s->m[i+1],'p',NULL)) {
                if (!proprietaire(s,i+1,r->proprietaire)) return false;
                ++i;
            }
            continue;
        }
        if (parmi(m,"висить висять висіло висіла висів висіли")) r->relation=true;
        relier(m,r);
        unsigned nombre;
        if (!nombre_scene(s,i,&nombre) &&
            !parmi(m,"інший інша інше другий друга друге третій третя третє")) {
            /* Un sujet animé au singulier peut ne pas avoir de numéral. */
            char l[64];
            bool situe=*actif || *r->proprietaire;
            if (r->n || i+1>=s->q || (i && !situe && !descriptif(s->m[i-1])) ||
                !nom_vesum(m,'q',l) || !nom_vesum(l,'a',NULL) ||
                !nom_vesum(s->m[i+1],'e',NULL)) continue;
            Lot *x=&r->lots[r->n++];
            x->debut=x->nom=i;
            x->nombre=1;
            strcpy(x->lemme,l);
            if (i && !situe) attribut(s->m[i-1],x->attribut);
        } else if (!lire_lot(s,r,&i)) return false;
        strcpy(r->lots[r->n-1].lieu,actif);
        strcpy(r->lots[r->n-1].precision,precision);
    }
    if (!r->n || !*r->lots[r->n-1].lemme) return false;
    for (unsigned i=0;i<r->n;++i) {
        Lot *x=&r->lots[i];
        x->fin=i+1<r->n?r->lots[i+1].debut:s->q;
        for (unsigned j=x->nom+1;j<x->fin && !s->coupure[j];++j)
            if (nom_vesum(s->m[j],'v',x->action) || nom_vesum(s->m[j],'h',x->action))
                break;
        if (!*x->action && x->debut && !s->coupure[x->debut]) {
            unsigned k=x->debut;
            while (k && !s->coupure[k] && parmi(s->m[k-1],"ще також лише")) --k;
            if (k && !s->coupure[k] && !nom_vesum(s->m[k-1],'v',x->action) &&
                !nom_vesum(s->m[k-1],'h',x->action)) nom_vesum(s->m[k-1],'t',x->action);
        }
    }
    return true;
}

/* Inclusions lexicales explicites pour les inventaires. Une ressemblance
   orthographique ou un nom animé ne suffisent pas à établir une inclusion. */
static const char *sous_classes(const char *classe)
{
    static const struct { const char *classe, *membres; } categories[]={
        {"дитина","дівчина дівча дівчинка хлопець хлопчик малюк школяр школярка учень учениця"},
        {"людина","дитина дорослий учень учениця студент студентка вихователь вихователька вчитель вчителька працівник працівниця"},
        {"тварина","вівця коза кінь корова порося собака кіт кішка цуценя кошеня кролик качка гуска курка кури"},
        {"цукерка","карамелька іриска льодяник"},
        {"птах","горобець голуб ворона синиця ластівка качка гуска курка півень лелека"},
        {"фрукт","лимон апельсин банан яблуко груша мандарин абрикос персик слива ананас грейпфрут нектарин"},
        {"овоч","огірок помідор буряк морквина кабачок баклажан"},
        {"квітка","троянда тюльпан ромашка гвоздика нарцис мак волошка квітка"},
        {"дерево","дуб сосна ялина береза клен яблуня тополя"},
        {"меблі","стіл стілець крісло диван шафа ліжко"}
    };
    if (!strcmp(classe,"квіти")) classe="квітка";
    for (unsigned i=0;i<sizeof categories/sizeof *categories;++i)
        if (!strcmp(classe,categories[i].classe)) return categories[i].membres;
    return NULL;
}

bool meme_classe(const char *lemme, const char *classe)
{
    if (!strcmp(lemme,classe)) return true;
    const char *liste=sous_classes(classe);
    return liste && parmi(lemme,liste);
}

/* Une comparaison désigne les deux termes par leur nom ou par leur
   repère. Deux nombres sans cette correspondance ne suffisent pas. */
static int ecart(const Scene *s, Bilan *b)
{
    if (!s->q || strcmp(s->m[s->q-1],"на") || !s->coupure[s->q-1]) return 2;
    unsigned op=s->q+1;
    while (op<s->n && !parmi(s->m[op],"більше менше")) ++op;
    if (op+2>=s->n || strcmp(s->m[op+1],"ніж")) return 2;
    Scene avant=*s;
    --avant.q;
    Inventaire r={0};
    if (!recenser(&avant,&r) || r.n!=2) return 2;
    Lot *x=r.lots, *y=x+1;
    unsigned i=0;
    char a[64],c[64];
    if (op==s->q+2 && op+3==s->n && nom_objet(s->m[s->q+1],a) && nom_objet(s->m[op+2],c)) {
        if (!strcmp(a,c)) return 2;
        if (!strcmp(a,y->lemme) && !strcmp(c,x->lemme)) i=1;
        else if (strcmp(a,x->lemme) || strcmp(c,y->lemme)) return 2;
        b->nature=GROUPES_CITES;
        strcpy(b->objet,a);
    } else {
        /* Comparer deux mesures de même unité et de même substance. */
        const char *u=s->m[s->q+1];
        if (!parmi(u,"мл мілілітрів л літрів") || op!=s->q+6 || op+4!=s->n ||
            !parmi(s->m[op-3],"у в") || !parmi(s->m[op+2],"у в") ||
            !*x->precision || !*y->precision || strcmp(x->lieu,y->lieu) ||
            strcmp(s->m[x->nom],u) || strcmp(s->m[y->nom],u) ||
            strcmp(s->m[x->nom+1],s->m[s->q+2]) ||
            !nom_vesum(s->m[op-1],'l',a) || strcmp(a,x->lieu) ||
            !attribut(s->m[op-2],a) || !attribut(s->m[op+3],c) ||
            !strcmp(a,c)) return 2;
        if (!strcmp(a,y->precision) && !strcmp(c,x->precision)) i=1;
        else if (strcmp(a,x->precision) || strcmp(c,y->precision)) return 2;
        b->nature=CONTENU_MESURE;
        b->variation=true;
        strcpy(b->unite,parmi(u,"літрів л")?"л":"мл");
        strcpy(b->objet,s->m[s->q+2]);
        strcpy(b->support,x->lieu);
    }
    if (!strcmp(s->m[op],"менше")) i=1-i;
    b->diviseur=!strcmp(b->unite,"л")?1000:1;
    b->n=2;
    b->retrait[1]=true;
    for (unsigned j=0;j<2;++j) {
        const Lot *lot=r.lots+(i^j);
        if (lot->nombre>UINT_MAX/b->diviseur) return 3;
        b->termes[j]=lot->nombre*b->diviseur;
        strcpy(b->libelles[j],lot->lemme);
    }
    return 0;
}

/* La propriété peut désigner un sous-groupe par son adjectif ou par
   un lieu. Deux lieux différents ne forment une partition que si la
   seconde proposition nomme explicitement le reste. */
static bool groupe_restant(const Scene *s, unsigned i, const Inventaire *r)
{
    if (!*r->precision || !*r->lieu) return false;
    char lieu1[64], qualite[64];
    while (i<s->q && !parmi(s->m[i],"в у на")) ++i;
    if (i+2>=s->q || !attribut(s->m[i+1],qualite) ||
        !nom_vesum(s->m[i+2],'l',lieu1) || strcmp(lieu1,r->lieu) ||
        !strcmp(qualite,r->precision)) return false;
    i+=3;
    if (!strcmp(mot_scene(s,i),"а")) ++i;
    if (strcmp(mot_scene(s,i),"решта")) return false;
    while (i<s->q && !parmi(s->m[i],"у в на")) ++i;
    return i+2==s->q && attribut(s->m[i+1],qualite) && !strcmp(qualite,r->precision);
}

/* Un sous-ensemble décrit une partie du premier lot. Sa taille ne
   s'ajoute jamais au total. Le reste doit être nommé explicitement. */
static int partie(const Scene *s, unsigned i, Inventaire *r, Bilan *b)
{
    if (r->n!=1 || !cible_scene(s,r,b) || *r->action || b->confirmation) return 2;
    const Lot *tout=r->lots;

    unsigned n;
    unsigned k=nombre_scene(s,i,&n);
    if (!k || i+k>=s->q || n>tout->nombre) return 3;
    char qualite[64]={0}, sous[64]={0}, reste[64]={0};
    i+=k;
    if (groupe_restant(s,i,r) && !strcmp(tout->lemme,b->objet)) {
        b->nature=GROUPES_CITES;
        b->n=2;
        b->diviseur=1;
        b->termes[0]=tout->nombre;
        b->termes[1]=n;
        b->retrait[1]=true;
        strcpy(b->libelles[0],tout->lemme);
        strcpy(b->libelles[1],tout->lemme);
        strcpy(b->support,r->precision);
        return 0;
    }
    if (*r->lieu && strcmp(r->lieu,tout->lieu)) return 2;
    if (*r->precision && strcmp(r->precision,tout->precision)) return 2;
    if (attribut(s->m[i],qualite)) ++i;
    if (i<s->q && strcmp(s->m[i],"решта")) {
        if (!nom_objet(s->m[i],sous)) return 2;
        ++i;
    }
    if (i<s->q) {
        if (i+2!=s->q || strcmp(s->m[i],"решта") || !attribut(s->m[i+1],reste)) return 2;
    }
    if (!*qualite && !*sous) return 2;
    b->diviseur=1;
    b->nature=OBJETS_PORTES;
    strcpy(b->support,tout->lieu);
    b->n=1;
    if (!strcmp(b->objet,tout->lemme)) {
        b->termes[0]=tout->nombre;
        strcpy(b->libelles[0],tout->lemme);
        if (!*r->attribut) return 0;
        if (*reste && !strcmp(r->attribut,reste) && strcmp(qualite,reste)) {
            b->n=2;
            b->retrait[1]=true;
            b->termes[1]=n;
            strcpy(b->libelles[1],qualite);
            return 0;
        }
        if (strcmp(r->attribut,qualite)) return 2;
    } else if (strcmp(b->objet,sous) || *r->attribut) return 2;
    b->termes[0]=n;
    strcpy(b->libelles[0],*qualite?qualite:sous);
    return 0;
}

/* Résoudre les reprises quantitatives dans une énumération de lieux.
   Chaque lieu a une valeur unique et une référence doit déjà être liée. */
static int reprendre(const Scene *s, Bilan *b)
{
    unsigned i=0;
    for (;i<s->q;++i) if (!strcmp(s->m[i],"стільки")) break;
    if (i==s->q || !parmi(s->m[0],"на в у") || !rang(s->m[1])) return 2;
    char support[64];
    if (!nom_vesum(s->m[2],'l',support)) return 2;
    unsigned q=s->q;
    for (unsigned j=q+1;j<s->n;++j)
        if (!strcmp(s->m[j],"скільки") && s->coupure[j]) q=j;
    char lieu_final[64];
    unsigned fin=q+2;
    if (parmi(mot_scene(s,fin),"було є стояло лежало висіло")) ++fin;
    if (fin+3!=s->n || !nom_objet(s->m[q+1],b->objet) ||
        !parmi(s->m[fin],"на в у") || !parmi(s->m[fin+1],"всіх усіх") ||
        !nom_vesum(s->m[fin+2],'r',lieu_final) || strcmp(lieu_final,support)) return 2;
    b->diviseur=1;
    b->nature=OBJETS_PORTES;
    strcpy(b->support,support);
    for (i=0;i<q;) {
        if (separateur(s->m[i])) ++i;
        if (b->n==32 || !parmi(mot_scene(s,i),"на у в") || !rang(mot_scene(s,i+1))) return 2;
        const char *nom=s->m[i+1];
        for (unsigned j=0;j<b->n;++j)
            if (!strcmp(nom,b->libelles[j])) return 3;
        i+=2;
        if (!strcmp(mot_scene(s,i),s->m[2])) ++i;
        if (parmi(mot_scene(s,i),"було лежало стояло висіло є")) ++i;
        unsigned n,k=nombre_scene(s,i,&n);
        if (k) {
            i+=k;
            char objet[64];
            if (i<q && !s->coupure[i] && nom_objet(s->m[i],objet) && !strcmp(objet,b->objet)) ++i;
            else if (!b->n) return 2;
        } else {
            if (i+4>=q || strcmp(s->m[i],"стільки") || !parmi(s->m[i+1],"ж само") ||
                !parmi(s->m[i+2],"скільки як") || !parmi(s->m[i+3],"у в на")) return 2;
            unsigned j=0;
            while (j<b->n && strcmp(s->m[i+4],b->libelles[j])) ++j;
            if (j==b->n) return 3;
            n=b->termes[j];
            i+=5;
        }
        strcpy(b->libelles[b->n],nom);
        b->termes[b->n++]=n;
    }
    return 0;
}

/* Une énumération peut nommer des objets sans en préciser le nombre.
   Un total global doit alors rester ouvert, y compris si un autre lot
   dispose d'une quantité explicite. */
static bool lot_incomplet(const Scene *s, const Inventaire *r)
{
    bool relation=false;
    Inventaire lien={0};
    for (unsigned i=0;i<s->q;++i) {
        bool connu=false;
        for (unsigned j=0;j<r->n;++j)
            if (i>=r->lots[j].debut && i<=r->lots[j].nom) connu=true;
        if (connu) continue;
        const char *m=s->m[i];
        if (s->coupure[i]) relation=false;
        if (relier(m,&lien) || parmi(m,"висить висять висіло висіла висів висіли")) { relation=true; continue; }
        if (!relation && !(i && separateur(s->m[i-1]))) continue;
        if (i && parmi(s->m[i-1],"в у до на біля")) continue;
        if ((r->decor && (nom_vesum(m,'i',NULL) || nom_vesum(m,'w',NULL))) ||
            (!descriptif(m) && nom_vesum(m,'f',NULL))) return true;
    }
    return false;
}

static int decrire(const Scene *s, Bilan *b)
{
    Inventaire r={0};
    for (unsigned i=1;i+2<s->q;++i)
        if (parmi(s->m[i],"зі з із серед") && !strcmp(s->m[i+1],"них")) {
            Scene debut=*s;
            debut.q=i;
            return recenser(&debut,&r)?partie(s,i+2,&r,b):2;
        }
    for (unsigned i=1;i+2<s->q;++i) {
        if (strcmp(s->m[i],"крім") || !parmi(s->m[i-1],"всі усі")) continue;
        Scene debut=*s;
        debut.q=i;
        unsigned n,k=nombre_scene(s,i+1,&n);
        char l[64];
        if (!k || i+k+2!=s->q || !nom_objet(s->m[i+k+1],l) ||
            !recenser(&debut,&r) || r.n!=1 || strcmp(r.lots[0].lemme,l) ||
            !cible_scene(s,&r,b) || strcmp(b->objet,l) || !*r.action) return 2;
        bool action=false,repere=!*r.lieu;
        for (unsigned j=r.lots[0].nom+1;j<i;++j) {
            char v[64]={0};
            if (nom_vesum(s->m[j],'v',v) && !strcmp(v,r.action)) action=true;
            if (parmi(s->m[j],"у в на") && lieu(s,j,i,v) && !strcmp(v,r.lieu)) repere=true;
        }
        if (!action || !repere) return 2;
        b->nature=GROUPES_CITES;
        b->n=2;
        b->diviseur=1;
        b->termes[0]=r.lots[0].nombre;
        b->termes[1]=n;
        b->retrait[1]=true;
        strcpy(b->libelles[0],l);
        strcpy(b->libelles[1],l);
        strcpy(b->support,r.lieu);
        return 0;
    }
    if (!recenser(s,&r)) return 2;
    if (r.decor) {
        char support[64]={0};
        for (unsigned i=0;i<r.lots[0].debut;++i) {
            char nom[64];
            if (!nom_vesum(s->m[i],'n',NULL) && !nom_vesum(s->m[i],'a',NULL) &&
                !nom_vesum(s->m[i],'j',NULL) && !nom_vesum(s->m[i],'v',NULL) &&
                (nom_vesum(s->m[i],'q',nom) || nom_vesum(s->m[i],'z',nom)))
                strcpy(support,nom);
        }
        for (unsigned i=0;i<r.n;++i)
            if (!*r.lots[i].lieu) strcpy(r.lots[i].lieu,support);
    }
    char personne[64];
    strcpy(personne,r.proprietaire);
    if (!cible_scene(s,&r,b)) return 2;
    if (*r.proprietaire && strcmp(personne,r.proprietaire)) return 2;
    if (r.collectif) *r.lieu=0;
    /* Référence au support nommé dans la question initiale. */
    if (*r.lieu && ((r.decor && parmi(s->m[0],"його її їх")) ||
        (parmi(s->m[0],"до на в у") && parmi(s->m[1],"нього неї ньому ній них")))) {
        r.position=true;
        for (unsigned i=0;i<r.n;++i)
            if (!*r.lots[i].lieu) {
                strcpy(r.lots[i].lieu,r.lieu);
                strcpy(r.lots[i].precision,r.precision);
            }
    }
    if (r.reprise && !r.relation && r.n==1) return 2;
    if (r.solde && r.n==1) return 2;
    const char *classe=sous_classes(b->objet);
    bool porte=r.decor || (r.position && (r.global || (*r.lieu && !nom_vesum(b->objet,'a',NULL))));
    if (r.global && !porte) return 2;
    if (r.global && lot_incomplet(s,&r)) return 3;
    b->diviseur=1;
    b->nature=porte?OBJETS_PORTES:GROUPES_CITES;
    strcpy(b->support,*r.proprietaire?r.proprietaire:r.lieu);
    for (unsigned i=0;i<r.n;++i) {
        const Lot *x=&r.lots[i];
        bool transfert=r.solde && i && *r.lieu && *x->lieu && strcmp(r.lieu,x->lieu) &&
            parmi(x->action,"повернутися перейти перенести привезти винести забрати перевезти вивести перемістити");
        if (*r.lieu && *x->lieu && strcmp(r.lieu,x->lieu) && !transfert) continue;
        if (*r.precision && strcmp(r.precision,x->precision)) {
            if (!*x->precision) return 2;
            continue;
        }
        if (!r.global && strcmp(b->objet,x->lemme) &&
            !(x->instrumental && instrumental_possible(x->lemme,b->objet))) {
            if (!classe) continue;
            if (!parmi(x->lemme,classe)) return 2;
        }
        if (*r.attribut && strcmp(r.attribut,x->attribut)) {
            if (!*x->attribut) return 2;
            continue;
        }
        if (*r.action && strcmp(r.action,x->action)) {
            if (!i || *x->action || strcmp(r.action,r.lots[i-1].action)) continue;
        }
        if (transfert) {
            bool origine=false;
            for (unsigned j=0;j<i;++j)
                if (!strcmp(r.lots[j].lemme,x->lemme) && !strcmp(r.lots[j].lieu,r.lieu) &&
                    r.lots[j].nombre>=x->nombre) origine=true;
            if (!origine) return 3;
            b->retrait[b->n]=true;
        } else if (porte) {
            if (parmi(x->action,"взяти забрати зняти прибрати віддати продати витратити з'їсти винести")) {
                if (!b->n) return 3;
                b->retrait[b->n]=true;
            }
            if (!*x->lieu || !strcmp(x->lemme,x->lieu)) return 2;
            if (r.decor && !x->instrumental && !r.position) return 2;
            if (!r.decor && !r.relation && !*r.lieu) return 2;
        } else {
            bool coordonne=i && separateur(mot_scene(s,x->debut-1)) && *r.lots[i-1].action;
            if (x->instrumental || (!*x->action && !x->distinct && !coordonne) ||
                parmi(x->action,"бути мати додати забрати подарувати продати купити віддати отримати")) return 2;
            for (unsigned j=0;j<i;++j)
                if (!strcmp(x->lemme,r.lots[j].lemme) && !strcmp(x->action,r.lots[j].action) &&
                    !x->distinct && !(*x->precision && *r.lots[j].precision &&
                    strcmp(x->precision,r.lots[j].precision) && !strcmp(x->lieu,r.lots[j].lieu))) return 2;
        }
        const char *action="";
        for (unsigned j=x->nom+1;*x->action && j<x->fin && !s->coupure[j];++j) {
            char v[64];
            if (nom_vesum(s->m[j],'v',v) || nom_vesum(s->m[j],'h',v)) { action=s->m[j]; break; }
        }
        snprintf(b->libelles[b->n],sizeof b->libelles[0],"%.63s%s%.63s",x->lemme,*action?" · ":"",action);
        b->termes[b->n++]=x->nombre;
    }
    if (!b->n) return 2;
    if (r.solde) {
        bool change=false;
        for (unsigned i=0;i<b->n;++i) change|=b->retrait[i];
        if (!change) return 2;
    }
    if (!porte && b->n<2 && !*r.action) {
        if (r.n!=1 || !nom_vesum(b->objet,'a',NULL)) return 2;
        unsigned verbes=0;
        for (unsigned j=r.lots[0].nom+1;j<s->q;++j)
            if (nom_vesum(s->m[j],'v',NULL) || nom_vesum(s->m[j],'h',NULL)) ++verbes;
        if (verbes<2) return 2;
    }
    return 0;
}

static unsigned pgcd(unsigned a, unsigned b)
{
    while (b) { unsigned reste=a%b; a=b; b=reste; }
    return a;
}

/* Le calcul porte sur les quantités relevées. La réponse suggérée n'est
   vérifiée qu'après le calcul et ne modifie aucun terme. */
static int compiler_scene(const Bilan *b, Ligne *f, FILE *sortie)
{
    unsigned total=0;
    bool liquide=b->nature==CONTENU_MESURE;
    unsigned parts=b->parts?b->parts:1;
    if (!b->n || !b->diviseur || parts>UINT_MAX/b->diviseur) return 3;
    unsigned echelle=b->diviseur*parts;
    for (unsigned i=0;i<b->n;++i) {
        unsigned facteur=b->facteur[i]?b->facteur[i]:1;
        if (b->termes[i]>UINT_MAX/facteur) return 3;
        unsigned x=b->termes[i]*facteur;
        if (b->retrait[i]?x>total:x>UINT_MAX-total) return 3;
        total=b->retrait[i]?total-x:total+x;
        if (b->capacite && total>b->capacite) return 3;
    }
    if (!liquide && total%parts) return 3;
    unsigned stock=total;
    if (b->espace_libre) total=b->capacite-stock;
    unsigned d=pgcd(total,echelle);
    char valeur[48];
    if (echelle==d) snprintf(valeur,sizeof valeur,"%u",total/d);
    else snprintf(valeur,sizeof valeur,"%u/%u",total/d,echelle/d);
    snprintf(f->texte,sizeof f->texte,"?scene %u %s %u %u %u %u",b->nature,valeur,
             b->diviseur,b->capacite,b->confirmation,b->proposition);
    if (!sortie) return 0;
    fprintf(sortie,"-- Author : Dmytro Shytyi , date 21:12:2026\nimport Std\n\n"
            "namespace Scene\n\n-- Objet %s\n-- Repère %s\n-- Résultat %s\n",
            b->objet,*b->support?b->support:"?",valeur);
    if (b->apports) fputs("-- Somme des apports, indépendamment du stock initial.\n",sortie);
    if (b->vide_suppose) fputs("-- Hypothèse de lecture. Le récipient est vide au départ.\n",sortie);
    if (b->variation) fputs("-- Différence entre le volume initial et le volume final.\n",sortie);
    if (b->parts) fprintf(sortie,"def parts : Nat := %u\n",parts);
    bool suivi=liquide || b->parts;
    for (unsigned i=0;i<b->n;++i) {
        suivi|=b->retrait[i] || b->facteur[i];
        if (!liquide) fprintf(sortie,"-- Lot %s%u %s\n",b->retrait[i]?"-":"",b->termes[i],b->libelles[i]);
    }
    if (suivi) {
        fputs(liquide?"-- Chaque étape est mesurée en millilitres. La capacité est une borne.\n":
              "-- Une étape marquée true retire des objets.\n",sortie);
        fprintf(sortie,"def capacite : Nat := %u\n"
                "def etapes : List (Bool × Nat) := [",b->capacite);
        for (unsigned i=0;i<b->n;++i) {
            fprintf(sortie,"%s(%s, ",i?", ":"",b->retrait[i]?"true":"false");
            if (b->facteur[i]) fprintf(sortie,"%u * ",b->facteur[i]);
            fprintf(sortie,"%u)",b->termes[i]);
        }
        fprintf(sortie,"]\n\ndef avancer (etat : Option Nat) (m : Bool × Nat) : Option Nat := do\n"
                "  let avant ← etat\n"
                "  if m.1 && avant < m.2 then none else\n"
                "    let apres := if m.1 then avant - m.2 else avant + m.2\n"
                "    if capacite == 0 || apres ≤ capacite then some apres else none\n\n"
                "def stock := etapes.foldl avancer (some 0)\n"
                "theorem possible : stock = some %u := by decide +kernel\n",stock);
        if (!liquide && b->parts)
            fputs("def solution : Nat := stock.getD 0 / parts\n"
                  "theorem partage : parts > 0 ∧ parts * solution = stock.getD 0 := by decide +kernel\n",sortie);
        else if (!liquide)
            fputs("def solution : Nat := stock.getD 0\n",sortie);
        else {
            if (b->espace_libre)
                fputs("theorem borne : stock.getD 0 ≤ capacite := by decide +kernel\n"
                      "def disponible := capacite - stock.getD 0\n",sortie);
            fprintf(sortie,"-- Le résultat est exprimé en %s.\n"
                    "def solution : Rat := ((%s : Nat) : Rat) / %u%s\n",
                    b->unite,b->espace_libre?"disponible":"stock.getD 0",b->diviseur,
                    b->parts?" / (parts : Rat)":"");
            if (b->parts) fputs("theorem partsPositives : parts > 0 := by decide +kernel\n",sortie);
        }
    } else {
        fputs(b->nature==GROUPES_CITES?
            "-- Hypothèse de lecture. Les groupes énumérés sont distincts et exhaustifs.\n":
            "-- Compter les objets cités sur le support. Le support en est exclu.\n",sortie);
        fputs("def groupes : List Nat := [",sortie);
        for (unsigned i=0;i<b->n;++i) fprintf(sortie,"%s%u",i?", ":"",b->termes[i]);
        fputs("]\ndef solution : Nat := groupes.sum\n",sortie);
    }
    fprintf(sortie,"theorem resultat : solution = %s := by decide +kernel\n",valeur);
    if (b->confirmation)
        fprintf(sortie,"-- Contrôler séparément la réponse proposée.\n"
                "theorem proposition : solution %s %u := by decide +kernel\n",
                total/parts==b->proposition?"=":"≠",b->proposition);
    fputs("#eval IO.println (toString solution)\nend Scene\n",sortie);
    return ferror(sortie)?5:0;
}

/* Une quantité inconnue retirée entre deux observations empêche une
   somme directe, même si les deux autres nombres suffisent à la calculer. */
int verifier_portee(const char *texte, size_t taille, Ligne *f)
{
    if (!strstr(texte,"астину") && !strstr(texte,"ешту")) return 2;
    Phrase p={0};
    Scene s={0};
    if (!decouper_scene(&s,texte,taille,&p)) return 2;
    for (unsigned i=0;i+1<s.q;++i) {
        if (!parmi(s.m[i],"частину решту") || !parmi(s.m[i+1],"з із зі")) continue;
        if (strcmp(mot_scene(&s,i+2),"них")) continue;
        strcpy(f->texte,"?discours");
        return 0;
    }
    return 2;
}

int scene(const char *texte, size_t taille, Ligne *f, FILE *sortie)
{
    Phrase p={0};
    Scene s={0};
    Bilan b={0};
    if (!decouper_scene(&s,texte,taille,&p)) return 2;
    /* « Щоб V un objet, il faut ... » donne une norme de production.
       Cet objet ne fait pas partie du stock à compter. */
    for (unsigned i=0;i<s.q;++i) {
        if (!parmi(s.m[i],"щоб аби")) continue;
        for (unsigned j=i+1;j<s.q;++j)
            if (parmi(s.m[j],"потрібно треба необхідно")) return 2;
    }
    /* Une reprise explicite interdit de cumuler les mêmes individus,
       même si un autre lecteur reconnaît ensuite une addition. */
    for (unsigned i=1;i<s.q;++i)
        if (parmi(s.m[i],"самі самих") && parmi(s.m[i-1],"ті тих")) {
            unsigned nombre;
            if (nombre_scene(&s,i+1,&nombre)) return 3;
        }
    int code=ecart(&s,&b);
    if (code==2) code=contenu(&s,&b);
    if (code==2) code=reprendre(&s,&b);
    if (code==2) {
        b=(Bilan){0};
        code=decrire(&s,&b);
    }
    if (code==2) code=distribution(&s,&b);
    return code?code:compiler_scene(&b,f,sortie);
}

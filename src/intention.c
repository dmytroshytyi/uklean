/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "formule.h"
#include "ipv4.inc"
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

/* Une seule consigne. Les tirets internes restent distincts des espaces
   pour ne pas confondre une version négative avec le nombre quatre. */
static bool preparer(const char *texte, size_t taille, wchar_t ligne[LONGUEUR], bool *question)
{
    mbstate_t etat={0};
    size_t n=0;
    bool espace=false, fin=false;
    while (taille) {
        wchar_t c;
        size_t lu=mbrtowc(&c,texte,taille,&etat);
        if (!lu || lu>taille) return false;
        texte+=lu;
        taille-=lu;
        if (iswspace(c) || c==0xa0 || c==0x202f) {
            espace=true;
            continue;
        }
        if (wcschr(L".!?",c)) {
            if (c=='?') *question=true;
            fin=true;
            continue;
        }
        if (fin || n+3>=LONGUEUR) return false;
        if (c=='=') {
            if (n) ligne[n++]=' ';
            ligne[n++]='=';
            espace=true;
            continue;
        }
        if (wcschr(L",:—",c)) {
            espace=true;
            continue;
        }
        if (c==0x2010 || c==0x2011 || c==0x2013) c='-';
        if (espace && n) ligne[n++]=' ';
        ligne[n++]=(wchar_t)towlower(c);
        espace=false;
    }
    ligne[n]=0;
    return n!=0;
}

/* Essayer chaque variante sur des mots entiers, sans déplacer le curseur
   en cas d'échec. Les variantes les plus longues viennent en premier. */
static bool lire_groupe(const wchar_t **p, const wchar_t *variantes)
{
    while (*variantes) {
        size_t n=wcscspn(variantes,L"|");
        if (!wcsncmp(*p,variantes,n) && (!(*p)[n] || (*p)[n]==' ')) {
            *p+=n;
            if (**p==' ') ++*p;
            return true;
        }
        variantes+=n+(variantes[n]!=0);
    }
    return false;
}

static bool protocole(const wchar_t **p)
{
    const wchar_t *ordinal=L"четвертої версії|четверта версія|4-ї версії|4-ої версії|4-та версія|4 версії";
    bool avant=lire_groupe(p,ordinal);
    bool nom=lire_groupe(p,L"протоколу|протокол|протокола");
    if (lire_groupe(p,L"ipv4|«ipv4»|\"ipv4\"|ipv-4|ip-v4|ip v4|ip v 4|ipv 4|ip4|ip-4"))
        return !avant;
    if (lire_groupe(p,L"ip-версії|ip-версія"))
        return !avant && lire_groupe(p,L"4|чотири");
    if (!lire_groupe(p,L"інтернет протоколу|інтернет протокол|інтернет-протоколу|інтернет-протокол|"
                       L"інтернетпротоколу|інтернетпротокол|internet protocol|ip-протоколу|ip-протокол|ip")
        && !(nom && lire_groupe(p,L"інтернету|інтернет"))) return false;
    if (avant || lire_groupe(p,ordinal)) return true;
    if (lire_groupe(p,L"версії|версія|version"))
        return lire_groupe(p,L"4|чотири|four|№4|№ 4");
    return lire_groupe(p,L"4|v4|ipv4");
}

static bool modele(const wchar_t **p, bool question)
{
    lire_groupe(p,L"будь ласка|прошу");
    if (lire_groupe(p,L"змоделюй|змоделюйте|змоделювати|формалізуй|формалізуйте|формалізувати")) {
        lire_groupe(p,L"математично");
        return true;
    }
    bool besoin=lire_groupe(p,L"мені потрібна|нам потрібна|потрібна");
    bool demande=false;
    if (!besoin) {
        bool prefixe=lire_groupe(p,L"чи можете ви|чи можеш ти|чи можете|чи можеш|можете|можеш|"
                                  L"потрібно|треба|необхідно|допоможіть|допоможи");
        demande=lire_groupe(p,L"побудуй|побудуйте|побудувати|створи|створіть|створити|"
                               L"збудуй|збудуйте|збудувати|сформуй|сформуйте|сформувати|"
                               L"склади|складіть|скласти|розроби|розробіть|розробити|"
                               L"згенеруй|згенеруйте|згенерувати|наведи|наведіть|покажи|покажіть");
        if (prefixe && !demande) return false;
    }
    if (demande) lire_groupe(p,L"будь ласка|мені|нам");
    /* Une question nominale seule ne commande pas de construction. */
    if (!demande && !besoin && question) return false;
    lire_groupe(p,L"математичну|математична|формальну|формальна");
    return lire_groupe(p,L"модель");
}

typedef struct {
    unsigned ttl, mtu;
} ScenarioIP;

static bool parametre(const wchar_t **suite, unsigned min, unsigned max, unsigned *n)
{
    const wchar_t *p=*suite;
    lire_groupe(&p,L"=|дорівнює");
    if (*p<L'1' || *p>L'9') return false;
    unsigned valeur=0;
    while (*p>=L'0' && *p<=L'9') {
        valeur=valeur*10+(unsigned)(*p++-L'0');
        if (valeur>max) return false;
    }
    if (valeur<min || (*p && *p!=L' ')) return false;
    *suite=p+(*p!=0);
    *n=valeur;
    return true;
}

static int lire_ipv4(const char *texte, size_t taille, Ligne *formule, ScenarioIP *s)
{
    wchar_t ligne[LONGUEUR];
    bool question=false;
    if (!texte || !taille || taille>=LIGNE || !preparer(texte,taille,ligne,&question)) return 2;
    const wchar_t *p=ligne;
    if (!modele(&p,question)) return 2;
    lire_groupe(&p,L"для");
    if (!protocole(&p)) return 3;
    lire_groupe(&p,L"(ipv4)");
    lire_groupe(&p,L"у lean 4|в lean 4|на lean 4|у lean4|в lean4|на lean4");
    bool vu_ttl=false;
    *s=(ScenarioIP){.ttl=64};
    while (*p) {
        if (lire_groupe(&p,L"з ttl|із ttl|де ttl|ttl")) {
            if (vu_ttl || !parametre(&p,1,255,&s->ttl)) return 3;
            vu_ttl=true;
        } else if (lire_groupe(&p,L"з mtu|із mtu|де mtu|для mtu|mtu")) {
            if (s->mtu || !parametre(&p,68,65535,&s->mtu)) return 3;
            lire_groupe(&p,L"байтів|байти|байт|октетів|б");
        } else break;
        if (lire_groupe(&p,L"і|та|й") && !*p) return 3;
    }
    lire_groupe(&p,L"будь ласка");
    /* Ne jamais ignorer une restriction ou une seconde commande. */
    if (*p) return 3;
    if (s->mtu) snprintf(formule->texte,sizeof formule->texte,"?ipv4 %u %u",s->ttl,s->mtu);
    else snprintf(formule->texte,sizeof formule->texte,"?ipv4 %u",s->ttl);
    return 0;
}

int intention_ipv4(const char *texte, size_t taille, Ligne *formule)
{
    ScenarioIP s;
    return lire_ipv4(texte,taille,formule,&s);
}

/* Vérifier aussi la reconstruction du paquet, après le passage sur un
   lien dont la MTU limite la taille de chaque fragment. */
static int emettre_mtu(FILE *sortie, const ScenarioIP *s)
{
    unsigned capacite=((s->mtu-20)/8)*8;
    unsigned n=s->mtu>=115 ? 1 : (95+capacite-1)/capacite;
    fprintf(sortie,
        "-- Scénario de fragmentation avec 95 octets de données.\n"
        "def depart : Datagramme := { exemple with entete := { exemple.entete with ttl := %u, df := false } }\n"
        "def morceaux := encoder depart >>= transmettreMTU %u\n"
        "def nombre := morceaux.map List.length\n",s->ttl,s->mtu);
    if (s->ttl==1)
        fputs("theorem expirationMTU : morceaux = none := by decide +kernel\n",sortie);
    else
        fprintf(sortie,"theorem nombreFragments : nombre = some %u := by decide +kernel\n"
            "theorem intact : (morceaux >>= reassemblerOctets) = (saut depart >>= encoder) := by decide +kernel\n",n);
    fputs("#eval nombre.getD 0\n\nend IPv4\n",sortie);
    return ferror(sortie) ? 5 : 0;
}

/* Le navigateur et le terminal partagent la même source contrôlée.
   Seul un entier validé peut modifier le scénario de démonstration. */
int emettre_ipv4(const char *formule, const char *texte, FILE *sortie)
{
    Ligne lecture;
    ScenarioIP s;
    if (lire_ipv4(texte,strlen(texte),&lecture,&s) || strcmp(lecture.texte,formule)) return 3;
    unsigned ttl=s.ttl;
    if (fwrite(ipv4,1,sizeof ipv4,sortie)!=sizeof ipv4) return 5;
    if (s.mtu) return emettre_mtu(sortie,&s);
    fprintf(sortie,"def demonstration := essai %u\n"
                   "theorem resultat : demonstration = ",ttl);
    if (ttl==1) fputs("none",sortie);
    else fprintf(sortie,"some %u",ttl-1);
    fputs(" := by decide +kernel\n#eval demonstration.getD 0\n\nend IPv4\n",sortie);
    return ferror(sortie) ? 5 : 0;
}

/* Le titre est facultatif. Seules les déclarations du texte déterminent
   les objets et les règles. Aucun nom de protocole n'est un identifiant Lean. */
size_t debut_protocole(const char *texte, size_t taille, char nom[LONGUEUR])
{
    nom[0]=0;
    size_t i=0;
    while (i<taille && !strchr(".:\n",texte[i])) ++i;
    if (i==taille) return 0;
    wchar_t titre[LONGUEUR];
    bool question=false;
    if (!preparer(texte,i,titre,&question) || question) return 0;
    const wchar_t *p=titre;
    if (!modele(&p,false)) {
        p=titre;
        lire_groupe(&p,L"будь ласка|прошу");
        if (!lire_groupe(&p,L"опиши|опишіть|описати|створи|створіть|побудуй|побудуйте|задай|задайте"))
            p=titre;
    }
    lire_groupe(&p,L"для");
    if (!lire_groupe(&p,L"протоколу|протокол|протокола|автомат|автомата|скінченний автомат|скінченного автомата|машина станів|машину станів")) return 0;
    if (wcslen(p)>64) return 0;
    for (const wchar_t *q=p;*q;++q)
        if (!iswalnum(*q) && !wcschr(L" _-«»'\"",*q)) return 0;
    if (*p==L'«' || *p==L'"') {
        size_t n=wcslen(p);
        if (n<3 || p[n-1]!=(*p==L'«' ? L'»' : L'"')) return 0;
        titre[p-titre+n-1]=0;
        ++p;
    }
    if (wcstombs(nom,p,LONGUEUR)>=LONGUEUR) return 0;
    do ++i; while (i<taille && strchr(" \t\r\n",texte[i]));
    return i==taille ? 0 : i;
}

static int decrire(const char *texte, size_t taille, Ligne *f, FILE *sortie)
{
    char titre[LONGUEUR];
    size_t d=debut_protocole(texte,taille,titre);
    int code=protocole_etats(texte+d,taille-d,f,sortie,titre);
    if (code==2) code=protocole_paquet(texte+d,taille-d,f,sortie);
    return d && code==2 ? 3 : code;
}

int intention_protocole(const char *texte, size_t taille, Ligne *f)
{
    int code=decrire(texte,taille,f,NULL);
    return code==2 ? intention_ipv4(texte,taille,f) : code;
}

int emettre_protocole(const char *formule, const char *texte, FILE *sortie)
{
    Ligne attendu={0};
    size_t taille=strlen(texte);
    if (taille>=LIGNE || decrire(texte,taille,&attendu,NULL) || strcmp(attendu.texte,formule))
        return 3;
    return decrire(texte,taille,&attendu,sortie);
}

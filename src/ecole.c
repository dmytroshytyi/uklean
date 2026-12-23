/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "relations.h"
#include "prose.h"
#include "composition.h"
#include "registre_texte.h"
#include "registre_pareto.h"
#include "scene.h"
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les opérateurs sont recopiés dans un alphabet fermé. Une valeur en
   chiffres occupe une seule place, même avec une virgule décimale.
   La grammaire des formules valide ensuite les priorités et les diviseurs. */
static int notation(const char *texte, size_t taille, Ligne *f)
{
    wchar_t s[LONGUEUR] = {0};
    mbstate_t etat = {0};
    size_t n = 0;
    for (size_t i = 0; i < taille;) {
        if (n+1 >= LONGUEUR) return 2;
        wchar_t c;
        size_t lu = mbrtowc(&c, texte+i, taille-i, &etat);
        if (!lu || lu > taille-i) return 2;
        s[n++] = (wchar_t)towlower(c);
        i += lu;
    }
    const wchar_t *p = s;
    while (iswspace(*p)) ++p;
    const wchar_t *consignes[] = {L"обчисліть",L"обчисли",L"порахуй",L"визначте",
        L"скільки буде",L"скільки",L"чому дорівнює",L"знайди значення виразу"};
    bool consigne = false;
    for (size_t k = 0; k < sizeof consignes / sizeof *consignes; ++k) {
        size_t len = wcslen(consignes[k]);
        if (!wcsncmp(p,consignes[k],len) && (p[len]==':' || iswspace(p[len]))) {
            p += len;
            while (iswspace(*p)) ++p;
            if (*p==':') ++p;
            consigne = true;
            break;
        }
    }

    /* Les calculs entiers usuels gardent leurs contrôles français et anglais. */
    bool special = false, operande = true, nombre = false;
    size_t i = 0;
    int slot = 0;
    while (*p) {
        wchar_t c = *p++;
        if (iswspace(c)) continue;
        if (i+16 >= sizeof f->texte) return 2;
        if (c>='0' && c<='9') {
            if (!operande || slot>=26) return 2;
            while (*p>='0' && *p<='9') ++p;
            if ((*p==',' || *p=='.') && p[1]>='0' && p[1]<='9') {
                ++p;
                while (*p>='0' && *p<='9') ++p;
                special = true;
            }
            f->texte[i++] = (char)('a'+slot++);
            operande = false;
            nombre = true;
            continue;
        }
        const wchar_t *exposants = L"²³⁴⁵⁶⁷⁸⁹";
        const wchar_t *puissance = wcschr(exposants,c);
        if (puissance) {
            if (!nombre) return 2;
            /* Écrire le produit entre parenthèses pour préserver 1 / 3². */
            char base = f->texte[i-1];
            f->texte[i-1] = '(';
            f->texte[i++] = base;
            for (int j=0; j<=puissance-exposants; ++j) {
                if (i+3 >= sizeof f->texte) return 2;
                f->texte[i++] = '*';
                f->texte[i++] = base;
            }
            f->texte[i++] = ')';
            special = true;
            nombre = false;
            continue;
        }
        nombre = false;
        if (wcschr(L".?!",c)) {
            while (iswspace(*p)) ++p;
            if (*p) return 2;
            break;
        }
        if (wcschr(L"×·",c)) c = '*';
        if (c==L'−') c = '-';
        if (c==':' && !consigne) return 2;  /* Une heure isolée est ambiguë. */
        if (c==':' || c==L'÷') c = '/';
        if (c=='/') special = true;
        if (!wcschr(L"()+-*/",c)) return 2;
        f->texte[i++] = (char)c;
        operande = c!=')';
    }
    if (!special || operande || !slot || i+10 >= sizeof f->texte) return 2;
    f->texte[i] = 0;
    memmove(f->texte+9,f->texte,i+1);
    memcpy(f->texte,"?decimal ",9);
    return 0;
}

/* Les lecteurs spécialisés ont déjà examiné la consigne. Un chiffre
   interne à un identifiant ne constitue pas une quantité indépendante. */
static int polarite(const char *texte, size_t taille, Ligne *f)
{
    bool nom=false, question=false, role=false;
    bool identifiant=false, declaration=false, contenu=false;
    wchar_t premier[5]={0};
    unsigned k=0;
    mbstate_t etat={0};
    for (size_t i=0;i<taille;) {
        wchar_t c;
        size_t lu=mbrtowc(&c,texte+i,taille-i,&etat);
        if (!lu || lu>taille-i) return 2;
        i+=lu;
        if (c>='0' && c<='9') {
            if (!nom) return 2;
            identifiant=true;
        } else nom=iswalpha((wint_t)c)!=0;
        if (nom) contenu=true;
        if (wcschr(L".!?？;\n",c)) {
            if (role && (c=='?' || c==L'？')) question=true;
            if (contenu && !question && c!='?' && c!=L'？') declaration=true;
            contenu=false;
            role=false;
            k=0;
            continue;
        }
        if (iswspace((wint_t)c)) {
            if (!k || k==5) continue;
            premier[k]=0;
            if (!wcscmp(premier,L"чи")) question=true;
            if (!wcscmp(premier,L"хто") || (declaration &&
                (!wcscmp(premier,L"що") || !wcscmp(premier,L"де") ||
                 !wcscmp(premier,L"кому") || !wcscmp(premier,L"чим")))) role=true;
            k=5;
        } else if (k<5) premier[k++]=(wchar_t)towlower((wint_t)c);
    }
    /* Une question isolée qui cite une version ou une référence reste
       disponible pour les lecteurs spécialisés et l’analyse libre. */
    if (!question || (identifiant && !declaration)) return 2;
    strcpy(f->texte,"?discours");
    return 0;
}

static int registre(const char *texte, size_t taille, Ligne *f)
{
    return registre_texte(texte,taille,f,NULL);
}

static int explicite(const char *texte, size_t taille, Ligne *f)
{
    return lire_donnees(texte,taille,f,NULL);
}

int ecole(const char *texte, size_t taille, Ligne *f)
{
    if (texte && f && est_pareto(texte,taille)) {
        strcpy(f->texte,"?pareto");
        return 0;
    }
    if (texte && f && est_relations(texte, taille)) {
        strcpy(f->texte, "?discours");
        return 0;
    }
    if (!texte || !f || !taille || taille>=LIGNE || memchr(texte,0,taille) ||
        memchr(texte,'#',taille)) return 2;
    static int (*const lire[])(const char *,size_t,Ligne *) = {
        proposer_loi, intention_protocole, definitions, conversions, poids,
        notation, egalites, verifier_portee, implicite, mouvements_explicites, explicite, divisibilite, dimensions, situations, synthetiser, registre, polarite
    };
    for (size_t i = 0; i < sizeof lire / sizeof *lire; ++i) {
        Ligne candidat = {0};
        int code = lire[i](texte,taille,&candidat);
        if (code == 2) continue;
        if (!code) *f = candidat;
        return code;
    }
    return 2;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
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

/* Une question en « чи » porte sur la validité d'une proposition.
   Lire le premier mot de chaque phrase avant d'essayer un inventaire.
   Les expressions et les grandeurs sont déjà traitées en amont. */
static int polarite(const char *texte, size_t taille, Ligne *f)
{
    /* Une notation numérique ou un identifiant mixte doit rester
       accessible aux lecteurs des mesures et des protocoles. */
    for (size_t i=0;i<taille;++i)
        if (texte[i]>='0' && texte[i]<='9') return 2;
    unsigned prefixe=0;
    mbstate_t etat={0};
    for (size_t i=0;i<taille;) {
        wchar_t c;
        size_t lu=mbrtowc(&c,texte+i,taille-i,&etat);
        if (!lu || lu>taille-i) return 2;
        i+=lu;
        if (wcschr(L".!?？;\n",c)) { prefixe=0; continue; }
        if (iswspace((wint_t)c)) {
            if (!prefixe) continue;
            if (prefixe==2) {
                strcpy(f->texte,"?discours");
                return 0;
            }
        }
        if (prefixe<2 && towlower((wint_t)c)==(wint_t)L"чи"[prefixe]) ++prefixe;
        else prefixe=3;
    }
    return 2;
}

int ecole(const char *texte, size_t taille, Ligne *f)
{
    if (!texte || !f || !taille || taille>=LIGNE || memchr(texte,0,taille) ||
        memchr(texte,'#',taille)) return 2;
    static int (*const lire[])(const char *,size_t,Ligne *) = {
        proposer_loi, intention_protocole, definitions, conversions, poids,
        notation, egalites, verifier_portee, implicite, mouvements_explicites, divisibilite, dimensions, situations, synthetiser, polarite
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

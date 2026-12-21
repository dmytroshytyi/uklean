/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "modele.h"
#include "noms.h"
#include "politique.inc"
#include <string.h>

/* Les littéraux encadrent quatre entiers. Aucun code Lean fourni
   par le lecteur ne passe dans le module reconstruit. */
static const char *const mots[][5]={
    {"Прийняти пакет IPv4, якщо TTL від "," до "," і довжина від "," до "," байтів."},
    {"Accepter le paquet IPv4 si le TTL est compris entre "," et "," et la longueur entre "," et "," octets."},
    {"Accept the IPv4 packet if the TTL is between "," and "," and the length is between "," and "," bytes."},
    {"def politique : Politique := ⟨",", ",", ",", ","⟩"}
};

bool accepte(const Politique *p, unsigned ttl, unsigned longueur)
{
    return ttl>=p->ttl_min && ttl<=p->ttl_max &&
           longueur>=p->longueur_min && longueur<=p->longueur_max;
}

static bool lire_borne(const char **texte, unsigned maximum, unsigned *n)
{
    const char *s=*texte;
    if (*s<'0' || *s>'9' || (*s=='0' && s[1]>='0' && s[1]<='9')) return false;
    *n=0;
    while (*s>='0' && *s<='9') {
        unsigned chiffre=(unsigned)(*s++-'0');
        if (*n>(maximum-chiffre)/10) return false;
        *n=10 * *n+chiffre;
    }
    *texte=s;
    return true;
}

bool lire_politique(const char *texte, unsigned langue, Politique *p)
{
    if (langue>3) return false;
    unsigned n[4];
    for (unsigned i=0;i<5;++i) {
        size_t k=strlen(mots[langue][i]);
        if (strncmp(texte,mots[langue][i],k)) return false;
        texte+=k;
        if (i<4 && !lire_borne(&texte,i<2?255:65535,&n[i])) return false;
    }
    if (*texte || n[0]>n[1] || n[2]>n[3]) return false;
    *p=(Politique){n[0],n[1],n[2],n[3]};
    return true;
}

void exprimer(char texte[256], unsigned langue, const Politique *p)
{
    const char *const *v=mots[langue];
    snprintf(texte,256,"%s%u%s%u%s%u%s%u%s",v[0],p->ttl_min,v[1],p->ttl_max,
             v[2],p->longueur_min,v[3],p->longueur_max,v[4]);
}

bool lexique_politique(void)
{
    char l[64];
    return nom_vesum("прийняти",'v',l) && !strcmp(l,"прийняти") &&
           nom_vesum("пакет",'z',l) && !strcmp(l,"пакет") &&
           nom_vesum("довжина",'q',l) && !strcmp(l,"довжина") &&
           nom_vesum("байтів",'m',l) && !strcmp(l,"байт");
}

void ecrire_politique(FILE *sortie, const char *nom, const Politique *p)
{
    fprintf(sortie,"def %s : Politique := ⟨%u, %u, %u, %u⟩\n",nom,p->ttl_min,p->ttl_max,
            p->longueur_min,p->longueur_max);
}

void preambule_politique(FILE *sortie)
{
    fwrite(certificat,1,sizeof certificat,sortie);
    fputs("\n\n",sortie);
}

int compiler_politique(const char *source, size_t taille, const char *option, FILE *sortie)
{
    char texte[2048];
    if (!taille || taille>=sizeof texte || memchr(source,0,taille)) return 2;
    memcpy(texte,source,taille);
    if (texte[taille-1]=='\n' && --taille && texte[taille-1]=='\r') --taille;
    texte[taille]=0;
    if (!lexique_politique()) return 5;
    Politique p;
    if (!strcmp(option,"traduire")) {
        unsigned langue=0;
        while (langue<4 && !lire_politique(texte,langue,&p)) ++langue;
        if (langue==4) return 2;
        for (unsigned i=0;i<4;++i) {
            char phrase[256];
            exprimer(phrase,i,&p);
            fprintf(sortie,"%s\n",phrase);
        }
        return ferror(sortie)?5:0;
    }
    if (strcmp(option,"lean") || !lire_politique(texte,0,&p)) return 2;
    preambule_politique(sortie);
    ecrire_politique(sortie,"politique",&p);
    fputs("#eval ukrainien politique\n#eval francais politique\n#eval anglais politique\n",sortie);
    return ferror(sortie)?5:0;
}

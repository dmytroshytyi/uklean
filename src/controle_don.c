/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "don.h"
#include "dag.h"
#include "noms.h"
#include "preuve.h"
#include "prose.h"
#include <fcntl.h>
#include <locale.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    const char *chemin;
    FILE *module, *resultat;
} Controle;

static int reconstruire(void *contexte, size_t voie)
{
    (void)voie;
    Controle *c=contexte;
    char texte[LIGNE];
    size_t n=fread(texte,1,sizeof texte,stdin);
    if (ferror(stdin)) return 5;
    if (!n || n==sizeof texte || memchr(texte,0,n)) return 2;
    if (!lexique_texte()) return 5;
    return certifier_don(texte,n,c->module);
}

/* Le candidat reste un fichier de données. Lire au plus la longueur
   du module local et un octet pour détecter un ajout en fin de fichier. */
static int comparer(void *contexte, size_t voie)
{
    (void)voie;
    Controle *c=contexte;
    long taille=ftell(c->module);
    if (taille<=0 || fseek(c->module,0,SEEK_SET)) return 5;
    int fd=open(c->chemin,O_RDONLY|O_CLOEXEC|O_NONBLOCK|O_NOCTTY);
    if (fd<0) return 5;
    struct stat info;
    if (fstat(fd,&info) || !S_ISREG(info.st_mode)) {
        close(fd);
        return 5;
    }
    FILE *recu=fdopen(fd,"rb");
    if (!recu) {
        close(fd);
        return 5;
    }
    int code=0;
    for (long i=0;i<taille;++i)
        if (fgetc(c->module)!=fgetc(recu)) {
            code=3;
            break;
        }
    if (!code && fgetc(recu)!=EOF) code=3;
    if (ferror(recu) || ferror(c->module)) code=5;
    if (fclose(recu)) code=5;
    return code;
}

/* Transmettre à Lean uniquement la copie locale déjà comparée.
   Aucune réouverture du fichier reçu ne suit la comparaison. */
static int controler(void *contexte, size_t voie)
{
    (void)voie;
    Controle *c=contexte;
    return verifier_vers(c->module,c->resultat);
}

static int afficher(void *contexte, size_t voie)
{
    (void)voie;
    Controle *c=contexte;
    return publier(c->resultat);
}

int verifier_don(const char *chemin)
{
    static const Noeud graphe[]={
        {"Reconstruire le module local",0,reconstruire,0},
        {"Comparer le fichier reçu",BIT(0),comparer,0},
        {"Vérifier la copie locale dans Lean",BIT(1),controler,0},
        {"Publier le résultat",BIT(2),afficher,0}
    };
    if (!setlocale(LC_CTYPE,"C.UTF-8")) return 5;
    Controle c={chemin,tmpfile(),tmpfile()};
    int code=c.module && c.resultat ? executer(graphe,sizeof graphe/sizeof *graphe,&c,0) : 5;
    if (c.module && fclose(c.module)) code=5;
    if (c.resultat && fclose(c.resultat)) code=5;
    if (code==2 || code==3) fputs("Don hors grammaire ou certificat différent.\n",stderr);
    if (code==5) fputs("Lecture du certificat ou des ressources impossible.\n",stderr);
    return code;
}

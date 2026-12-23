/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "memoire_methodes.h"
#include <errno.h>
#include <fcntl.h>
#include <openssl/evp.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

enum { CAPACITE=8192 };

bool empreinte_methode(const void *donnees, size_t taille, char hex[65])
{
    unsigned char d[EVP_MAX_MD_SIZE];
    unsigned n=0;
    if (!EVP_Digest(donnees,taille,d,&n,EVP_sha256(),NULL) || n!=32) return false;
    for (unsigned i=0;i<n;++i) snprintf(hex+2*i,3,"%02x",d[i]);
    return true;
}

/* Conserver les liens, l'ordre des axes et les exposants. Oublier les
   valeurs et les noms afin de transférer une procédure à un autre cas. */
bool cle_probleme(const ProgrammePareto *p, char cle[65])
{
    char s[CAPACITE];
    size_t n=(size_t)snprintf(s,sizeof s,"v1 %c %u %u",p->sens[0],p->na,p->cibles[0]);
    for (unsigned i=1;i<=p->n;++i) {
        CalculPareto e=p->calculs[i];
        if (n>=sizeof s) return false;
        n+=(size_t)snprintf(s+n,sizeof s-n," %c%u,%u",e.op,e.a,e.b);
    }
    return n<sizeof s && empreinte_methode(s,n,cle);
}

static bool prive(int fd, bool dossier)
{
    struct stat s;
    return fstat(fd,&s)==0 && s.st_uid==geteuid() && !(s.st_mode&0077) &&
        (dossier?S_ISDIR(s.st_mode):(S_ISREG(s.st_mode) && s.st_nlink==1));
}

static int ouvrir(const char *dossier)
{
    int fd=open(dossier,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if (fd>=0 && !prive(fd,true)) { close(fd); errno=EACCES; return -1; }
    return fd;
}

static bool analyser(char *s, Bibliotheque *b)
{
    /* Les champs numériques sont bornés avant toute conversion. */
    while (*s) {
        if (b->n>=NB_METHODES) return false;
        Methode *m=&b->methodes[b->n++];
        int lu=0;
        if (sscanf(s,"%96[A-Za-z0-9._:/-] %64[0-9a-f] %64[0-9a-f] %8u %8u %1u%n",
                   m->origine,m->probleme,m->preuve,&m->succes,&m->essais,&m->strategie.n,&lu)!=6 ||
            strlen(m->probleme)!=64 || strlen(m->preuve)!=64 || !m->succes ||
            m->succes>99999999 || !m->essais || m->essais>99999999 ||
            !m->strategie.n || m->strategie.n>P_AXES) return false;
        s+=lu;
        for (unsigned j=0;j<m->strategie.n;++j) {
            EtapeRecherche *e=&m->strategie.etapes[j];
            if (sscanf(s," %c%1u:%3u%n",&e->op,&e->axe,&e->noeud,&lu)!=3 ||
                !strchr("ZVBHM",e->op) || e->axe>=P_AXES || e->noeud>IR_MOTS) return false;
            s+=lu;
        }
        if (*s!='\n') return false;
        ++s;
    }
    return b->n>0;
}

static bool charger(int dir, const char *cle, Bibliotheque *b)
{
    *b=(Bibliotheque){0};
    int fd=openat(dir,cle,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    if (fd<0) return errno==ENOENT;
    char s[CAPACITE],h[65];
    struct stat st;
    ssize_t n=prive(fd,false) && fstat(fd,&st)==0 ? read(fd,s,sizeof s) : -1;
    close(fd);
    if (n<139 || n!=(ssize_t)st.st_size || (size_t)n>=sizeof s || memchr(s,0,(size_t)n)) return false;
    s[n]=0;
    /* En-tête, empreinte du corps, clé du graphe, puis procédures. */
    if (strncmp(s,"uklean1 ",8) || s[72]!='\n' || s[137]!='\n' ||
        memcmp(s+73,cle,64) || !empreinte_methode(s+73,(size_t)n-73,h) || memcmp(s+8,h,64))
        return false;
    return analyser(s+138,b);
}

bool lire_methodes(const char *dossier, const char *cle, Bibliotheque *b)
{
    *b=(Bibliotheque){0};
    int dir=ouvrir(dossier);
    if (dir<0) return errno==ENOENT;
    bool ok=charger(dir,cle,b);
    close(dir);
    return ok;
}

static bool identique(const Strategie *a, const Strategie *b)
{
    if (a->n!=b->n) return false;
    for (unsigned i=0;i<a->n;++i) {
        EtapeRecherche x=a->etapes[i],y=b->etapes[i];
        if (x.axe!=y.axe || x.noeud!=y.noeud || x.op!=y.op) return false;
    }
    return true;
}

static void renforcer(Bibliotheque *b, const Methode *m)
{
    unsigned i=0;
    while (i<b->n && !identique(&b->methodes[i].strategie,&m->strategie)) ++i;
    if (i==b->n) {
        if (i==NB_METHODES) --i;
        else ++b->n;
        b->methodes[i]=*m;
    } else if (b->methodes[i].succes<99999999) ++b->methodes[i].succes;
    while (i && b->methodes[i].succes>=b->methodes[i-1].succes) {
        Methode temp=b->methodes[i];
        b->methodes[i]=b->methodes[i-1];
        b->methodes[--i]=temp;
    }
}

static bool enregistrer(int dir, const char *cle, const Bibliotheque *b)
{
    char s[CAPACITE],h[65],tmp[64];
    size_t n=73;
    n+=(size_t)snprintf(s+n,sizeof s-n,"%s\n",cle);
    for (unsigned i=0;i<b->n;++i) {
        const Methode *m=&b->methodes[i];
        if (n+512>=sizeof s) return false;
        n+=(size_t)snprintf(s+n,sizeof s-n,"%s %s %s %u %u %u",m->origine,m->probleme,
                            m->preuve,m->succes,m->essais,m->strategie.n);
        for (unsigned j=0;j<m->strategie.n;++j) {
            EtapeRecherche e=m->strategie.etapes[j];
            n+=(size_t)snprintf(s+n,sizeof s-n," %c%u:%u",e.op,e.axe,e.noeud);
        }
        s[n++]='\n';
    }
    if (!empreinte_methode(s+73,n-73,h)) return false;
    memcpy(s,"uklean1 ",8);
    memcpy(s+8,h,64);
    s[72]='\n';
    snprintf(tmp,sizeof tmp,".uklean-%ld.tmp",(long)getpid());
    int fd=openat(dir,tmp,O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC|O_WRONLY,0600);
    if (fd<0) return false;
    bool ok=write(fd,s,n)==(ssize_t)n && fsync(fd)==0;
    if (close(fd)!=0) ok=false;
    if (ok) ok=renameat(dir,tmp,dir,cle)==0;
    if (!ok) unlinkat(dir,tmp,0);
    return ok && fsync(dir)==0;
}

bool apprendre_methode(const char *dossier, const char *cle, const Methode *m)
{
    if (mkdir(dossier,0700)!=0 && errno!=EEXIST) return false;
    int dir=ouvrir(dossier);
    if (dir<0) return false;
    /* Relire sous verrou après la vérification Lean, jamais pendant celle-ci. */
    Bibliotheque b;
    bool ok=flock(dir,LOCK_EX)==0 && charger(dir,cle,&b);
    if (ok) { renforcer(&b,m); ok=enregistrer(dir,cle,&b); }
    close(dir);
    return ok;
}

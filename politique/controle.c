/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "modele.h"
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/* CBMC choisit le langage d'après l'extension. Le répertoire est privé.
   Conserver le flux de Lean pour publier exactement les octets copiés. */
static bool copier_source(FILE *source, const char *nom)
{
    if (ferror(source) || fseek(source,0,SEEK_SET)) return false;
    FILE *c=fopen(nom,"wbx");
    if (!c) return false;
    char bloc[4096];
    size_t n;
    bool ok=false;
    while ((n=fread(bloc,1,sizeof bloc,source))!=0) {
        if (fwrite(bloc,1,n,c)!=n) goto fin;
    }
    ok=!ferror(source) && ftell(c)>0;
fin:
    return !fclose(c) && ok;
}

/* Un programme qui quitte sans vérifier d'assertion ne suffit pas.
   Le format texte correspond à la distribution CBMC fixée par le projet. */
static int lancer(const char *nom, FILE *rapport)
{
    const char *outil=getenv("CBMC");
    if (!outil) outil="build/verificateur-c";
    pid_t pid=fork();
    if (pid<0) return 5;
    if (!pid) {
        if (dup2(fileno(rapport),STDOUT_FILENO)<0) _exit(126);
        signal(SIGALRM,SIG_DFL);
        alarm(60);
        execl(outil,"cbmc","--c17","--64","-DUKLEAN_CBMC","--bounds-check",
              "--pointer-check","--signed-overflow-check","--unsigned-overflow-check",
              "--pointer-overflow-check","--unwinding-assertions","--verbosity","4",
              nom,(char *)NULL);
        _exit(127);
    }
    int statut;
    while (waitpid(pid,&statut,0)<0)
        if (errno!=EINTR) return 5;
    if (!WIFEXITED(statut) || WEXITSTATUS(statut)!=0) return 4;
    if (fseek(rapport,0,SEEK_SET)) return 5;
    char ligne[4096];
    bool assertion=false, succes=false;
    while (fgets(ligne,sizeof ligne,rapport)) {
        if (!strncmp(ligne,"[main.assertion.",16) && strstr(ligne,": SUCCESS\n"))
            assertion=true;
        succes=!strcmp(ligne,"VERIFICATION SUCCESSFUL\n");
    }
    if (ferror(rapport)) return 5;
    return assertion && succes ? 0 : 4;
}

int controler_c(FILE *source)
{
    char dossier[]="/tmp/uklean-XXXXXX";
    if (!mkdtemp(dossier)) return 5;
    char nom[sizeof dossier+sizeof "/source.c"];
    snprintf(nom,sizeof nom,"%s/source.c",dossier);
    FILE *rapport=tmpfile();
    int code=5;
    if (rapport && copier_source(source,nom)) code=lancer(nom,rapport);
    if (rapport && fclose(rapport)) code=5;
    if (unlink(nom) && errno!=ENOENT) code=5;
    if (rmdir(dossier)) code=5;
    if (code) fputs("Contrôle C17 interrompu ou refusé. Vérifier le chemin de CBMC et les assertions.\n",stderr);
    return code;
}

/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "preuve.h"
#include <errno.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

/* Lean et l'appelant lisent successivement les mêmes octets. */
int verifier_vers(FILE *f, FILE *resultat)
{
    if (ferror(f) || fflush(f))
        return 5;
    long taille = ftell(f);
    if (taille <= 0 || fseek(f, 0, SEEK_SET))
        return 5;
    pid_t pid = fork();
    if (pid < 0)
        return 5;
    if (!pid) {
        if (dup2(fileno(f), STDIN_FILENO) < 0 ||
            dup2(fileno(resultat), STDOUT_FILENO) < 0)
            _exit(126);
        if (fileno(f) > STDERR_FILENO)
            close(fileno(f));
        signal(SIGALRM, SIG_DFL);
        alarm(30);
        execlp("lean", "lean", "--stdin", "-j1", "-M1024", "-T2000000",
               "-DwarningAsError=true", (char *)NULL);
        _exit(127);
    }
    int statut;
    while (waitpid(pid, &statut, 0) < 0)
        if (errno != EINTR)
            return 5;
    if (WIFEXITED(statut) && WEXITSTATUS(statut) == 0) {
        /* Le fils doit avoir lu le module en entier. */
        if (lseek(fileno(f), 0, SEEK_CUR) == taille)
            return 0;
        fputs("Lecture incomplète du module par Lean.\n", stderr);
        return 4;
    }
    if (WIFEXITED(statut) && WEXITSTATUS(statut) == 127)
        fputs("Exécutable lean introuvable ou inaccessible.\n", stderr);
    else
        fputs("Vérification Lean refusée ou interrompue.\n", stderr);
    return 4;
}

int verifier(FILE *f)
{
    return verifier_vers(f, stderr);
}

int publier(FILE *f)
{
    if (fseek(f, 0, SEEK_SET))
        return 5;
    char bloc[4096];
    size_t n;
    while ((n = fread(bloc, 1, sizeof bloc, f)) != 0)
        if (fwrite(bloc, 1, n, stdout) != n)
            return 5;
    return ferror(f) || fflush(stdout) ? 5 : 0;
}

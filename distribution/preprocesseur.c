/* Author : Dmytro Shytyi , date 22:12:2026 */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* CBMC appelle gcc -E. Utiliser uniquement le préprocesseur de Clang
   et les en-têtes livrés avec cette version du compilateur. */
int main(int argc, char **argv)
{
    const char *base = getenv("UKLEAN_OUTILS");
    if (argc < 2 || argc > 128 || strcmp(argv[1], "-E") || !base) return 2;
    char clang[PATH_MAX], entetes[PATH_MAX];
    if (snprintf(clang, sizeof clang, "%s/bin/clang", base) >= PATH_MAX ||
        snprintf(entetes, sizeof entetes, "%s/include/clang", base) >= PATH_MAX) return 2;
    char *args[134] = {clang, "-nostdinc", "-ffreestanding", "-isystem", entetes};
    for (int i = 1; i < argc; ++i) args[4+i] = argv[i];
    execv(clang, args);
    perror("Clang");
    return 5;
}

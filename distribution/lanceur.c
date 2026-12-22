/* Author : Dmytro Shytyi , date 22:12:2026 */
#define _XOPEN_SOURCE 700
#include "empreinte.h"
#include "ressources.h"
#include <errno.h>
#include <ftw.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <zstd.h>

typedef struct { const char *nom; size_t taille; mode_t mode; } Fichier;
#include "inventaire.inc"

extern const unsigned char paquet_debut[], paquet_fin[];
int uklean_cli(int argc, char **argv);
int uklean_serveur(void);
char racine_uklean[PATH_MAX];

static bool joindre(char chemin[PATH_MAX], const char *parent, const char *nom)
{
    int n = snprintf(chemin, PATH_MAX, "%s/%s", parent, nom);
    if (n > 0 && n < PATH_MAX) return true;
    errno = ENAMETOOLONG;
    return false;
}

/* Ne jamais exécuter un programme depuis un cache partagé ou un lien. */
static bool prive(const char *chemin)
{
    struct stat s;
    if (lstat(chemin, &s)) return false;
    if (S_ISDIR(s.st_mode) && s.st_uid == geteuid() && !(s.st_mode & 0077)) return true;
    errno = EACCES;
    return false;
}

static bool dossier(const char *chemin)
{
    return !mkdir(chemin, 0700) || errno == EEXIST;
}

/* L'inventaire est compilé avec le lanceur. Le flux ne contient ni noms
   ni liens. Chaque fichier consomme exactement son nombre d'octets. */
static bool extraire(const char *base, const Fichier *f, ZSTD_DStream *z, ZSTD_inBuffer *source)
{
    char chemin[PATH_MAX];
    if (!joindre(chemin, base, f->nom)) return false;
    for (char *p = chemin + strlen(base) + 1; *p; ++p) {
        if (*p != '/') continue;
        *p = 0;
        if (!dossier(chemin)) return false;
        *p = '/';
    }
    FILE *sortie = fopen(chemin, "wbx");
    if (!sortie) return false;
    unsigned char bloc[131072];
    size_t reste = f->taille;
    while (reste) {
        ZSTD_outBuffer cible = {bloc, reste < sizeof bloc ? reste : sizeof bloc, 0};
        size_t avant = source->pos;
        size_t r = ZSTD_decompressStream(z, &cible, source);
        if (ZSTD_isError(r) || (!cible.pos && avant == source->pos)) {
            errno = EBADMSG;
            break;
        }
        if (fwrite(bloc, 1, cible.pos, sortie) != cible.pos) break;
        reste -= cible.pos;
    }
    bool ok = !reste && !fchmod(fileno(sortie), f->mode);
    return !fclose(sortie) && ok;
}

static bool decompresser(const char *base)
{
    size_t n = (uintptr_t)paquet_fin - (uintptr_t)paquet_debut;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    bool ok = ctx && EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) &&
              EVP_DigestUpdate(ctx, paquet_debut, n) && !verifier_empreinte(ctx, EMPREINTE);
    EVP_MD_CTX_free(ctx);
    if (!ok) { errno = EBADMSG; return false; }
    ZSTD_DStream *z = ZSTD_createDStream();
    if (!z) { errno = ENOMEM; return false; }
    ZSTD_inBuffer source = {paquet_debut, n, 0};
    for (size_t i = 0; ok && i < sizeof fichiers / sizeof *fichiers; ++i)
        ok = extraire(base, &fichiers[i], z, &source);
    ZSTD_freeDStream(z);
    if (ok && source.pos != n) { errno = EBADMSG; return false; }
    return ok;
}

static int retirer(const char *p, const struct stat *s, int type, struct FTW *info)
{
    (void)s;
    (void)type;
    (void)info;
    return remove(p);
}

static bool preparer(void)
{
    const char *cache = getenv("XDG_CACHE_HOME");
    char defaut[PATH_MAX], parent[PATH_MAX], temporaire[PATH_MAX];
    if (!cache || *cache != '/') {
        const char *home = getenv("HOME");
        if (!home || *home != '/') { errno = EINVAL; return false; }
        if (!joindre(defaut, home, ".cache")) return false;
        cache = defaut;
    }
    if (strchr(cache, ':')) { errno = EINVAL; return false; }
    if (!dossier(cache) || !joindre(parent, cache, "uklean") ||
        !dossier(parent) || !prive(parent) || !joindre(racine_uklean, parent, CLE)) return false;
    if (prive(racine_uklean)) return true;
    if (errno != ENOENT || !joindre(temporaire, parent, ".installation-XXXXXX") ||
        !mkdtemp(temporaire)) return false;
    /* Deux lancements simultanés peuvent préparer la même version.
       Seul un dossier entièrement écrit apparaît sous le nom définitif. */
    bool ok = decompresser(temporaire);
    if (ok && !rename(temporaire, racine_uklean)) return true;
    int erreur = errno;
    nftw(temporaire, retirer, 16, FTW_DEPTH | FTW_PHYS);
    errno = erreur;
    return ok && (erreur == EEXIST || erreur == ENOTEMPTY) && prive(racine_uklean);
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--version")) {
        puts("uklean " VERSION " | Linux x86-64 | Lean 4.37.1 | VESUM 6.8.6 | CBMC 6.11.0");
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--help")) {
        puts("  uklean atelier             Serveur local sur http://127.0.0.1:8765/");
        puts("  uklean --version           Versions intégrées");
        puts("  uklean --licences          Conditions des composants et des données");
        return uklean_cli(argc, argv);
    }
    if (!preparer()) {
        perror("Impossible de préparer le cache privé de uklean");
        return 5;
    }
    if (argc == 2 && !strcmp(argv[1], "--licences")) {
        FILE *f = fopen(RESSOURCE("LICENCES"), "r");
        if (!f) return 5;
        int c;
        while ((c = getc(f)) != EOF && putchar(c) != EOF) {}
        bool ok = feof(f) && !ferror(f) && !fflush(stdout);
        return fclose(f) || !ok ? 5 : 0;
    }
    if (setenv("UKLEAN_OUTILS", racine_uklean, 1) ||
        setenv("PATH", RESSOURCE("bin"), 1) || setenv("CBMC", RESSOURCE("bin/cbmc"), 1) ||
        unsetenv("LEAN_PATH") || unsetenv("LEAN_SYSROOT") || unsetenv("LEAN_SRC_PATH")) return 5;
    if (argc == 2 && !strcmp(argv[1], "atelier")) return uklean_serveur();
    return uklean_cli(argc, argv);
}

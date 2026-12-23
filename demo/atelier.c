/* Author : Dmytro Shytyi , date 20:12:2026 */
#define _GNU_SOURCE
#include "ressources.h"
#include "entete.h"
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* Atelier local. Une requête par connexion, un seul calcul à la fois. */
enum { ENTETES = 8192, RECIT = 65536, MODULE = 524288, PAGE = 4194304 };
static const char calcul[] = "\n#eval Deduction.quantite\n#eval Deduction.decompte\n";
static const char cible[] = "\n#eval Deduction.quantite\n#eval Deduction.decompte ⟨0, by decide⟩\n";

static bool ecrire(int fd, const char *s, size_t n)
{
    while (n) {
        ssize_t k = write(fd, s, n);
        if (k <= 0) return false;
        s += k;
        n -= (size_t)k;
    }
    return true;
}

static void repondre(int fd, const char *statut, const char *texte, bool html)
{
    char entete[768];
    size_t n = strlen(texte);
    int taille = snprintf(entete, sizeof entete,
        "HTTP/1.1 %s\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %zu\r\n"
        "Cache-Control: no-store\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\n"
        "Content-Security-Policy: default-src 'none'; script-src 'unsafe-inline' 'wasm-unsafe-eval'; "
        "style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; "
        "base-uri 'none'; form-action 'none'\r\n\r\n",
        statut, html ? "text/html" : "text/plain", n);
    if (taille > 0 && (size_t)taille < sizeof entete && ecrire(fd, entete, (size_t)taille))
        ecrire(fd, texte, n);
}

static void page(int fd)
{
    static char html[PAGE + 1];
    FILE *f = fopen(RESSOURCE("demo/Atelier.html"), "rb");
    size_t n = f ? fread(html, 1, sizeof html, f) : 0;
    bool ok = n && n <= PAGE && !ferror(f);
    if (f) fclose(f);
    if (!ok) {
        repondre(fd, "500 Internal Server Error", "Page de démonstration indisponible.\n", false);
        return;
    }
    html[n] = 0;
    repondre(fd, "200 OK", html, true);
}

/* Les flux anonymes Linux évitent de créer des fichiers de récit sur disque.
   Seuls les deux programmes et arguments ci-dessous peuvent être lancés. */
static int lancer(bool lean, const char *mode, const char *entree, char *sortie)
{
    int in = memfd_create("entree", MFD_CLOEXEC);
    int out = memfd_create("sortie", MFD_CLOEXEC);
    int err = memfd_create("diagnostic", MFD_CLOEXEC);
    int code = 5, statut;
    sortie[0] = 0;
    if (in < 0 || out < 0 || err < 0 ||
        !ecrire(in, entree, strlen(entree)) || lseek(in, 0, SEEK_SET) < 0)
        goto fin;

    pid_t pid = fork();
    if (pid < 0) goto fin;
    if (!pid) {
        struct rlimit limite = {MODULE, MODULE};
        if (setrlimit(RLIMIT_FSIZE, &limite) || dup2(in, 0) < 0 ||
            dup2(out, 1) < 0 || dup2(err, 2) < 0)
            _exit(5);
        signal(SIGALRM, SIG_DFL);
        alarm(40);
        if (lean)
            execlp("lean", "lean", "--stdin", "-j1", "-M1024", "-T2000000",
                   "-DwarningAsError=true", (char *)NULL);
        else
#ifdef UKLEAN_MONOFICHIER
            execl("/proc/self/exe", "uklean", mode, (char *)NULL);
#else
            execl("./build/uklean", "uklean", mode, (char *)NULL);
#endif
        _exit(5);
    }
    while (waitpid(pid, &statut, 0) < 0)
        if (errno != EINTR) goto fin;
    if (!WIFEXITED(statut)) goto fin;
    code = WEXITSTATUS(statut);
    ssize_t n = pread(code ? err : out, sortie, MODULE, 0);
    if (n <= 0 || n == MODULE || memchr(sortie, 0, (size_t)n)) {
        code = 5;
        sortie[0] = 0;
    } else {
        sortie[n] = 0;
    }
fin:
    if (in >= 0) close(in);
    if (out >= 0) close(out);
    if (err >= 0) close(err);
    return code;
}

/* Comparer chaque coordonnée et chaque objectif à la liste certifiée.
   Une réponse tronquée ou une ligne supplémentaire invalide le résultat. */
static bool sortie_pareto(const char *s, const char *source)
{
    const char prefixe[]="\ndef reponse : List Point := [\n";
    const char *p=strstr(source,prefixe);
    if (!p) return false;
    p+=strlen(prefixe);
    if (*p==']') return !strcmp(s,"[]\n");
    while (!strncmp(p,"  ([",4)) {
        p+=4;
        bool axes=*p!=']';
        for (int j=0;j<2;++j) {
            if (j) {
                if (strncmp(p,", [",3) || (axes && strncmp(s," | ",3))) return false;
                p+=3;
                if (axes) s+=3;
            }
            while (*p!=']') {
                size_t n=strspn(p,"0123456789-/");
                if (!n || strncmp(p,s,n)) return false;
                p+=n;
                s+=n;
                if (!strncmp(p,", ",2)) {
                    if (*s++!=' ') return false;
                    p+=2;
                }
            }
            ++p;
        }
        if (*p++!=')' || *s++!='\n') return false;
        if (*p==',') ++p;
        if (*p++!='\n') return false;
    }
    return *p==']' && !*s;
}

/* Une formule peut donner une fraction. Un récit donne deux effectifs naturels. */
static bool sortie_valide(const char *s, bool question, bool rationnel, const char *source)
{
    if (rationnel && (strstr(source,"\n#eval IO.println (rendre reponse)\nend Pareto\n") ||
                       strstr(source,"\n#eval IO.println (rendre reponse)\nend Continu\n")))
        return sortie_pareto(s,source);
    if (rationnel && strstr(source, "\n#eval compatible\n"))
        return !strcmp(s, "true\n") || !strcmp(s, "false\n");
    if (rationnel && (strstr(source, "\n  IO.println Discours.statut\n") ||
                      strstr(source, "\n  IO.println reponse\n\nend Relations\n")))
    {
        const char *p = strstr(source, "\n-- Statut proposé ");
        if (!p) return false;
        p += strlen("\n-- Statut proposé ");
        size_t n = strcspn(p, "\n");
        return n && strlen(s)==n+1 && s[n]=='\n' && !memcmp(s,p,n);
    }
    bool variable = rationnel && (strstr(source, "\nnamespace Variable\n") ||
                                  strstr(source, "\n#eval IO.println (toString initiale)\n#eval IO.println (toString solde)\n") ||
                                  strstr(source, "\n#eval IO.println (toString premiere)\n#eval IO.println (toString seconde)\n") ||
                                  strstr(source, "\n#eval IO.println (toString quatre)\n#eval IO.println (toString cinq)\n") ||
                                  strstr(source, "\n#eval proposition2\n"));
    unsigned lignes = question && !variable ? 1 : 2;
    if (rationnel && strstr(source, "\n#eval depart\n#eval arrivee\n#eval total\n")) lignes = 3;
    for (unsigned i = 0; i < lignes; ++i) {
        if (question && *s == '-') ++s;
        size_t n = strspn(s, "0123456789");
        if (rationnel && n && s[n] == '/' && s[n+1] >= '1' && s[n+1] <= '9')
            n += 1 + strspn(s + n + 1, "0123456789");
        if (!n || s[n] != '\n') return false;
        s += n + 1;
    }
    return !*s;
}

/* Seul le compilateur produit le code Lean. Les questions contiennent déjà
   leur évaluation. Pour les récits, ajouter les deux décomptes. */
static void traiter(int fd, const char *texte, bool executer, const char *mode)
{
    static char source[MODULE + sizeof cible], resultat[MODULE + 1];
    int code = lancer(false, mode, texte, source);
    if (code) {
        repondre(fd, code == 5 ? "500 Internal Server Error" : "422 Unprocessable Content",
                 *source ? source : "Compilation interrompue. Vérifier uklean et Lean.\n", false);
        return;
    }
    bool question = strstr(source, "\n#eval ") != NULL;
    if (!question)
        strcat(source, strstr(source, "theorem cible_possible ") ? cible : calcul);
    if (!executer) {
        repondre(fd, "200 OK", source, false);
        return;
    }
    if (lancer(true, mode, source, resultat) || !sortie_valide(resultat, question, !strcmp(mode, "formule"), source)) {
        repondre(fd, "500 Internal Server Error", "Lean n’a pas pu exécuter le module.\n", false);
        return;
    }
    repondre(fd, "200 OK", resultat, false);
}

static bool texte_utf8(const char *s)
{
    return !strcasecmp(s, "text/plain") || !strcasecmp(s, "text/plain;charset=utf-8") ||
           !strcasecmp(s, "text/plain; charset=utf-8");
}

/* Un envoi octet par octet ne doit pas prolonger indéfiniment la lecture. */
static ssize_t recevoir(int fd, char *s, size_t n, time_t limite)
{
    struct timespec maintenant;
    if (clock_gettime(CLOCK_MONOTONIC, &maintenant) || maintenant.tv_sec >= limite)
        return -1;
    return read(fd, s, n);
}

/* La première ligne et les champs sont lus dans un tampon borné.
   Les requêtes POST exigent l'origine exacte de la page locale. */
static void servir(int fd)
{
    char requete[ENTETES + RECIT + 1], *fin = NULL;
    struct timespec debut;
    if (clock_gettime(CLOCK_MONOTONIC, &debut)) return;
    time_t limite = debut.tv_sec + 8;
    size_t n = 0;
    while (!fin && n < ENTETES) {
        ssize_t k = recevoir(fd, requete + n, ENTETES - n, limite);
        if (k <= 0) return;
        n += (size_t)k;
        requete[n] = 0;
        fin = strstr(requete, "\r\n\r\n");
    }
    if (!fin) goto invalide;
    char *corps = fin + 4;
    n -= (size_t)(corps - requete);
    const char *hote = NULL, *origine = NULL, *type = NULL, *taille = NULL;
    char *ligne = requete;
    while (ligne <= fin) {
        char *suite = strstr(ligne, "\r\n");
        if (!suite) goto invalide;
        *suite = 0;
        if (strpbrk(ligne, "\r\n")) goto invalide;
        if (ligne != requete) {
            char *v = strchr(ligne, ':');
            if (!v || v == ligne) goto invalide;
            *v++ = 0;
            if (strspn(ligne, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-")
                != strlen(ligne)) goto invalide;
            v += strspn(v, " \t");
            const char **champ = NULL;
            if (!strcasecmp(ligne, "Host")) champ = &hote;
            else if (!strcasecmp(ligne, "Origin")) champ = &origine;
            else if (!strcasecmp(ligne, "Content-Type")) champ = &type;
            else if (!strcasecmp(ligne, "Content-Length")) champ = &taille;
            else if (!strcasecmp(ligne, "Transfer-Encoding") ||
                     !strcasecmp(ligne, "Content-Encoding") ||
                     !strcasecmp(ligne, "Expect")) goto invalide;
            if (champ) {
                if (*champ || !*v) goto invalide;
                *champ = v;
            }
        }
        ligne = suite + 2;
    }
    bool accueil = !strcmp(requete, "GET / HTTP/1.1") ||
                   !strcmp(requete, "GET /Atelier.html HTTP/1.1");
    bool executer_texte = !strcmp(requete, "POST /executer-texte HTTP/1.1");
    bool libre = executer_texte || !strcmp(requete, "POST /texte HTTP/1.1");
    bool calculer = !strcmp(requete, "POST /executer-formule HTTP/1.1");
    bool formule = calculer || !strcmp(requete, "POST /formule HTTP/1.1");
    bool executer = executer_texte || calculer || !strcmp(requete, "POST /executer HTTP/1.1");
    if (!hote || (strcmp(hote, "127.0.0.1:8765") && strcmp(hote, "localhost:8765")) ||
        (!accueil && !origine) ||
        (origine && (strncmp(origine, "http://", 7) || strcmp(origine + 7, hote)))) {
        repondre(fd, "403 Forbidden", "Origine locale requise.\n", false);
        return;
    }
    if (accueil) {
        if (n || (taille && strcmp(taille, "0"))) goto invalide;
        page(fd);
        return;
    }
    if (!libre && !formule && !executer && strcmp(requete, "POST /compiler HTTP/1.1")) {
        repondre(fd, "404 Not Found", "Chemin ou méthode inconnu.\n", false);
        return;
    }
    if (!type || !texte_utf8(type)) {
        repondre(fd, "415 Unsupported Media Type", "Texte brut UTF-8 attendu.\n", false);
        return;
    }
    if (!taille || *taille == '0' || strlen(taille) > 5 ||
        strspn(taille, "0123456789") != strlen(taille)) goto invalide;
    size_t longueur = strtoul(taille, NULL, 10);
    if (longueur > RECIT) {
        repondre(fd, "413 Content Too Large", "Récit trop long.\n", false);
        return;
    }
    if (n > longueur) goto invalide;
    while (n < longueur) {
        ssize_t k = recevoir(fd, corps + n, longueur - n, limite);
        if (k <= 0) goto invalide;
        n += (size_t)k;
    }
    if (memchr(corps, 0, n)) goto invalide;
    corps[n] = 0;
    traiter(fd, corps, executer, formule ? "formule" : libre ? "texte" : "semantique");
    return;
invalide:
    repondre(fd, "400 Bad Request", "Requête ou longueur incorrecte.\n", false);
}

/* Une erreur peut partir avant la fin d'un POST. Annoncer la fin de la
   réponse avant de vider les octets en transit évite une réinitialisation TCP.
   La quantité lue et le temps d'attente restent bornés. */
static void terminer(int fd)
{
    struct timeval attente = { .tv_usec = 200000 };
    struct timespec debut;
    if (shutdown(fd, SHUT_WR) || clock_gettime(CLOCK_MONOTONIC, &debut) ||
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &attente, sizeof attente))
        return;
    char tampon[4096];
    for (size_t reste = RECIT + ENTETES; reste;) {
        size_t n = reste < sizeof tampon ? reste : sizeof tampon;
        ssize_t lus = recevoir(fd, tampon, n, debut.tv_sec + 1);
        if (lus <= 0) break;
        reste -= (size_t)lus;
    }
}

int main(void)
{
    int ecoute = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    struct sockaddr_in adresse = {.sin_family = AF_INET, .sin_port = htons(8765),
                                  .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    int oui = 1;
    if (ecoute < 0 || setsockopt(ecoute, SOL_SOCKET, SO_REUSEADDR, &oui, sizeof oui) ||
        bind(ecoute, (struct sockaddr *)&adresse, sizeof adresse) || listen(ecoute, 8)) {
        perror("Écoute locale sur le port 8765");
        return 1;
    }
    signal(SIGPIPE, SIG_IGN);
    fputs(SIGNATURE_UKLEAN " | Atelier disponible sur http://127.0.0.1:8765/\n", stderr);
    for (;;) {
        int fd = accept4(ecoute, NULL, NULL, SOCK_CLOEXEC);
        if (fd < 0) {
            if (errno == EINTR) continue;
            perror("Connexion locale");
            return 1;
        }
        struct timeval duree = {.tv_sec = 4};
        if (!setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &duree, sizeof duree) &&
            !setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &duree, sizeof duree))
            servir(fd);
        terminer(fd);
        close(fd);
    }
}

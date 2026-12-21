/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "proposition_age.h"
#include "calcul.h"
#include "preuve.h"
#include <locale.h>
#include <string.h>
#include <wchar.h>

static const unsigned char modele[] = {
#include "proposition.inc"
};

static bool nom_valide(const char *nom)
{
    const wchar_t *maj = L"АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ";
    const wchar_t *min = L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя";
    size_t n = 0, reste = strlen(nom);
    mbstate_t etat = {0};
    while (reste) {
        wchar_t c;
        size_t k = mbrtowc(&c, nom, reste, &etat);
        if (!k || k > reste || n == 40 || !wcschr(n ? min : maj, c)) return false;
        ++n;
        nom += k;
        reste -= k;
    }
    return n >= 2;
}

static bool entier(const char *s, unsigned *n)
{
    return *s && strspn(s, "0123456789") == strlen(s) && nombre_cardinal(s, UK, n) && *n;
}

static void octets(FILE *f, const char *nom, const char *s, size_t n)
{
    fprintf(f, "def %s : List UInt8 := [", nom);
    for (size_t i = 0; i < n; ++i)
        fprintf(f, "%s%u", i ? "," : "", (unsigned)(unsigned char)s[i]);
    fputs("]\n", f);
}

static int construire(FILE *f, const char *regle, const char *nom, const char *a,
                      const char *b, const char *calcul)
{
    unsigned x, y;
    if ((strcmp(regle, "doublePasse") && strcmp(regle, "tripleFutur")) ||
        !nom_valide(nom) || !entier(a, &x) || !entier(b, &y)) return 2;

    const char debut[] = "Обчисли ";
    size_t n = strlen(calcul), prefixe = sizeof debut - 1;
    if (n <= prefixe + 1 || n > prefixe + 49 || strncmp(calcul, debut, prefixe) ||
        calcul[n - 1] != '.' || strspn(calcul + prefixe, "0123456789()+* -") != n - prefixe - 1)
        return 2;
    Ligne ligne;
    Expression e;
    if (normaliser_calcul(calcul, &ligne) || analyser_calcul(ligne.texte, UK, &e)) return 2;
    int resultat;
    if (evaluer_calcul(&e, &resultat)) return 3;

    char source[515];
    size_t taille = fread(source, 1, sizeof source, stdin);
    if (ferror(stdin)) return 5;
    if (taille && source[taille - 1] == '\n') {
        --taille;
        if (taille && source[taille - 1] == '\r') --taille;
    }
    if (!taille || taille > 512 || memchr(source, 0, taille)) return 2;

    /* Seuls les deux constructeurs fermés et un nom validé apparaissent
       dans le terme. Les deux textes sont des listes d'octets. */
    if (fwrite(modele, 1, sizeof modele, f) != sizeof modele) return 5;
    produire_calcul_uk(f, &e, resultat);
    fputs("\nnamespace Controle\n", f);
    octets(f, "original", source, taille);
    octets(f, "candidat", calcul, n);
    fprintf(f, "def probleme : Ages.Probleme := .%s \"%s\" %u %u\n", regle, nom, x, y);
    fputs("\ntheorem lecture : Ages.conforme original candidat probleme = true := by decide +kernel\n"
          "theorem accord : (Calcul.ukrainien : Int) = (Ages.resultat probleme : Int) := by decide +kernel\n"
          "theorem reponseUnique (r : Nat) :\n"
          "    (∃ age, Ages.modele probleme age r) ↔ (r : Int) = Calcul.ukrainien :=\n"
          "  (Ages.certifier _ _ _ lecture _ accord).2.2 r\n"
          "end Controle\n\n#eval Calcul.ukrainien\n", f);
    return ferror(f) ? 5 : 0;
}

int proposition_age(const char *regle, const char *nom, const char *x,
                    const char *y, const char *calcul)
{
    if (!setlocale(LC_CTYPE, "C.UTF-8")) return 5;
    FILE *f = tmpfile();
    if (!f) return 5;
    int code = construire(f, regle, nom, x, y, calcul);
    /* Une évaluation intermédiaire reste privée si la preuve est refusée. */
    if (!code) {
        FILE *journal = tmpfile();
        if (!journal) code = 5;
        else {
            code = verifier_vers(f, journal);
            if (fclose(journal)) code = 5;
        }
    }
    if (!code) code = publier(f);
    if (fclose(f)) return 5;
    if (code) fputs("Proposition d'âge refusée.\n", stderr);
    return code;
}

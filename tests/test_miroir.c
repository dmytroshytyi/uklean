/* Author : Dmytro Shytyi , date 20:12:2026 */
/* Vérification exhaustive des 512 graphes dirigés sur trois sommets. */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "miroir.h"

static bool verifier(unsigned masque, FILE *entree, FILE *sortie)
{
    bool atteint[3][3] = {0}, present[3] = {0};
    int rang[3] = {-1, -1, -1};
    for (int i = 0; i < 3; ++i) {
        atteint[i][i] = true;
        for (int j = 0; j < 3; ++j) {
            if (!(masque & (1u << (3 * i + j)))) continue;
            present[i] = present[j] = atteint[i][j] = true;
            if (fprintf(entree, "%c\trelation\t%c\n", 'a' + i, 'a' + j) < 0)
                return false;
        }
    }
    rewind(entree);
    int statut = miroir(entree, sortie);
    if (!masque) return statut != 0;
    if (statut) return false;

    /* Fermeture transitive de Warshall, indépendante du calcul testé. */
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                atteint[i][j] |= atteint[i][k] && atteint[k][j];

    rewind(sortie);
    char ligne[512];
    do {
        if (!fgets(ligne, sizeof ligne, sortie)) return false;
    } while (strncmp(ligne, "def sommets ", 12) != 0);
    for (;;) {
        if (!fgets(ligne, sizeof ligne, sortie)) return false;
        char nom, fin;
        int n;
        if (sscanf(ligne, " (\"%c\", %d%c", &nom, &n, &fin) != 3) {
            if (sscanf(ligne, " %c", &fin) != 1 || fin != ']') return false;
            break;
        }
        if (fin != ')' || nom < 'a' || nom > 'c' || n < 0 || n >= 3 || rang[nom - 'a'] >= 0)
            return false;
        rang[nom - 'a'] = n;
    }

    /* Même composante si et seulement si les chemins existent dans les deux sens. */
    for (int i = 0; i < 3; ++i) {
        if (present[i] != (rang[i] >= 0)) return false;
        for (int j = 0; j < 3; ++j) {
            if (!present[i] || !present[j]) continue;
            if ((rang[i] == rang[j]) != (atteint[i][j] && atteint[j][i]))
                return false;
            if (atteint[i][j] && rang[i] > rang[j]) return false;
        }
    }

    /* Chaque lien entre composantes doit figurer une fois dans le DAG. */
    bool attendu[3][3] = {0}, obtenu[3][3] = {0};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if ((masque & (1u << (3 * i + j))) && rang[i] != rang[j])
                attendu[rang[i]][rang[j]] = true;
    do {
        if (!fgets(ligne, sizeof ligne, sortie)) return false;
    } while (strncmp(ligne, "def arcs ", 9) != 0);
    for (;;) {
        if (!fgets(ligne, sizeof ligne, sortie)) return false;
        int a, b;
        if (ligne[0] == ']') break;
        if (sscanf(ligne, " (%d, %d", &a, &b) != 2 || a < 0 || a >= b ||
            b >= 3 || obtenu[a][b]) return false;
        obtenu[a][b] = true;
    }
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (obtenu[i][j] != attendu[i][j]) return false;
    return true;
}

/* Inclure les octets nuls pour détecter les troncatures silencieuses. */
static bool essai(const char *texte, size_t taille, bool accepter)
{
    FILE *entree = tmpfile(), *sortie = tmpfile();
    bool valide = false;
    if (entree && sortie && fwrite(texte, 1, taille, entree) == taille) {
        rewind(entree);
        bool succes = miroir(entree, sortie) == 0;
        valide = succes == accepter && (succes || ftell(sortie) == 0);
    }
    if (entree && fclose(entree)) valide = false;
    if (sortie && fclose(sortie)) valide = false;
    return valide;
}

#define CAS(texte, accepter) \
    if (!essai(texte, sizeof(texte) - 1, accepter)) return 1

/* Le compilateur a déjà fourni l'en-tête et l'import Lean. */
static bool lexical(const char *const mots[], size_t n, const char *attendu)
{
    FILE *f = tmpfile();
    if (!f) return false;
    bool ok = miroir_lexical(f, mots, n) == 0;
    if (attendu) {
        char texte[8192];
        rewind(f);
        texte[fread(texte, 1, sizeof texte - 1, f)] = 0;
        ok = ok && !ferror(f) && !strncmp(texte, "namespace Miroir", 16) &&
             !strstr(texte, "import Std") && strstr(texte, attendu) &&
             strstr(texte, "theorem certificat");
    } else {
        ok = !ok && ftell(f) == 0;
    }
    return fclose(f) == 0 && ok;
}

static bool cas_lexicaux(void)
{
    const char *mots[] = {
        "менший", "менший", "число", "натуральний", "дорівнювати",
        "якщо", "то", "і", "за", "від", "не", "плюс", "більший",
        "a", "b", "c", "d", "e"
    };
    const char *refus[] = {"mot\"", NULL};
    return lexical(mots, 2, "def lemmes : List String := [\"менший\"]") &&
           lexical(mots, 1, "(\"більший\", \"inverse\", \"менший\")") &&
           lexical(mots, 13, "(\"натуральний\", \"type\", \"Nat\")") &&
           lexical(mots + 13, 1, "def arcs : List (Nat × Nat) := [\n]") &&
           lexical(mots, 17, "(\"d\",") && lexical(mots, 18, NULL) &&
           lexical(mots, 0, NULL) && lexical(refus, 1, NULL) &&
           lexical(refus + 1, 1, NULL);
}

int main(void)
{
    for (unsigned masque = 0; masque < 512; ++masque) {
        FILE *entree = tmpfile(), *sortie = tmpfile();
        bool valide = entree && sortie && verifier(masque, entree, sortie);
        if (entree && fclose(entree)) valide = false;
        if (sortie && fclose(sortie)) valide = false;
        if (!valide) {
            fprintf(stderr, "Échec du graphe %u.\n", masque);
            return 1;
        }
    }
    puts("512 graphes vérifiés, dont le graphe vide refusé.");
    CAS("прилад\trelation\tґанок\r\nґанок\tlié\tоб’єкт", true);
    CAS("a\tr\tb\na\tr\tb\n", true);
    CAS("a\tr\tb\0c", false);
    CAS("a\tr\tb\xff", false);
    CAS("a\tr\tb\xe2\x80", false);
    CAS("a\tr\tb\xe2\x80\xae", false);
    CAS("a\tr\tb\tc", false);
    CAS("a\tr\n", false);
    CAS("a\t\tb\n", false);
    CAS("a\tr\tb\"\n", false);
    CAS("a\tr\tb\\", false);
    CAS("a\tr\tb\n\n", false);
    char liens[257 * 6];
    for (size_t i = 0; i < sizeof liens; i += 6)
        memcpy(liens + i, "a\tr\tb\n", 6);
    if (!essai(liens, sizeof liens - 6, true) ||
        !essai(liens, sizeof liens, false)) return 1;
    char chaine[129 * 10 + 1];
    for (int i = 0; i < 128; ++i)
        if (snprintf(chaine + i * 10, 11, "%03d\tr\t%03d\n", i, i+1) != 10)
            return 1;
    if (!essai(chaine, 127 * 10, true) || !essai(chaine, 128 * 10, false)) return 1;
    char long_mot[101] = "a\tr\t";
    memset(long_mot + 4, 'x', 97);
    if (!essai(long_mot, 100, true) || !essai(long_mot, 101, false)) return 1;
    puts("18 cas de lecture vérifiés.");
    if (!cas_lexicaux()) return 1;
    puts("9 cas de graphe lexical vérifiés.");
    return 0;
}

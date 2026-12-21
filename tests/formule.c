/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "formule.h"
#include "composition.h"
#include <locale.h>
#include <assert.h>
#include <string.h>

/* Vérifier aussi que le compilateur ne publie rien en cas de refus. */
static void verifier(const char *texte, size_t taille, int code,
                     const char *resultat, const char *extrait)
{
    FILE *entree = tmpfile(), *sortie = tmpfile();
    assert(entree && sortie);
    assert(fwrite(texte, 1, taille, entree) == taille);
    rewind(entree);
    int statut = compiler_formule(entree, sortie);
    if (statut != code) fprintf(stderr, "Statut inattendu pour %s\n", texte);
    assert(statut == code);
    rewind(sortie);
    char lean[4096];
    size_t n = fread(lean, 1, sizeof lean, sortie);
    assert(feof(sortie) && n < sizeof lean);
    lean[n] = 0;
    assert(!strstr(lean, "INTRUS"));
    if (code) {
        assert(n == 0);
    } else {
        char preuve[128];
        snprintf(preuve, sizeof preuve, "theorem resultat : solution = %s := by decide +kernel", resultat);
        if (!strstr(lean, preuve)) fprintf(stderr, "Résultat inattendu pour %s\n", texte);
        assert(strstr(lean, preuve));
        if (extrait) assert(strstr(lean, extrait));
    }
    assert(fclose(entree) == 0);
    assert(fclose(sortie) == 0);
}

/* La taille du littéral permet de tester un zéro incorporé. */
#define accepte(s, r, e) verifier(s, sizeof(s)-1, 0, r, e)
#define refuse(s, c) verifier(s, sizeof(s)-1, c, NULL, NULL)

/* Faire varier simultanément la base, le sens et la profondeur du graphe.
   L'oracle de test emploie les coefficients réduits de chaque somme. */
static void composition(const char *texte, int attendu)
{
    FILE *f=tmpfile();
    assert(f);
    int code=composer_recit(texte,strlen(texte),NULL,f);
    if (attendu<0) {
        if (code!=2) fprintf(stderr,"Refus attendu pour %s\n",texte);
        assert(code==2 && !ftell(f));
    } else {
        rewind(f);
        char lean[8192], solution[100];
        size_t n=fread(lean,1,sizeof lean,f);
        assert(n<sizeof lean);
        lean[n]=0;
        snprintf(solution,sizeof solution,"def solution : Rat := ((%d : Rat) / 1)",attendu);
        if (code || !strstr(lean,solution)) fprintf(stderr,"Vérifier %s\n",texte);
        assert(!code && strstr(lean,solution) && strstr(lean,"theorem controle1"));
    }
    assert(!fclose(f));
}

static void variantes(void)
{
    assert(setlocale(LC_CTYPE,"C.UTF-8"));
    for (int a=15;a<20;++a) for (int b=5;b<10;++b) {
        char s[1024];
        snprintf(s,sizeof s,"У саду %d яблунь, на %d груш більше, ніж яблунь. Скільки дерев усього?",a,b);
        composition(s,2*a+b);
        snprintf(s,sizeof s,"У саду %d яблунь, на %d груш менше, ніж яблунь, і втричі більше слив, ніж груш. Скільки дерев загалом?",a,b);
        composition(s,5*a-4*b);
        snprintf(s,sizeof s,"У саду %d яблунь, на %d груш більше, ніж яблунь, а решту дерев складають сливи. Якщо всього %d дерев, скільки слив?",a,b,4*a);
        composition(s,-1);
        snprintf(s,sizeof s,"У саду %d яблунь і на %d груш більше, ніж яблунь. Інші дерева є сливами. Якщо всього %d дерев, скільки слив?",a,b,4*a);
        composition(s,2*a-b);
    }
    composition("Є 19 книг і вдвічі менше зошитів. Скільки предметів разом?",-1);
    composition("Є 15 груш і на 19 менше яблук. Скільки фруктів усього?",-1);
    composition("Є 15 груш і вдвічі більше яблук. Якщо всього 30 фруктів, скільки слив?",-1);
    composition("Є 15 груш і 9 яблук. Бананів вдвічі більше. Скільки фруктів усього?",-1);
    composition("У Юлі 15 груш. Анна має на 5 більше, ніж Олена. Скільки груш разом?",-1);
    composition("Перший важить 17 кг, а другий на 7 метрів більше. Скільки разом?",-1);
    composition("Є 17 груш і на 8 менше яблук. Скільки груш? Скільки фруктів усього?",-1);
    composition("Є 17 груш і на 8 менше яблук. Скільки фруктів усього, якщо з'їсти 5?",-1);
    composition("Є 17 груш і не більше ніж 8 яблук. Скільки фруктів усього?",-1);
    composition("Є 9000000000000000000 груш і втричі більше яблук. Скільки фруктів усього?",-1);
}

int main(void)
{
    variantes();
    accepte("a + b*c\nЄ 4, 5 та 6.", "34", NULL);
    accepte("(a+b)*c\r\n4 5 6", "54", NULL);
    accepte("36 / 3 / 2 - 5 - 2\n", "-1", NULL);
    accepte("-(a-b)*-2\n9 2", "14", NULL);
    accepte("a+b+c\n1,25 0.75 12,000", "12002", "def a : Rat := 5 / 4");
    accepte("a/b\n3/4", "3 / 4", "theorem diviseur");
    accepte("2/(-6)\n", "-1 / 3", NULL);
    accepte("sqrt(25/16)\n", "5 / 4", "theorem racine");
    accepte("sqrt(0)\n", "0", NULL);
    accepte("min(abs(-7), max(1,9/2))\n", "9 / 2", NULL);
    accepte("ceil(-7/3)\n", "-2", "Rat.ceil");
    accepte("floor(-7/3)\n", "-3", "Rat.floor");
    accepte("round(-5/2)\n", "-3", NULL);
    accepte("round(5/2)\n", "3", NULL);

    /* Les deux facteurs réutilisent la même étape du graphe. */
    accepte("(a+b)*(a+b)\n4 5", "81", "etape3 * etape3");
    accepte("a\n2\n#eval INTRUS", "2", NULL);

    accepte("duree(8,2)\n", "4", "theorem seuil");
    accepte("duree(1/4,1/2)\n", "3", "theorem seuil");
    accepte("pgcd(a,b)\n24 18", "6", "Nat.gcd");
    accepte("ppcm(a,b)\n24 18", "72", "Nat.lcm");
    accepte("reste(a,b)\n7 3", "1", "theorem naturels");
    accepte("divise(a,c)+divise(b,c)\n9 11 3", "1", "if ");
    accepte("?egal b+a;x-a;b\n5 7", "12", "theorem substitution");
    refuse("?egal b-a;x-a;b\n5 7", 3);
    refuse("?egal b-a;a;a\n5 7", 3);
    refuse("divise(1,0)\n", 3);
    refuse("reste(5/2,2)\n", 3);
    refuse("pgcd(1,-1)\n", 3);
    refuse("ppcm(2147483647,3)\n", 3);
    refuse("duree(10,1)\n", 3);
    refuse("duree(0,0)\n", 3);
    refuse("1+2", 2);
    refuse("a\n2\0x", 2);
    refuse("a\n2147483648", 2);
    refuse("a\n0.0000000001", 2);
    refuse("b\n4", 3);
    refuse("(1+2\n", 3);
    refuse("max(1)\n", 3);
    refuse("ceil(1,2)\n", 3);
    refuse("1/(a-a)\n4", 3);
    refuse("sqrt(-1)\n", 3);
    refuse("sqrt(1/2)\n", 3);
    refuse("2147483647+1\n", 3);
    refuse("1 #eval INTRUS\n", 3);
    refuse("--------------------------------1\n", 3);
    refuse("?libre a-a\n", 3);
    refuse("?libre a/(b-2)\n4", 3);
    refuse("?libre sqrt(a)\n", 3);
    refuse("?entier 1/0\n", 3);
    refuse("?nul b\n4", 3);
    return 0;
}

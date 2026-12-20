/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etiquettes.h"
#include <ctype.h>
#include <string.h>

/* Un même tableau sert à proposer les mots et à relire les propositions.
   La première forme est le singulier. Seuls les objets ont un pluriel. */
typedef struct {
    const char *lemme;
    const char *fr[2], *en[2];
} Entree;

static const Entree acteurs[] = {
    {"я", {"Moi"}, {"I"}},
    {"перший", {"Premier"}, {"First"}},
    {"другий", {"Deuxième"}, {"Second"}},
    {"третій", {"Troisième"}, {"Third"}},
    {"маша", {"Macha"}, {"Masha"}},
    {"василь", {"Vassyl"}, {"Vasyl"}},
    {"марія", {"Maria"}, {"Maria"}},
    {"іван", {"Ivan"}, {"Ivan"}},
    {"петро", {"Petro"}, {"Petro"}},
    {"петрик", {"Petryk"}, {"Petryk"}},
    {"олена", {"Olena"}, {"Olena"}},
    {"ольга", {"Olha"}, {"Olha"}},
    {"оля", {"Olia"}, {"Olia"}},
    {"андрій", {"Andriï"}, {"Andrii"}},
    {"анна", {"Anna"}, {"Anna"}},
    {"ганна", {"Hanna"}, {"Hanna"}},
    {"софія", {"Sofia"}, {"Sofia"}},
    {"дмитро", {"Dmytro"}, {"Dmytro"}},
    {"максим", {"Maksym"}, {"Maksym"}},
    {"тарас", {"Taras"}, {"Taras"}},
    {"катя", {"Katia"}, {"Katia"}},
    {"катерина", {"Kateryna"}, {"Kateryna"}},
    {"наталія", {"Natalia"}, {"Natalia"}},
    {"настя", {"Nastia"}, {"Nastia"}},
    {"сашко", {"Sachko"}, {"Sashko"}},
    {"саша", {"Sacha"}, {"Sasha"}},
    {"микола", {"Mykola"}, {"Mykola"}},
    {"богдан", {"Bohdan"}, {"Bohdan"}},
    {"оксана", {"Oksana"}, {"Oksana"}},
    {"стіл", {"table"}, {"table"}},
    {"полиця", {"étagère"}, {"shelf"}},
    {"кошик", {"panier"}, {"basket"}},
    {"коробка", {"boîte"}, {"box"}},
    {"сумка", {"sac"}, {"bag"}},
    {"кімната", {"chambre"}, {"room"}},
    {"сад", {"jardin"}, {"garden"}},
    {"школа", {"école"}, {"school"}},
    {"магазин", {"magasin"}, {"shop"}},
    {"клас", {"classe"}, {"classroom"}},
    {"будинок", {"maison"}, {"house"}},
    {"двір", {"cour"}, {"yard"}},
    {0}
};

static const Entree objets[] = {
    {"яблуко", {"pomme", "pommes"}, {"apple", "apples"}},
    {"книга", {"livre", "livres"}, {"book", "books"}},
    {"груша", {"poire", "poires"}, {"pear", "pears"}},
    {"банан", {"banane", "bananes"}, {"banana", "bananas"}},
    {"олівець", {"crayon", "crayons"}, {"pencil", "pencils"}},
    {"цукерка", {"bonbon", "bonbons"}, {"candy", "candies"}},
    {"іграшка", {"jouet", "jouets"}, {"toy", "toys"}},
    {"м'яч", {"ballon", "ballons"}, {"ball", "balls"}},
    {"апельсин", {"orange", "oranges"}, {"orange", "oranges"}},
    {"кіт", {"chat", "chats"}, {"cat", "cats"}},
    {"пес", {"chien", "chiens"}, {"dog", "dogs"}},
    {"ручка", {"stylo", "stylos"}, {"pen", "pens"}},
    {"зошит", {"cahier", "cahiers"}, {"notebook", "notebooks"}},
    {"квітка", {"fleur", "fleurs"}, {"flower", "flowers"}},
    {"монета", {"pièce", "pièces"}, {"coin", "coins"}},
    {"яйце", {"œuf", "œufs"}, {"egg", "eggs"}},
    {"лимон", {"citron", "citrons"}, {"lemon", "lemons"}},
    {"слива", {"prune", "prunes"}, {"plum", "plums"}},
    {"вишня", {"cerise", "cerises"}, {"cherry", "cherries"}},
    {"персик", {"pêche", "pêches"}, {"peach", "peaches"}},
    {"горіх", {"noix", "noix"}, {"nut", "nuts"}},
    {"морква", {"carotte", "carottes"}, {"carrot", "carrots"}},
    {"помідор", {"tomate", "tomates"}, {"tomato", "tomatoes"}},
    {"гриб", {"champignon", "champignons"}, {"mushroom", "mushrooms"}},
    {"дерево", {"arbre", "arbres"}, {"tree", "trees"}},
    {"стілець", {"chaise", "chaises"}, {"chair", "chairs"}},
    {"стіл", {"table", "tables"}, {"table", "tables"}},
    {"коробка", {"boîte", "boîtes"}, {"box", "boxes"}},
    {"вікно", {"fenêtre", "fenêtres"}, {"window", "windows"}},
    {"машина", {"voiture", "voitures"}, {"car", "cars"}},
    {"велосипед", {"vélo", "vélos"}, {"bicycle", "bicycles"}},
    {"кубик", {"cube", "cubes"}, {"cube", "cubes"}},
    {"риба", {"poisson", "poissons"}, {"fish", "fish"}},
    {"птах", {"oiseau", "oiseaux"}, {"bird", "birds"}},
    {"миша", {"souris", "souris"}, {"mouse", "mice"}},
    {0}
};

const char *etiquette(const char *lemme, unsigned langue, bool acteur, unsigned nombre)
{
    if (!lemme || (langue != FR && langue != EN))
        return lemme;
    unsigned pluriel = !acteur && nombre != 1;
    for (const Entree *e = acteur ? acteurs : objets; e->lemme; ++e)
        if (!strcmp(lemme, e->lemme))
            return langue == FR ? e->fr[pluriel] : e->en[pluriel];
    return lemme;
}

/* Seules les initiales des prénoms sont en majuscule ASCII. */
static bool correspond(const char *mot, const char *forme)
{
    return tolower((unsigned char)forme[0]) == (unsigned char)mot[0] &&
           !strcmp(mot + 1, forme + 1);
}

const char *identite(const char *mot, unsigned langue, bool acteur)
{
    if (!mot || !*mot || (langue != FR && langue != EN))
        return mot;
    for (const Entree *e = acteur ? acteurs : objets; e->lemme; ++e) {
        const char *const *formes = langue == FR ? e->fr : e->en;
        if (correspond(mot, formes[0]) || (!acteur && correspond(mot, formes[1])))
            return e->lemme;
    }
    if (acteur) {
        static const struct { const char *nom, *lemme; } variantes[] = {
            {"masha", "маша"}, {"macha", "маша"},
            {"vasyl", "василь"}, {"vassyl", "василь"}, {"vassil", "василь"},
            {"vasil", "василь"}, {"vasiliy", "василь"}, {"vassili", "василь"},
            {"vasily", "василь"}, {"andriy", "андрій"}, {"andrii", "андрій"},
            {"andriï", "андрій"}, {"olga", "ольга"}, {"mariya", "марія"},
            {"sacha", "саша"}, {"sasha", "саша"}, {"sashko", "сашко"},
            {"sachko", "сашко"}, {"katya", "катя"}, {"olya", "оля"}
        };
        for (size_t i = 0; i < sizeof variantes / sizeof *variantes; ++i)
            if (!strcmp(mot, variantes[i].nom))
                return variantes[i].lemme;
    }
    return mot;
}

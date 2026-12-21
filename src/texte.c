/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "texte.h"
#include "entete.h"
#include <stdbool.h>
#include <stdlib.h>
#include <wctype.h>

enum { UNITES = 16000, OCTETS_MAX = 64000 };

/* Lire exactement une valeur scalaire. Refuser les formes trop longues,
   les substituts UTF-16 et les suites incomplètes. Le zéro est un caractère. */
static size_t decoder(const unsigned char *s, size_t reste, unsigned *code)
{
    unsigned c = s[0];
    if (c < 128) {
        *code = c;
        return 1;
    }
    if (c < 0xc2 || c > 0xf4)
        return 0;
    size_t n = c < 0xe0 ? 2 : c < 0xf0 ? 3 : 4;
    if (n > reste) return 0;
    c &= 0x7fu >> n;
    for (size_t i = 1; i < n; ++i) {
        if ((s[i] & 0xc0u) != 0x80u) return 0;
        c = (c << 6) | (s[i] & 63u);
    }
    if ((n == 3 && c < 0x800) || (n == 4 && c < 0x10000) ||
        (c >= 0xd800 && c <= 0xdfff) || c > 0x10ffff)
        return 0;
    *code = c;
    return n;
}

/* Les caractères de liaison ne créent jamais un mot à eux seuls. */
static bool liaison(unsigned c)
{
    return c == 39 || c == 45 || c == 0x2bc || c == 0x2019 ||
           c == 0x2010 || c == 0x2011 || (c >= 0x300 && c <= 0x36f);
}

/* Certains systèmes classent les chiffres non ASCII comme des lettres.
   Chaque zéro de la catégorie décimale Nd (Unicode 17) ouvre dix chiffres. */
static bool chiffre(unsigned c)
{
    static const unsigned zeros[] = {
        0x30, 0x660, 0x6f0, 0x7c0, 0x966, 0x9e6, 0xa66, 0xae6, 0xb66, 0xbe6,
        0xc66, 0xce6, 0xd66, 0xde6, 0xe50, 0xed0, 0xf20, 0x1040, 0x1090, 0x17e0,
        0x1810, 0x1946, 0x19d0, 0x1a80, 0x1a90, 0x1b50, 0x1bb0, 0x1c40, 0x1c50,
        0xa620, 0xa8d0, 0xa900, 0xa9d0, 0xa9f0, 0xaa50, 0xabf0, 0xff10, 0x104a0,
        0x10d30, 0x10d40, 0x11066, 0x110f0, 0x11136, 0x111d0, 0x112f0, 0x11450,
        0x114d0, 0x11650, 0x116c0, 0x116d0, 0x116da, 0x11730, 0x118e0, 0x11950,
        0x11bf0, 0x11c50, 0x11d50, 0x11da0, 0x11de0, 0x11f50, 0x16130, 0x16a60,
        0x16ac0, 0x16b50, 0x16d70, 0x1ccf0, 0x1d7ce, 0x1d7d8, 0x1d7e2, 0x1d7ec,
        0x1d7f6, 0x1e140, 0x1e2f0, 0x1e4f0, 0x1e5f1, 0x1e950, 0x1fbf0
    };
    for (size_t i = 0; i < sizeof zeros / sizeof *zeros && zeros[i] <= c; ++i)
        if (c - zeros[i] < 10) return true;
    return false;
}

static bool lettre(unsigned c)
{
    return !liaison(c) && !chiffre(c) && iswalpha((wint_t)c);
}

/* Aucun caractère de la saisie ne peut fermer le littéral, créer une
   commande, une balise HTML ou modifier le sens de lecture du code. */
static void citer(FILE *f, const unsigned char *s, size_t n, unsigned c)
{
    if (c < 32 || c == '"' || c == '\\' || c == '#' || c == '/' ||
        c == '<' || c == '>' || c == '&' || (c >= 127 && c <= 160) ||
        c == 0xad || c == 0x61c || (c >= 0x200b && c <= 0x200f) ||
        (c >= 0x2028 && c <= 0x202f) || (c >= 0x2060 && c <= 0x206f) ||
        c == 0xfeff)
        fprintf(f, "\\u%04x", c);
    else
        fwrite(s, 1, n, f);
}

/* Pour l'alphabet, garder une seule occurrence de chaque lettre.
   La carte des caractères utilise un bit par valeur Unicode possible. */
static void litteral(FILE *f, const unsigned char *texte, size_t taille,
                     unsigned char *vus, bool (*retenir)(unsigned))
{
    fputc('"', f);
    for (size_t i = 0; i < taille;) {
        unsigned c = 0;
        size_t n = decoder(texte + i, taille - i, &c);
        if (!retenir) {
            citer(f, texte + i, n, c);
        } else if (retenir(c) && !(vus[c / 8] & (1u << (c % 8)))) {
            vus[c / 8] |= (unsigned char)(1u << (c % 8));
            citer(f, texte + i, n, c);
        }
        i += n;
    }
    fputc('"', f);
}

/* Écrire un littéral Lean protégé, y compris pour un texte sur plusieurs lignes. */
bool citer_texte(FILE *sortie, const char *texte, size_t taille)
{
    const unsigned char *s = (const unsigned char *)texte;
    for (size_t i = 0; i < taille;) {
        unsigned c;
        size_t n = decoder(s + i, taille - i, &c);
        if (!n) return false;
        i += n;
    }
    litteral(sortie, s, taille, NULL, NULL);
    return true;
}

int produire_texte(FILE *sortie, const char *texte, size_t taille, bool compter)
{
    if (!sortie || !texte || !taille || taille > OCTETS_MAX)
        return 2;
    const unsigned char *s = (const unsigned char *)texte;
    unsigned mots = 0, unites = 0;
    bool dans_mot = false;
    for (size_t i = 0; i < taille;) {
        unsigned c;
        size_t n = decoder(s + i, taille - i, &c);
        if (!n) return 2;
        unites += c > 0xffff ? 2u : 1u;
        if (unites > UNITES) return 2;
        if (lettre(c)) {
            if (!dans_mot) ++mots;
            dans_mot = true;
        } else if (!liaison(c)) {
            dans_mot = false;
        }
        i += n;
    }
    unsigned char *vus = calloc(0x110000 / 8, 1);
    if (!vus) return 5;
    fputs(ENTETE_LEAN "import Std\n\nnamespace Texte\n\n"
          "-- Texte intégral, sans normalisation ni suppression de caractères.\n"
          "def original : String := ", sortie);
    litteral(sortie, s, taille, NULL, NULL);
    fputs("\n\n-- Lettres et chiffres reconnus par le lecteur C dans ce texte.\n"
          "def lettres : Std.HashSet Char := Std.HashSet.ofList ", sortie);
    litteral(sortie, s, taille, vus, lettre);
    fputs(".toList\ndef chiffres : Std.HashSet Char := Std.HashSet.ofList ", sortie);
    litteral(sortie, s, taille, vus, chiffre);
    free(vus);
    fputs(".toList\n\n"
          "inductive Nature where\n"
          "  | mot | nombre | separateur\n"
          "  deriving BEq\n\n"
          "structure Segment where\n"
          "  nature : Nature\n"
          "  contenu : List Char\n\n"
          "-- Une apostrophe, un tiret ou un accent peut relier deux lettres.\n"
          "def liaison (c : Char) : Bool :=\n"
          "  let n := c.toNat\n"
          "  [39, 45, 0x2bc, 0x2019, 0x2010, 0x2011].contains n || (0x300 <= n && n <= 0x36f)\n\n"
          "def classer (c : Char) (suite : List Segment) : Nature :=\n"
          "  if chiffres.contains c then .nombre\n"
          "  else if lettres.contains c then .mot\n"
          "  else if liaison c && suite.head?.any (fun s => s.nature == Nature.mot) then .mot\n"
          "  else .separateur\n\n"
          "-- Construire les segments de droite à gauche, sans perdre les séparateurs.\n"
          "def ajouter (c : Char) (suite : List Segment) : List Segment :=\n"
          "  let k := classer c suite\n"
          "  match suite with\n"
          "  | [] => [⟨k, [c]⟩]\n"
          "  | s :: reste =>\n"
          "    if k == s.nature then ⟨k, c :: s.contenu⟩ :: reste\n"
          "    else ⟨k, [c]⟩ :: s :: reste\n\n"
          "def reunir (segs : List Segment) := segs.flatMap Segment.contenu\n\n"
          "theorem ajout (c : Char) (ss : List Segment) :\n"
          "    reunir (ajouter c ss) = c :: reunir ss := by\n"
          "  cases ss with\n"
          "  | nil => rfl\n"
          "  | cons s ss =>\n"
          "    unfold ajouter\n"
          "    dsimp only\n"
          "    split <;> simp [reunir]\n\n"
          "theorem intact (cs : List Char) : reunir (cs.foldr ajouter []) = cs := by\n"
          "  induction cs with\n"
          "  | nil => rfl\n"
          "  | cons c cs h => rw [List.foldr_cons, ajout, h]\n\n"
          "def segments := original.toList.foldr ajouter []\n\n"
          "theorem restitution : String.ofList (reunir segments) = original := by\n"
          "  unfold segments\n"
          "  rw [intact, String.ofList_toList]\n\n", sortie);
    if (!compter) {
        fputs("end Texte\n", sortie);
        return ferror(sortie) ? 5 : 0;
    }
    fprintf(sortie, "def nombreMots : Nat := %u\n\n", mots);
    fputs("-- Compter à nouveau les mots et contrôler la valeur annoncée.\n"
          "#eval do\n"
          "  let n := segments.countP (fun (s : Segment) => s.nature == Nature.mot)\n"
          "  if n != nombreMots then throw (IO.userError \"Nombre de mots incohérent.\")\n"
          "  IO.println n\n\nend Texte\n", sortie);
    return ferror(sortie) ? 5 : 0;
}

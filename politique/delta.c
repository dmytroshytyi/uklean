/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "delta.h"

bool accepte(const Politique *p, unsigned ttl, unsigned longueur)
{
    return ttl>=p->ttl_min && ttl<=p->ttl_max &&
           longueur>=p->longueur_min && longueur<=p->longueur_max;
}

typedef struct {
    unsigned ttl, longueur;
    bool existe;
} Temoin;

/* Chercher le premier couple accepté par a et refusé par b.
   Sur la première ligne de a, commencer à la longueur minimale.
   Si b couvre toute cette ligne, seule sa borne de TTL peut être franchie. */
static Temoin exclusif(const Politique *a, const Politique *b)
{
    if (!accepte(b,a->ttl_min,a->longueur_min))
        return (Temoin){a->ttl_min,a->longueur_min,true};
    if (b->longueur_max<a->longueur_max)
        return (Temoin){a->ttl_min,b->longueur_max+1,true};
    if (b->ttl_max<a->ttl_max)
        return (Temoin){b->ttl_max+1,a->longueur_min,true};
    return (Temoin){0};
}

static Temoin premier(Temoin a, Temoin b)
{
    if (!a.existe) return b;
    if (!b.existe || a.ttl<b.ttl || (a.ttl==b.ttl && a.longueur<b.longueur)) return a;
    return b;
}

bool separer_politiques(const Politique *a, const Politique *b,
                        unsigned *ttl, unsigned *longueur)
{
    if (!a || !b || !ttl || !longueur) return false;
    Temoin t=premier(exclusif(a,b),exclusif(b,a));
    if (!t.existe) return false;
    *ttl=t.ttl;
    *longueur=t.longueur;
    return true;
}

/* Lean vérifie à la fois le témoin et sa minimalité sur tous les couples. */
static void minimum(FILE *s, const char *nom, const char *critere,
                    const char *definitions, Temoin t)
{
    fprintf(s,"\ndef %s : Nat × Nat := (%u, %u)\n"
              "theorem minimum_%s : premier (%s) %s := by\n"
              "  dsimp only [premier, %s, %s, accepte, v1, v2]\n"
              "  constructor\n"
              "  · omega\n"
              "  · intro x y h\n"
              "    omega\n",
            nom,t.ttl,t.longueur,nom,critere,nom,nom,definitions);
}

static void direction(FILE *s, unsigned i, unsigned j, Temoin t)
{
    if (!t.existe) {
        fprintf(s,"\ntheorem sens%u%u : inclusion v%u v%u := by\n"
                  "  intro ttl longueur\n"
                  "  dsimp only [accepte, v1, v2]\n"
                  "  omega\n",i,j,i,j);
        return;
    }
    const char *nom=i==1?"seulV1":"seulV2";
    minimum(s,nom,i==1?"exclusif v1 v2":"exclusif v2 v1","exclusif",t);
    fprintf(s,"theorem sens%u%u : ¬ inclusion v%u v%u := by\n"
              "  intro h\n"
              "  have preuve := minimum_%s.1\n"
              "  exact preuve.2 (h _ _ preuve.1)\n"
              "#eval IO.println s!\"Accepté uniquement par v%u. TTL {%s.1}, longueur {%s.2}.\"\n",
            i,j,i,j,nom,i,nom,nom);
}

void ecrire_delta(FILE *s, const Politique *a, const Politique *b)
{
    Temoin x=exclusif(a,b), y=exclusif(b,a);
    fputs("\nnamespace Delta\n\n"
          "-- Une politique plus restrictive accepte un sous-ensemble des couples.\n"
          "def inclusion (a b : Politique) : Prop :=\n"
          "  ∀ t l : Nat, accepte a t l → accepte b t l\n\n"
          "def exclusif (a b : Politique) (t l : Nat) : Prop :=\n"
          "  accepte a t l ∧ ¬ accepte b t l\n\n"
          "-- Comparer les TTL, puis les longueurs en cas d'égalité.\n"
          "def premier (p : Nat → Nat → Prop) (w : Nat × Nat) : Prop :=\n"
          "  p w.1 w.2 ∧ ∀ x y, p x y → w.1 < x ∨ (w.1 = x ∧ w.2 ≤ y)\n",s);
    direction(s,1,2,x);
    direction(s,2,1,y);
    if (!x.existe && !y.existe) {
        fputs("\ntheorem equivalence (t l : Nat) : accepte v1 t l ↔ accepte v2 t l :=\n"
              "  ⟨sens12 t l, sens21 t l⟩\n"
              "#eval IO.println \"Politiques équivalentes.\"\n",s);
    } else {
        if (x.existe && y.existe)
            fputs("\ntheorem incomparables : ¬ inclusion v1 v2 ∧ ¬ inclusion v2 v1 :=\n"
                  "  ⟨sens12, sens21⟩\n"
                  "#eval IO.println \"Politiques incomparables.\"\n",s);
        else {
            unsigned i=x.existe?2:1, j=3-i;
            fprintf(s,"\ntheorem raffinementStrict : inclusion v%u v%u ∧ ¬ inclusion v%u v%u :=\n"
                      "  ⟨sens%u%u, sens%u%u⟩\n"
                      "#eval IO.println \"v%u est un raffinement strict de v%u.\"\n",
                    i,j,j,i,i,j,j,i,i,j);
        }
        fputs("\ndef ecart (t l : Nat) : Prop := exclusif v1 v2 t l ∨ exclusif v2 v1 t l\n",s);
        minimum(s,"temoin","ecart","ecart, exclusif",premier(x,y));
        fputs("#eval IO.println s!\"Premier écart. TTL {temoin.1}, longueur {temoin.2}.\"\n",s);
    }
    fputs("\nend Delta\n",s);
}

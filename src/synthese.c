/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "scene.h"
#include "prose.h"
#include "faits.h"
#include "trajets.h"
#include "noms.h"
#include <string.h>

/* Une contrainte fixe soit toute la quantité demandée, soit un sous-total.
   Une observation éloignée de la cible ne fournit pas son effectif. */
typedef struct {
    unsigned minimum, marge;
    bool ouvert, separe;
} Domaine;

static bool distincts(const char *x, const char *y)
{
    return (nom_vesum(x,'a',NULL) && nom_vesum(y,'o',NULL)) ||
           (nom_vesum(x,'o',NULL) && nom_vesum(y,'a',NULL));
}

/* Les catégories sont des étiquettes. Aucune relation de synonymie
   ou d'inclusion entre deux noms distincts n'est supposée. */
static bool projeter(const Faits *f, Domaine *d)
{
    const FaitLu *q=&f->cible;
    bool exact=false, partie=false, meme_lieu=false;
    d->separe=true;
    for (unsigned i=0;i<f->n;++i) {
        const FaitLu *x=&f->donnees[i];
        if (strcmp(x->lieu,q->lieu)) continue;
        meme_lieu=true;
        if (strcmp(x->objet,q->objet)) {
            if (!distincts(x->objet,q->objet)) d->separe=false;
            continue;
        }
        d->separe=false;
        if (!strcmp(x->attribut,q->attribut)) {
            if (exact) return false;
            exact=true;
            d->minimum+=x->valeur;
        } else if (!*x->attribut) {
            /* Un qualificatif restreint une population déjà dénombrée. */
            if (partie) return false;
            partie=true;
            d->marge=x->valeur;
        } else if (!*q->attribut) {
            for (unsigned j=0;j<i;++j)
                if (!strcmp(f->donnees[j].objet,x->objet) &&
                    !strcmp(f->donnees[j].attribut,x->attribut)) return false;
            partie=true;
            d->minimum+=x->valeur;
        }
    }
    if (exact && partie) return false;
    d->separe=d->separe && meme_lieu;
    d->ouvert=!exact && !f->ferme && !(partie && *q->attribut);
    return true;
}

/* Le résultat peut dépendre d'une quantité libre. Dans ce cas, produire
   deux réalisations et prouver qu'elles satisfont les mêmes observations. */
static int prouver(const Faits *f, const Domaine *d, FILE *s)
{
    bool variable=d->ouvert || d->marge;
    const char *espace=variable?"Variable":"Effectif";
    fprintf(s,"-- Author : Dmytro Shytyi , date 21:12:2026\nimport Std\n\nnamespace %s\n\n"
              "-- Chaque groupe cité donne une contrainte sur son effectif.\n"
              "structure Monde where\n",espace);
    for (unsigned i=0;i<f->n;++i) {
        const FaitLu *x=&f->donnees[i];
        fprintf(s,"  n%u : Nat -- %s, %s %s\n",i+1,x->lieu,x->objet,x->attribut);
    }
    fprintf(s,"  supplement : Nat\n\n-- Cible dans le modèle par étiquettes, %s, %s %s\n"
              "def contraintes (m : Monde) : Prop :=\n",f->cible.lieu,f->cible.objet,f->cible.attribut);
    for (unsigned i=0;i<f->n;++i)
        fprintf(s,"  m.n%u = %u ∧\n",i+1,f->donnees[i].valeur);
    if (d->ouvert) fputs("  True\n",s);
    else fprintf(s,"  m.supplement ≤ %u\n",d->marge);
    fputs("\ndef retenir (m : Monde) : Nat :=\n  m.supplement",s);
    for (unsigned i=0;i<f->n;++i) {
        const FaitLu *x=&f->donnees[i];
        if (!strcmp(x->lieu,f->cible.lieu) && !strcmp(x->objet,f->cible.objet) &&
            (!*f->cible.attribut || !strcmp(x->attribut,f->cible.attribut)))
            fprintf(s," + m.n%u",i+1);
    }
    fputs("\n\ndef realiser (k : Nat) : Monde := ⟨",s);
    for (unsigned i=0;i<f->n;++i) fprintf(s,"%u, ",f->donnees[i].valeur);
    fputs("k⟩\n\ntheorem compatible : contraintes (realiser 0) := by\n"
          "  simp [contraintes, realiser]\n",s);
    if (variable) {
        fputs("theorem autre : contraintes (realiser 1) := by\n"
              "  simp [contraintes, realiser]\n"
              "theorem nonUnicite : retenir (realiser 0) ≠ retenir (realiser 1) := by decide +kernel\n",s);
        if (d->ouvert)
            fprintf(s,"theorem libre (k : Nat) : contraintes (realiser k) ∧ retenir (realiser k) = %u + k := by\n"
                      "  simp [contraintes, realiser, retenir]\n  <;> omega\n",d->minimum);
        fputs("#eval retenir (realiser 0)\n#eval retenir (realiser 1)\n",s);
    } else {
        fprintf(s,"theorem unique (m : Monde) (h : contraintes m) : retenir m = %u := by\n"
                  "  unfold contraintes at h\n  unfold retenir\n  omega\n"
                  "#eval retenir (realiser 0)\n",d->minimum);
    }
    fprintf(s,"end %s\n",espace);
    return ferror(s)?5:0;
}

/* Le mouvement ne concerne que la population citée. Si le lieu manque
   dans la question, présenter les trois projections sans en choisir une. */
static int mouvement(const Trajet *t, Ligne *f, FILE *s)
{
    unsigned initial=t->stock ? t->initial : t->nombre;
    snprintf(f->texte,sizeof f->texte,"?trajet %u %u %u %u",
             (unsigned)t->cible,t->stock,initial,t->nombre);
    if (!s) return 0;
    fprintf(s,"-- Author : Dmytro Shytyi , date 21:12:2026\nimport Std\n\n"
              "namespace Trajet\n\n"
              "-- Population citée, %s. Action, %s.\n"
              "-- Départ %s\n-- Arrivée %s\n"
              "structure Etat where\n  origine : Nat\n  destination : Nat\n"
              "  deriving DecidableEq\n\n"
              "def transferer (a : Etat) (n : Nat) : Option Etat :=\n"
              "  if n ≤ a.origine then some ⟨a.origine - n, a.destination + n⟩ else none\n\n"
              "theorem conservation (a b : Etat) (n : Nat) (h : transferer a n = some b) :\n"
              "    b.origine + b.destination = a.origine + a.destination := by\n"
              "  unfold transferer at h\n"
              "  split at h\n"
              "  · injection h with e\n    subst b\n    dsimp\n    omega\n"
              "  · contradiction\n\n"
              "-- Seul le groupe suivi est compté. On ignore les autres occupants.\n"
              "def avant : Etat := ⟨%u, 0⟩\n"
              "def apres : Etat := ⟨%u, %u⟩\n"
              "theorem trace : transferer avant %u = some apres := by decide +kernel\n"
              "def depart := apres.origine\n"
              "def arrivee := apres.destination\n"
              "def total := depart + arrivee\n"
              "theorem bilan : total = avant.origine + avant.destination :=\n"
              "  conservation avant apres %u trace\n\n",
            t->objet,t->verbe,t->source,t->but,initial,initial-t->nombre,
            t->nombre,t->nombre,t->nombre);
    if (!t->cible || t->cible==DEPART) fputs("#eval depart\n",s);
    if (!t->cible || t->cible==ARRIVEE) fputs("#eval arrivee\n",s);
    if (!t->cible || t->cible==GLOBAL) fputs("#eval total\n",s);
    fputs("end Trajet\n",s);
    return ferror(s)?5:0;
}

static int construire(const char *texte, size_t taille, Ligne *f, FILE *sortie)
{
    Trajet t={0};
    int code=lire_trajet(texte,taille,&t);
    if (!code) return mouvement(&t,f,sortie);
    if (code==3) {
        /* Le déplacement seul ne fixe pas toutes ses conséquences. */
        strcpy(f->texte,"?discours");
        return 0;
    }
    if (code!=2) return code;
    int lecture=scene(texte,taille,f,sortie);
    if (lecture!=2) return lecture;
    Faits faits={0};
    code=lire_faits(texte,taille,&faits);
    if (code) return code;
    Domaine d={0};
    if (!projeter(&faits,&d)) return 3;
    snprintf(f->texte,sizeof f->texte,"?effectif %u %u %u %u",d.minimum,d.marge,d.ouvert,d.separe);
    return sortie ? prouver(&faits,&d,sortie) : 0;
}

int proposer_loi(const char *texte, size_t taille, Ligne *formule)
{
    return induire(texte,taille,formule,NULL);
}

int synthetiser(const char *texte, size_t taille, Ligne *formule)
{
    return construire(texte,taille,formule,NULL);
}

int emettre_synthese(const char *formule, const char *texte, FILE *sortie)
{
    Ligne f={0};
    size_t taille=strlen(texte);
    if (taille>=LIGNE || memchr(texte,'#',taille)) return 3;
    int (*generer)(const char *,size_t,Ligne *,FILE *) =
        !strncmp(formule,"?synthese ",10) ? induire : construire;
    if (generer(texte,taille,&f,NULL) || strcmp(f.texte,formule)) return 3;
    return generer(texte,taille,&f,sortie);
}

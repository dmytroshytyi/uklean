/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "relations_interne.h"

static const unsigned char modele[] = {
#include "relations.inc"
};

static const unsigned char module_choix[] = {
#include "choix.inc"
};

/* Réserver le module de comparaison aux tâches qui peuvent en avoir
   besoin. Une longue preuve à une seule question garde sa taille usuelle. */
static bool collectif(const Relations *r)
{
    unsigned n = 0;
    for (unsigned i = 0; i < r->total; ++i) {
        const Reponse *a = &r->reponses[i];
        if (!a->liens.n && a->oui != FAITS && a->non != FAITS) return true;
        if (r->n < ENONCES && ouverte(r, i) && ++n == 2) return true;
    }
    return false;
}

/* Le lecteur limite les symboles aux lettres, chiffres et liaisons internes.
   Les noms des théorèmes ne dépendent que des indices du graphe. */
static void motif(FILE *s, const Motif *m)
{
    fprintf(s, "⟨%s, [", m->negatif ? "true" : "false");
    for (unsigned i = 0; i < m->n; ++i)
        fprintf(s, "%s\"%s\"", i ? ", " : "", m->mots[i]);
    fputs("]⟩", s);
}

static void liens(FILE *s, const Liens *e)
{
    fputc('[', s);
    for (unsigned i = 0; i < e->n; ++i)
        fprintf(s, "%s(\"%s\", \"%s\")", i ? ", " : "", e->noms[i], e->valeurs[i]);
    fputc(']', s);
}

static void phrase(FILE *s, const PhraseRelation *p)
{
    fputs("⟨[", s);
    for (unsigned j = 0; j < p->n; ++j) {
        if (j) fputs(", ", s);
        motif(s, &p->conditions[j]);
    }
    fputs("], ", s);
    motif(s, &p->conclusion);
    fprintf(s, ", %s⟩", p->question ? "true" : "false");
}

static void programme(FILE *s, const Relations *r)
{
    fputs("\nnamespace Relations\n", s);
    /* Une longue série de preuves peut épuiser la mémoire si Lean
       conserve leurs tâches en parallèle. Le réglage reste local. */
    if (r->n >= 64) fputs("set_option Elab.async false\n", s);
    fputs("\ndef programme : List Phrase := [\n", s);
    for (unsigned i = 0; i < r->n; ++i) {
        const PhraseRelation *p = &r->phrases[i];
        if (i) fputs(",\n", s);
        fputs("  ", s);
        phrase(s, p);
    }
    fprintf(s, "\n]\n\ndef deductions := calcul programme %u\n", r->tours);
}

/* Vérifier chaque témoin sous l'hypothèse explicite que le modèle respecte
   les règles. Pour chaque prémisse, le noyau recalcule la substitution. */
static bool prouver(FILE *s, const Relations *r, unsigned i)
{
    const EtapeRelation *t = &r->etapes[i];
    const PhraseRelation *p = &r->phrases[t->phrase];
    Liens e = {0};
    unsigned tailles[CONDITIONS];
    for (unsigned j = 0; j < p->n; ++j) {
        if (t->appuis[j] >= i || !lier_mots(&p->conditions[j], &r->etapes[t->appuis[j]].fait, &e))
            return false;
        tailles[j] = e.n;
    }
    fprintf(s, "\ntheorem etape%u {v : Motif → Prop} (h : respecte v programme) : v ", i + 1);
    motif(s, &t->fait);
    /* Nommer la phrase pour éviter de redéplier le programme à
       chaque vérification de prémisse. L'indice est vérifié par réduction. */
    fputs(" :=\n  h ", s);
    phrase(s, p);
    fprintf(s, " (List.mem_of_getElem? (i := %u) rfl) rfl ", t->phrase);
    liens(s, &e);
    for (unsigned j = 0; j < p->n; ++j) {
        e.n = tailles[j];
        fputs("\n    (.suite (d := ", s);
        liens(s, &e);
        fprintf(s, ") (etape%u h) (by decide +kernel)", t->appuis[j] + 1);
    }
    fputs(" (.fin _)", s);
    for (unsigned j = 0; j < p->n; ++j) fputc(')', s);
    fputc('\n', s);
    return true;
}

/* Remonter le graphe en ordre inverse, sans récursion sur la pile Wasm.
   Un conflit demande un justificatif pour chacun des deux signes. */
static void appuis(FILE *s, const Relations *r, unsigned k, bool *utiles)
{
    const Reponse *a = &r->reponses[k];
    fprintf(s, "-- Question relation %u %u\n", k + 1, a->question + 1);
    if (a->liens.n) fprintf(s, "-- Candidat %u %u\n", k + 1, a->question + 1);
    if (a->oui == FAITS && a->non == FAITS) return;
    bool vus[FAITS] = {0}, phrases[ENONCES] = {0};
    if (a->oui != FAITS) vus[a->oui] = true;
    if (a->non != FAITS) vus[a->non] = true;
    for (unsigned i = r->faits; i-- > 0;) {
        if (!vus[i]) continue;
        utiles[i] = true;
        const EtapeRelation *t = &r->etapes[i];
        phrases[t->phrase] = true;
        for (unsigned j = 0; j < r->phrases[t->phrase].n; ++j) vus[t->appuis[j]] = true;
    }
    fprintf(s, "-- Appui %u", k + 1);
    for (unsigned i = 0; i < r->n; ++i) if (phrases[i]) fprintf(s, " %u", i + 1);
    fputc('\n', s);
    if (a->oui != FAITS) fprintf(s, "-- Réponse %u pour etape%u\n", k + 1, a->oui + 1);
    if (a->non != FAITS) fprintf(s, "-- Réponse %u contre etape%u\n", k + 1, a->non + 1);
}

static void statut(FILE *s, const Relations *r)
{
    if (!r->total) fputs("description", s);
    for (unsigned i = 0; i < r->total; ++i) {
        const Reponse *a = &r->reponses[i];
        if (i) fputs(" / ", s);
        for (unsigned j = 0; j < a->liens.n; ++j)
            fprintf(s, "%s%s→%s", j ? ", " : "", a->liens.noms[j], a->liens.valeurs[j]);
        if (a->liens.n) fputs(" = ", s);
        bool oui = a->oui != FAITS, non = a->non != FAITS;
        fputs(oui ? (non ? "conflit" : "affirmé") : (non ? "nié" : "ouvert"), s);
    }
}

static void mots(FILE *s, const Motif *m)
{
    if (m->negatif) fputs("не ", s);
    for (unsigned i = 0; i < m->n; ++i) fprintf(s, "%s%s", i ? " " : "", m->mots[i]);
}

void ecrire_libelle(FILE *s, const PhraseRelation *p)
{
    if (p->n) {
        fputs("Якщо ", s);
        for (unsigned i = 0; i < p->n; ++i) {
            if (i) fputs(" і ", s);
            mots(s, &p->conditions[i]);
        }
        fputs(", то ", s);
    }
    mots(s, &p->conclusion);
    fputc('.', s);
}

void ecrire_regle(FILE *s, const PhraseRelation *p)
{
    ecrire_libelle(s, p);
    fputc('\n', s);
}

static void seul(FILE *s, const Solution *solution, unsigned numero, const char *statut_prevu)
{
    const Relations *r = solution->modele;
    unsigned question = solution->question;
    const PhraseRelation *p = &r->phrases[r->n - 1];
    SourceRelation source = solution->sources[0];
    const char *controle = "essaiValide", *nom = "Hypothèse";
    unsigned indice = source.indice;
    if (source.origine == LACUNE) {
        controle = "faitValide";
        nom = "Lacune";
    } else if (source.origine == ANALOGIE || source.origine == TRANSFERT) {
        controle = source.apprise ? "projectionValide" : "analogieValide";
        nom = source.apprise ? "Transfert" : "Analogie";
        if (source.apprise) {
            fprintf(s, "\n-- Modèle %u 1 ", numero);
            ecrire_regle(s, source.apprise);
        }
        const Motif *a = &r->phrases[source.carte].conclusion;
        fprintf(s, "\n-- Domaines %u %s %s", numero, a->mots[1], a->mots[3]);
    }
    fprintf(s, "\n-- %s %u %u %s ", nom, question + 1,
            indice + (source.origine == ANALOGIE || source.origine == LACUNE), statut_prevu);
    ecrire_regle(s, p);
    fprintf(s, "namespace Essai%u\n\ndef regle : Phrase := ", numero);
    phrase(s, p);
    fprintf(s, "\ndef programme := Relations.programme ++ [regle]\n"
               "def apres := calcul programme %u\n"
               "def valide := %s Relations.programme Relations.deductions regle apres %u %u ",
            r->tours, controle, question, indice);
    if (source.origine == ANALOGIE) fprintf(s, "%u ", source.carte);
    if (source.apprise) {
        fprintf(s, "%u %u ", source.carte, source.tours);
        phrase(s, source.apprise);
        fputc(' ', s);
    }
    fprintf(s, "\"%s\"\n", statut_prevu);
}

static void origine(FILE *s, SourceRelation source)
{
    switch (source.origine) {
    case INDUCTION: fprintf(s, ".induction %u", source.indice); break;
    case ANALOGIE: fprintf(s, ".analogie %u %u", source.indice, source.carte); break;
    case LACUNE: fputs(".lacune", s); break;
    case TRANSFERT:
        fputs(".transfert ", s);
        phrase(s, source.apprise);
        fprintf(s, " %u %u %u", source.indice, source.carte, source.tours);
        break;
    }
}

void ecrire_option(FILE *s, const PropositionRelation *p)
{
    fputc('(', s);
    phrase(s, &p->phrase);
    fputs(", ", s);
    origine(s, p->source);
    fputc(')', s);
}

static void ensemble(FILE *s, const Solution *a, unsigned numero, const char *statut_prevu)
{
    const Relations *r = a->modele;
    unsigned base = r->n - a->taille;
    fprintf(s, "\n-- Composition %u %u %u %s\n", numero, a->question + 1, a->taille, statut_prevu);
    for (unsigned j = 0; j < a->taille; ++j) {
        SourceRelation source = a->sources[j];
        const char *genre = source.origine == INDUCTION ? "induction" :
                            source.origine == ANALOGIE ? "analogie" :
                            source.origine == TRANSFERT ? "transfert" : "lacune";
        if (source.apprise) {
            fprintf(s, "-- Modèle %u %u ", numero, j + 1);
            ecrire_regle(s, source.apprise);
        }
        fprintf(s, "-- Élément %u %s %u ", numero, genre, source.indice + (source.origine == ANALOGIE));
        ecrire_regle(s, &r->phrases[base + j]);
    }
    fprintf(s, "namespace Essai%u\n\ndef ajouts : List Phrase := [", numero);
    for (unsigned j = 0; j < a->taille; ++j) {
        if (j) fputs(", ", s);
        phrase(s, &r->phrases[base + j]);
    }
    fprintf(s, "]\ndef programme := Relations.programme ++ ajouts\n"
               "def apres := calcul programme %u\n"
               "def valide := compositionValide Relations.programme Relations.deductions"
               " ajouts apres %u \"%s\"\n  [", r->tours, a->question, statut_prevu);
    for (unsigned j = 0; j < a->taille; ++j) {
        if (j) fputs(", ", s);
        origine(s, a->sources[j]);
    }
    fputs("] [", s);
    for (unsigned j = 0; j < a->taille; ++j)
        fprintf(s, "%s%u", j ? ", " : "", a->retraits[j]);
    fputs("]\n", s);
}

/* Le numéro de phrase renvoie au texte initial suivi des ajouts affichés.
   Chaque ligne reprend exactement les prémisses utilisées par le théorème. */
static void expliquer(FILE *s, const Relations *r, unsigned numero, unsigned indice)
{
    const EtapeRelation *t = &r->etapes[indice];
    const PhraseRelation *p = &r->phrases[t->phrase];
    fprintf(s, "-- Déduction %u %u %u", numero, indice + 1, t->phrase + 1);
    for (unsigned i = 0; i < p->n; ++i) fprintf(s, " %u", t->appuis[i] + 1);
    fputs(" | ", s);
    mots(s, &t->fait);
    fputc('\n', s);
}

int emettre_hypothese(FILE *s, const Solution *solution, unsigned numero)
{
    const Relations *r = solution->modele;
    unsigned question = solution->question, fait = solution->fait;
    const Motif *but = &r->etapes[fait].fait;
    const char *statut_prevu = but->negatif == r->phrases[question].conclusion.negatif ?
                              "affirmé" : "nié";
    if (solution->taille == 1) seul(s, solution, numero, statut_prevu);
    else ensemble(s, solution, numero, statut_prevu);
    bool utiles[FAITS] = {0};
    utiles[fait] = true;
    for (unsigned i = fait + 1; i-- > 0;) {
        if (!utiles[i]) continue;
        const EtapeRelation *t = &r->etapes[i];
        for (unsigned j = 0; j < r->phrases[t->phrase].n; ++j) utiles[t->appuis[j]] = true;
    }
    for (unsigned i = 0; i <= fait; ++i) {
        if (!utiles[i]) continue;
        expliquer(s, r, numero, i);
        if (!prouver(s, r, i)) return 5;
    }
    fprintf(s, "\ntheorem siHypothese {v : Motif → Prop} (texte : respecte v Relations.programme)\n"
               "    (supposition : respecte v %s) : v ", solution->taille == 1 ? "[regle]" : "ajouts");
    motif(s, but);
    fprintf(s, " := by\n"
               "  apply etape%u\n"
               "  intro p hp\n"
               "  rcases List.mem_append.mp hp with origine | ajoutee\n"
               "  · exact texte p origine\n"
               "  · exact supposition p ajoutee\n\nend Essai%u\n", fait + 1, numero);
    return ferror(s) ? 5 : 0;
}

/* Deux scénarios opposés peuvent justifier le même résultat. Le théorème
   conserve l'alternative en hypothèse, même si les deux preuves existent. */
static void par_cas(FILE *s, const Exploration *e)
{
    for (unsigned i = 0; i < e->nombre; ++i) for (unsigned j = i + 1; j < e->nombre; ++j) {
        const Solution *a = &e->solutions[i], *b = &e->solutions[j];
        if (a->question != b->question || a->taille != 1 || b->taille != 1 ||
            a->sources[0].origine != LACUNE || b->sources[0].origine != LACUNE) continue;
        const Motif *but = &a->modele->etapes[a->fait].fait;
        if (!meme_motif(but, &b->modele->etapes[b->fait].fait)) continue;
        Motif m = a->modele->phrases[e->base->n].conclusion;
        m.negatif = !m.negatif;
        if (!meme_motif(&m, &b->modele->phrases[e->base->n].conclusion)) continue;
        m.negatif = false;
        fprintf(s, "\n-- Cas %u %u %u ", i + 1, j + 1, a->question + 1);
        mots(s, &m);
        fprintf(s, "\ntheorem parCas%u_%u {v : Motif → Prop} (texte : respecte v programme)\n"
                   "    (couverture : v Essai%u.regle.conclusion ∨ v (contraire Essai%u.regle.conclusion)) : v ",
                i + 1, j + 1, i + 1, i + 1);
        motif(s, but);
        fprintf(s, " := by\n  rcases couverture with h | h\n"
                   "  · exact Essai%u.siHypothese texte (duFait h)\n"
                   "  · exact Essai%u.siHypothese texte (duFait h)\n", i + 1, j + 1);
    }
}

static bool demandee(const Relations *r, Motif m)
{
    for (unsigned i = 0; i < r->n; ++i) {
        const PhraseRelation *p = &r->phrases[i];
        m.negatif = p->conclusion.negatif;
        if (p->question && meme_motif(&m, &p->conclusion)) return true;
    }
    return false;
}

/* Préférer des prédictions opposées, puis la question la plus courte.
   Une absence de prédiction est distincte d'une prédiction négative. */
void distinguer(FILE *s, const Exploration *e)
{
    if (!e->nombre) return;
    par_cas(s, e);
    const char *const noms[] = {"ouvert", "affirmé", "nié"};
    fputs("\ndef temoinsValides : Bool := true", s);
    for (unsigned i = 0; i < e->nombre; ++i) for (unsigned j = i + 1; j < e->nombre; ++j) {
        const Solution *a = &e->solutions[i], *b = &e->solutions[j];
        if (a->question != b->question || a->sources[0].origine == LACUNE || b->sources[0].origine == LACUNE) continue;
        Motif choix = {0};
        unsigned score = 0, gauche = 0, droite = 0;
        for (unsigned k = 0; k < 2; ++k) {
            const Relations *r = k ? b->modele : a->modele;
            for (unsigned t = 0; t < r->faits; ++t) {
                Motif m = r->etapes[t].fait;
                if (indice_fait(e->base, &m) != FAITS || demandee(e->base, m)) continue;
                m.negatif = false;
                unsigned x = statut_relation(a->modele, m), y = statut_relation(b->modele, m);
                unsigned valeur = (x && y ? 2 : 1) * PLACES + 1 - m.n;
                if (x == y || valeur <= score) continue;
                choix = m;
                choix.negatif = false;
                score = valeur;
                gauche = x;
                droite = y;
            }
        }
        if (!score) continue;
        fprintf(s, " &&\n  -- Témoin %u %u %s %s Чи ", i + 1, j + 1, noms[gauche], noms[droite]);
        mots(s, &choix);
        fprintf(s, "?\n  temoinValide programme deductions Essai%u.apres Essai%u.apres ", i + 1, j + 1);
        motif(s, &choix);
        fprintf(s, " \"%s\" \"%s\"", noms[gauche], noms[droite]);
    }
    fputc('\n', s);
}

int emettre_relations(FILE *s, const Relations *r)
{
    fwrite(modele, 1, sizeof modele, s);
    if (collectif(r)) fwrite(module_choix, 1, sizeof module_choix, s);
    programme(s, r);
    unsigned regles = 0;
    for (unsigned i = 0; i < r->n; ++i) if (r->phrases[i].n) {
        fputs("-- Règle ", s);
        ecrire_regle(s, &r->phrases[i]);
        ++regles;
    }
    if (regles == r->n) fputs("-- Bibliothèque de règles\n", s);
    bool utiles[FAITS] = {0};
    for (unsigned i = 0; i < r->total; ++i) appuis(s, r, i, utiles);
    for (unsigned i = 0; i < r->faits; ++i) {
        if (!utiles[i]) continue;
        expliquer(s, r, 0, i);
        if (!prouver(s, r, i)) return 5;
    }
    unsigned nombre = 0;
    int code = examiner_retraits(s, r);
    Options corrections = {.retrait = true};
    if (!code) code = comparer_options(s, r, &corrections);
    if (!code) code = proposer_relations(s, r, &nombre);
    if (code) return code;
    fputs("\n-- Statut proposé ", s);
    statut(s, r);
    fputs("\ndef statutPropose := \"", s);
    statut(s, r);
    fputs("\"\n\n#eval do\n"
          "  if !fidele Texte.original programme then\n"
          "    throw (IO.userError \"Lecture différente du texte.\")\n"
          "  if !sature programme deductions then\n"
          "    throw (IO.userError \"Déductions incomplètes.\")\n", s);
    fputs("  if !valideAjouts || !valideCorrections then\n"
          "    throw (IO.userError \"Comparaison de scénarios incorrecte.\")\n"
          "  if !retraitsValides then\n"
          "    throw (IO.userError \"Retrait non justifié.\")\n", s);
    for (unsigned i = 1; i <= nombre; ++i)
        fprintf(s, "  if !Essai%u.valide then\n"
                   "    throw (IO.userError \"Hypothèse sans justification.\")\n", i);
    if (nombre) fputs("  if !temoinsValides then\n"
                      "    throw (IO.userError \"Témoin non discriminant.\")\n", s);
    fputs("  let reponse := resultat deductions programme\n"
          "  if reponse != statutPropose then\n"
          "    throw (IO.userError \"Désaccord sur les relations.\")\n"
          "  IO.println reponse\n\nend Relations\n", s);
    return ferror(s) ? 5 : 0;
}

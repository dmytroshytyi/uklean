/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "relations_interne.h"

static const unsigned char modele[] = {
#include "relations.inc"
};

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
    fputs("\nnamespace Relations\n\ndef programme : List Phrase := [\n", s);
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
    fprintf(s, " :=\n  h _ (List.get_mem programme ⟨%u, by decide⟩) rfl ", t->phrase);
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

void ecrire_regle(FILE *s, const PhraseRelation *p)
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
    fputs(".\n", s);
}

int emettre_hypothese(FILE *s, const Solution *solution, unsigned numero)
{
    const Relations *r = solution->modele;
    unsigned question = solution->question, fait = solution->fait;
    const PhraseRelation *p = &r->phrases[r->n - 1];
    const Motif *but = &r->etapes[fait].fait;
    const char *statut_prevu = but->negatif == r->phrases[question].conclusion.negatif ?
                              "affirmé" : "nié";
    const char *controle = "essaiValide", *nom = "Hypothèse";
    unsigned indice = solution->indice;
    if (solution->origine == LACUNE) {
        controle = "faitValide";
        nom = "Lacune";
    } else if (solution->origine == ANALOGIE) {
        controle = "analogieValide";
        nom = "Analogie";
        const Motif *a = &r->phrases[solution->carte].conclusion;
        fprintf(s, "\n-- Domaines %u %s %s", numero, a->mots[1], a->mots[3]);
    }
    fprintf(s, "\n-- %s %u %u %s ", nom, question + 1,
            indice + (solution->origine != INDUCTION), statut_prevu);
    ecrire_regle(s, p);
    fprintf(s, "namespace Essai%u\n\ndef regle : Phrase := ", numero);
    phrase(s, p);
    fprintf(s, "\ndef programme := Relations.programme ++ [regle]\n"
               "def apres := calcul programme %u\n"
               "def valide := %s Relations.programme Relations.deductions regle apres %u %u ",
            r->tours, controle, question, indice);
    if (solution->origine == ANALOGIE) fprintf(s, "%u ", solution->carte);
    fprintf(s, "\"%s\"\n", statut_prevu);
    bool utiles[FAITS] = {0};
    utiles[fait] = true;
    for (unsigned i = fait + 1; i-- > 0;) {
        if (!utiles[i]) continue;
        const EtapeRelation *t = &r->etapes[i];
        for (unsigned j = 0; j < r->phrases[t->phrase].n; ++j) utiles[t->appuis[j]] = true;
    }
    for (unsigned i = 0; i <= fait; ++i)
        if (utiles[i] && !prouver(s, r, i)) return 5;
    fputs("\ntheorem siHypothese {v : Motif → Prop} (texte : respecte v Relations.programme)\n"
          "    (supposition : respecte v [regle]) : v ", s);
    motif(s, but);
    fprintf(s, " := by\n"
               "  apply etape%u\n"
               "  intro p hp\n"
               "  rcases List.mem_append.mp hp with origine | ajoutee\n"
               "  · exact texte p origine\n"
               "  · exact supposition p ajoutee\n\nend Essai%u\n", fait + 1, numero);
    return ferror(s) ? 5 : 0;
}

static unsigned prediction(const Relations *r, Motif m)
{
    m.negatif = false;
    if (indice_fait(r, &m) != FAITS) return 1;
    m.negatif = true;
    return indice_fait(r, &m) != FAITS ? 2 : 0;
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
    const char *const noms[] = {"ouvert", "affirmé", "nié"};
    fputs("\ndef temoinsValides : Bool := true", s);
    for (unsigned i = 0; i < e->nombre; ++i) for (unsigned j = i + 1; j < e->nombre; ++j) {
        const Solution *a = &e->solutions[i], *b = &e->solutions[j];
        if (a->question != b->question || a->origine == LACUNE || b->origine == LACUNE) continue;
        Motif choix = {0};
        unsigned score = 0, gauche = 0, droite = 0;
        for (unsigned k = 0; k < 2; ++k) {
            const Relations *r = k ? b->modele : a->modele;
            for (unsigned t = 0; t < r->faits; ++t) {
                Motif m = r->etapes[t].fait;
                if (indice_fait(e->base, &m) != FAITS || demandee(e->base, m)) continue;
                unsigned x = prediction(a->modele, m), y = prediction(b->modele, m);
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
    for (unsigned i = 0; i < r->faits; ++i)
        if (utiles[i] && !prouver(s, r, i)) return 5;
    unsigned nombre = 0;
    int code = proposer_relations(s, r, &nombre);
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

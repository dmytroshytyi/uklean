/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "entete.h"
#include "semantique.h"
#include <string.h>

/* Seuls les identifiants du vocabulaire contrôlé entrent dans le module. */
static bool accord_recit(FILE *f, const Traductions *lectures)
{
    const char *noms[] = {"ukrainien", "francais", "anglais"};
    fputs("-- Chaque ligne contient l'action, l'objet et la valeur.\n"
          "-- Un tiret reprend l'objet initial. Une action sans nombre porte zéro.\n"
          "abbrev Evenement := String × String × Nat\n\n", f);
    for (unsigned l = 0; l < LANGUES; ++l) {
        fprintf(f, "def %s : List Evenement := [\n", noms[l]);
        for (unsigned i = 0; i < lectures->n; ++i) {
            const Evenement *e = &lectures->faits[l][i];
            const char *action = nom_action(e->action);
            size_t n = strnlen(e->objet, sizeof e->objet);
            if (!action || !n || n == sizeof e->objet ||
                strspn(e->objet, "abcdefghijklmnopqrstuvwxyz0123456789_-") != n)
                return false;
            fprintf(f, "  (\"%s\", \"%s\", %u)%s\n", action, e->objet, e->valeur,
                    i + 1 == lectures->n ? "]" : ",");
        }
    }
    fputs("\ntheorem accord_fr : francais = ukrainien := rfl\n"
          "theorem accord_en : anglais = ukrainien := rfl\n\n", f);
    return true;
}

/* Le premier terme et le pas déterminent une progression candidate.
   Lean contrôle chaque terme lu, puis la somme sur toutes les étapes. */
static void progression(FILE *f, const Modele *m)
{
    unsigned a = m->termes[0], d = m->termes[1] - a;
    fputs("-- a désigne le premier terme, d le pas et i l'indice à partir de zéro.\n"
          "def ajout (a d i : Nat) := a + d * i\n\n"
          "def cumul (a d : Nat) : Nat → Nat\n"
          "  | 0 => 0\n"
          "  | n + 1 => cumul a d n + ajout a d n\n\n"
          "-- Chaque ajout observé doit respecter la progression.\n", f);
    for (unsigned i = 0; i < m->n; ++i)
        fprintf(f, "theorem observation_%u : ajout %u %u %u = %u := by decide\n",
                i + 1, a, d, i, m->termes[i]);

    fputs("\n-- La formule du double de la somme évite la division entière.\n"
          "theorem somme (a d n : Nat) : 2 * cumul a d n + d * n = n * (2 * a + d * n) := by\n"
          "  induction n <;> grind [cumul, ajout]\n\n", f);
    if (a == 1 && d == 2)
        fputs("-- La somme des n premiers impairs vaut le carré de n.\n"
              "theorem carre (n : Nat) : cumul 1 2 n = n ^ 2 := by\n"
              "  induction n <;> grind [cumul, ajout]\n\n", f);
    if (m->carre)
        fprintf(f, "-- Les dimensions annoncées donnent le même total.\n"
                   "theorem dimensions : %u * %u = %u := by decide\n\n",
                m->etapes, m->etapes, m->total);
    fprintf(f, "-- Le cumul doit correspondre au total annoncé.\n"
               "def quantite := cumul %u %u %u\n\n"
               "theorem total : quantite = %u := by\n"
               "  unfold quantite\n  have h := somme %u %u %u\n  omega\n\n",
            a, d, m->etapes, m->total, a, d, m->etapes);
}

/* Sans nombre d'étapes, additionner uniquement les lots cités. */
static void lots(FILE *f, const Modele *m)
{
    fputs("-- La liste reprend les lots dans leur ordre d'apparition.\n"
          "def lots : List Nat := [", f);
    for (unsigned i = 0; i < m->n; ++i)
        fprintf(f, "%s%u", i ? ", " : "", m->termes[i]);
    fprintf(f, "]\n\ndef quantite := lots.sum\n\n"
               "-- La somme des lots doit correspondre au total annoncé.\n"
               "theorem total : quantite = %u := by decide\n\n", m->total);
}

/* L'indice est arbitraire. Il suffit de prouver que la cible existe. */
static void selection(FILE *f, const Modele *m)
{
    const char *portee = m->portee == UN ? "un" : "tout";
    fprintf(f, "-- Au moins un indice peut désigner la cible.\n"
               "theorem cible_possible : Nonempty (Fin %u) := ⟨⟨0, by decide⟩⟩\n\n",
            m->total);
    fputs("inductive Portee where\n  | tout\n  | un\n\n"
          "def selection {m : Nat} (k : Fin m) : Portee → List Nat\n"
          "  | .tout => List.range m\n"
          "  | .un => (List.range m).filter (fun i => i == k.val)\n\n"
          "-- Le premier choix conserve tous les indices.\n"
          "theorem tous {m : Nat} (k : Fin m) : (selection k .tout).length = m := by\n"
          "  simp [selection]\n\n"
          "-- Le second conserve exactement une occurrence de la cible.\n"
          "theorem unique {m : Nat} (k : Fin m) : (selection k .un).length = 1 := by\n"
          "  simp [selection, List.filter_beq, List.count_range, k.isLt]\n\n", f);
    fprintf(f, "def decompte (k : Fin %u) := (selection k .%s).length\n\n"
               "theorem resultat (k : Fin %u) : decompte k = %u := by\n"
               "  unfold decompte\n  rw [%s]\n\n",
            m->total, portee, m->total, m->resultat, m->portee == UN ? "unique" : "tous");
    if (m->observe && m->ambigu)
        fprintf(f, "-- Une seule des deux portées explique le résultat observé.\n"
                   "theorem portee_unique (k : Fin %u) (p : Portee) :\n"
                   "    (selection k p).length = %u ↔ p = .%s := by\n"
                   "  cases p <;> simp [tous, unique]\n\n",
                m->total, m->resultat, portee);
}

/* Relier le récit au calcul. Toute annonce dans le texte doit être égale
   au terme calculé, même si les trois traductions portent la même erreur. */
static void relier(FILE *f, const Modele *m, const char *objet)
{
    fprintf(f, "\n-- Remplacer les reprises implicites par le nom de l'objet.\n"
               "def objet := \"%s\"\n"
               "def expliciter (e : Evenement) : Evenement :=\n"
               "  if e.2.1 = \"-\" then (e.1, objet, e.2.2) else e\n\n"
               "theorem interpretation ", objet);
    if (m->cible && m->observe)
        fprintf(f, "(k : Fin %u) ", m->total);
    fputs(": ukrainien.map expliciter = [", f);
    for (unsigned i = 0; i < m->n; ++i) {
        fprintf(f, "%s\n  (\"%s\", objet, ", i ? "," : "", i ? "ajout" : "debut");
        if (m->etapes)
            fprintf(f, "ajout %u %u %u)", m->termes[0], m->termes[1] - m->termes[0], i);
        else
            fprintf(f, "lots[%u]!)", i);
    }
    if (m->etapes)
        fprintf(f, ",\n  (\"%s\", objet, %u)", m->carre ? "carre" : "etapes", m->etapes);
    if (m->annonce)
        fputs(",\n  (\"total\", objet, quantite)", f);
    if (m->cible)
        fputs(",\n  (\"cible\", objet, 0)", f);
    if (m->demande != ABSENTE)
        fprintf(f, ",\n  (\"%s\", objet, 0)", nom_action(m->demande));
    if (m->observe)
        fprintf(f, ",\n  (\"resultat\", objet, decompte%s)", m->cible ? " k" : "");
    fputs("] := by\n", f);
    if (m->annonce)
        fputs("  rw [total]\n", f);
    if (m->observe)
        fputs("  rw [resultat]\n", f);
    fputs("  all_goals rfl\n\n", f);
}

int deduire(FILE *sortie, const Modele *m, const Traductions *lectures)
{
    if (!lectures || !lectures->n || lectures->n > PHRASES)
        return 5;
    if (!sortie || !m || !m->n || m->n > TERMES || !m->total || m->total > 9999 ||
        m->resultat > 9999 || (m->portee != TOUT && m->portee != UN) ||
        (!m->cible && (m->portee == UN || m->ambigu)) || (!m->etapes && m->carre))
        return 5;
    if (m->etapes && (m->n < 3 || m->etapes < m->n || m->etapes > 9999 ||
                      m->termes[1] < m->termes[0]))
        return 5;
    for (unsigned i = 0; i < m->n; ++i)
        if (m->termes[i] > 9999)
            return 5;
    fputs(ENTETE_LEAN "import Std\n\nnamespace Deduction\n\n", sortie);
    if (!accord_recit(sortie, lectures))
        return 5;
    if (m->ambigu && !m->observe)
        fputs("-- L’option --dernier impose la cible en l’absence de réponse.\n", sortie);
    if (m->etapes)
        progression(sortie, m);
    else
        lots(sortie, m);
    fprintf(sortie, "-- Le décompte initial porte sur tous les indices.\n"
                    "theorem effectif : (List.range quantite).length = %u := by\n"
                    "  rw [List.length_range, total]\n\n", m->total);
    if (m->cible)
        selection(sortie, m);
    else
        fprintf(sortie, "-- Sans cible, le résultat porte sur la totalité.\n"
                        "def decompte := (List.range quantite).length\n\n"
                        "theorem resultat : decompte = %u := by\n"
                        "  unfold decompte\n  rw [effectif]\n\n", m->resultat);
    relier(sortie, m, lectures->faits[UK][0].objet);
    fputs("end Deduction\n", sortie);
    return ferror(sortie) ? 5 : 0;
}

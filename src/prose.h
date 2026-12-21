/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_PROSE_H
#define UKLEAN_PROSE_H

#include "semantique.h"

/* Résoudre les rôles propres au domaine avant le lecteur général. */
const char *destinataire(const char *s);
bool genitif_precise(const char *forme, const char *const *mots, unsigned n, char acteur[64]);
bool meme_racine_age(const char *a, const char *b);
int ages(const char *texte, size_t taille, Ligne *formule);
int tarifs(const char *texte, size_t taille, Ligne *formule);

/* Ces lecteurs produisent une formule paramétrée sur les nombres du texte. */
int ventes(const char *texte, size_t taille, Ligne *formule);
int parts(const char *texte, size_t taille, Ligne *formule);
bool couleur_groupe(const char *nom);
int comparaisons(const char *texte, size_t taille, Ligne *formule);
int achats(const char *texte, size_t taille, Ligne *formule);
int durees(const char *texte, size_t taille, Ligne *formule);
int groupes(const char *texte, size_t taille, Ligne *formule);
int moyennes(const char *texte, size_t taille, Ligne *formule);
int mesures(const char *texte, size_t taille, Ligne *formule);
int intention_ipv4(const char *texte, size_t taille, Ligne *formule);
int intention_protocole(const char *texte, size_t taille, Ligne *formule);
int protocole_paquet(const char *texte, size_t taille, Ligne *formule, FILE *sortie);
size_t debut_protocole(const char *texte, size_t taille, char titre[LONGUEUR]);
int decrire_automate(const char *texte, size_t taille, FILE *sortie);
int protocole_etats(const char *texte, size_t taille, Ligne *formule, FILE *sortie, const char *titre);
int definitions(const char *texte, size_t taille, Ligne *formule);
int conversions(const char *texte, size_t taille, Ligne *formule);
int poids(const char *texte, size_t taille, Ligne *formule);
bool rapport_mesure(const char *origine, const char *but, int *haut, int *bas);
int proposer_loi(const char *texte, size_t taille, Ligne *formule);
int synthetiser(const char *texte, size_t taille, Ligne *formule);
int induire(const char *texte, size_t taille, Ligne *formule, FILE *sortie);
int ecole(const char *texte, size_t taille, Ligne *formule);
int egalites(const char *texte, size_t taille, Ligne *formule);
int dimensions(const char *texte, size_t taille, Ligne *formule);
int divisibilite(const char *texte, size_t taille, Ligne *formule);
int situations(const char *texte, size_t taille, Ligne *formule);
bool terme_mesure(const char *nom, const char *origine, const char *but, char terme[32]);
int reformuler(const char *texte, size_t taille, Ligne *formule);
int mouvements_explicites(const char *texte, size_t taille, Ligne *formule);
int certifier_don(const char *texte, size_t taille, FILE *sortie);
int transferts(const char *texte, size_t taille, Ligne *formule);
int reseau(const char *texte, size_t taille, Ligne *formule);
int repartition(const char *texte, size_t taille, Ligne *formule);
int cadences(const char *texte, size_t taille, Ligne *formule);
int commerce(const char *texte, size_t taille, Ligne *formule);
int implicite(const char *texte, size_t taille, Ligne *formule);
int grandeurs(const char *texte, size_t taille, Ligne *formule);

/* Extraire une lecture arithmétique. Aucun fragment de prose n'entre dans Lean.
   2 signale une lecture inconnue, 3 une ambiguïté ou une incohérence. */
int examiner_prose(const char *texte, size_t taille, Ligne *formule, const char **etape);
int extraire_prose(const char *texte, size_t taille, Ligne *formule);

#endif

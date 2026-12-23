/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_NOMS_H
#define UKLEAN_NOMS_H

#include <stdbool.h>
#include <stdint.h>

/* Vérifier les deux index avant de proposer des lectures verbales. */
bool lexique_texte(void);

/* v indique un lemme verbal, h une forme verbale ambiguë, k le passé singulier.
   e et y indiquent la troisième personne du présent au singulier et au pluriel.
   p et n désignent les prénoms au génitif et au nominatif. l désigne le lieu.
   s, f et m distinguent les formes du nom après 1, 2 et 5. */
/* i indique un instrumental, g un génitif singulier, r un locatif pluriel,
   u un locatif ambigu conservé tel quel. Les rôles a et o
   désignent les lemmes exclusivement animés ou inanimés au sens grammatical. */
/* q est un nominatif strict de nom commun. d et z désignent le datif et
   l'accusatif des noms communs ou des prénoms. j est un adjectif ou participe
   au nominatif, t une forme verbale impersonnelle en -но ou -то, b un adverbe. */
bool nom_vesum(const char *forme, char role, char lemme[64]);

/* W désigne une préposition et 0 une conjonction dans l’index nominal.
   Flexion du verbe, un bit par genre au singulier et un pour le pluriel.
   Zéro exclut un sujet nominal à la troisième personne. */
enum { VERBE_INCERTAIN=15, VERBE_INFINITIF=16 };
unsigned flexion_verbe(const char *forme);
const char *personne_verbe(const char *forme);
unsigned genre_nom(const char *nom);
bool accord_sujet(const char *nom, unsigned flexion);

/* J désigne un adjectif à l'accusatif. Les épithètes interrogatives
   se distinguent au nominatif (!) et à l'accusatif (?).
   X, Y, Z désignent des lieux au génitif, au locatif et à l'accusatif.
   En cas d'accord, lemme reçoit la tête du groupe nominal. */
bool accord_epithete(const char *adj, const char *nom, char cas, char lemme[64]);

/* Accord du nom après un cardinal. Le rôle x conserve les candidats
   du pluriel ambigu. Un lemme unique de l'autre groupe doit les départager. */
char accord_nombre(uint64_t n);
bool meme_article(const char *offre, uint64_t lot, const char *demande, uint64_t quantite);

/* Un mot peut avoir plusieurs lectures. Les deux index sont parcourus
   sans priorité entre catégories. Un lemme vide indique un cas ambigu. */
enum { MAX_LECTURES = 32 };
typedef struct { char lemme[64], categorie; } LectureMot;
unsigned lectures_vesum(const char *forme, LectureMot liste[MAX_LECTURES]);

/* c conserve le génitif pluriel ambigu. Les candidats instrumentaux
   ambigus (w) se vérifient par rapport au lemme demandé. */
bool instrumental_possible(const char *forme, const char *lemme);

#endif

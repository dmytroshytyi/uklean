/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_NUMERAUX_H
#define UKLEAN_NUMERAUX_H

/* Lire le premier cardinal ukrainien de 0 à 9999, en chiffres ou en lettres.
   Les mots sont en minuscules avec une apostrophe ASCII. Le nombre de mots
   consommés vaut zéro en cas d'absence. La valeur reste alors inchangée.
   L'appelant doit contrôler la suite, même après un préfixe valide. */
unsigned lire_numeral(const char *const *mots, unsigned n, unsigned *valeur);

const char *cardinal_normalise(const char *mot);
unsigned prefixe_numeral(const char *texte, unsigned *valeur);

#endif

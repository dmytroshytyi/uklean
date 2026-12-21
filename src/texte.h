/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_TEXTE_H
#define UKLEAN_TEXTE_H

#include <stdio.h>
#include <stdbool.h>

/* La taille exacte inclut les éventuels octets nuls du texte, sans
   terminateur ajouté. Le programme utilise la locale C.UTF-8. */
bool citer_texte(FILE *sortie, const char *texte, size_t taille);
int produire_texte(FILE *sortie, const char *texte, size_t taille, bool compter);

#endif

/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_IR_COMMERCE_H
#define UKLEAN_IR_COMMERCE_H
#include "ir_registre.h"

/* Un compte suit un produit d'un agent. La trésorerie est facultative.
   La marge concerne uniquement les biens effectivement revendus. */
enum { MAX_LOTS_IR=16, TRESORERIE_IR=65535 };
typedef struct { RefIR reste, prix; } LotIR;
typedef struct {
    uint16_t agent, objet;
    LotIR lots[MAX_LOTS_IR];
    unsigned n;
    RefIR achats, recettes, cout_vendu;
} CommerceIR;

bool ir_transaction(RegistreIR *r, CommerceIR *c, bool vente, RefIR pieces, RefIR tarif);
RefIR ir_benefice(RegistreIR *r, const CommerceIR *c);
#endif

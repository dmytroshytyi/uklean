/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_IR_TAUX_H
#define UKLEAN_IR_TAUX_H
#include "ir_registre.h"

typedef struct { int signe; RefIR taux; bool sur_initial; } VariationIR;
RefIR ir_varier(RegistreIR *r, RefIR initial, RefIR actuel, VariationIR op);
#endif

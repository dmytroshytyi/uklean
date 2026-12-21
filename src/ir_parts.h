/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_IR_PARTS_H
#define UKLEAN_IR_PARTS_H
#include "ir_registre.h"

typedef struct { RefIR initial, reste, retires, dernier; } PartageIR;
bool ir_partager(RegistreIR *r, PartageIR *p, RefIR fraction, bool sur_reste);
#endif

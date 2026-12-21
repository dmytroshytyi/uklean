/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_IR_COMPARER_H
#define UKLEAN_IR_COMPARER_H
#include "ir_registre.h"

typedef enum { SUJET_IR, DIRECT_IR, INDIRECT_IR } RangIR;
typedef struct { uint16_t agent; char genre; bool pluriel; RangIR rang; } MentionIR;
typedef struct {
    uint16_t reference, compare, objet;
    char op;
    RefIR ecart;
} ComparaisonIR;

char ir_genre(const char *lemme);
unsigned ir_pronom(const MentionIR *mentions, unsigned n, const char *forme);
bool ir_comparer(RegistreIR *r, ComparaisonIR c);
#endif

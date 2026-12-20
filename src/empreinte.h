/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_EMPREINTE_H
#define UKLEAN_EMPREINTE_H

#include <openssl/evp.h>

/* Termine le calcul SHA-256 et compare le résultat aux 64 chiffres attendus. */
int verifier_empreinte(EVP_MD_CTX *ctx, const char *attendu);

#endif

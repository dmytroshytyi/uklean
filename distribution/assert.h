/* Author : Dmytro Shytyi , date 22:12:2026 */
/* Traduire chaque assertion des programmes C17 en propriété CBMC. */
#define assert(condition) __CPROVER_assert((condition), #condition)

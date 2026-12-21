/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "../politique/delta.h"
#include <assert.h>

static void verifier(const Politique *a, const Politique *b)
{
    unsigned t=500,l=90000;
    bool existe=separer_politiques(a,b,&t,&l);
    for (unsigned i=0;i<6;++i)
        for (unsigned j=0;j<8;++j)
            if (accepte(a,i,j)!=accepte(b,i,j)) {
                assert(existe && i==t && j==l);
                return;
            }
    assert(!existe && t==500 && l==90000);
}

int main(void)
{
    enum {T=6,L=8,N=T*(T+1)*L*(L+1)/4};
    Politique ps[N];
    unsigned n=0;
    for (unsigned a=0;a<T;++a) for (unsigned b=a;b<T;++b)
        for (unsigned c=0;c<L;++c) for (unsigned d=c;d<L;++d)
            ps[n++]=(Politique){a,b,c,d};
    for (unsigned i=0;i<n;++i) for (unsigned j=0;j<n;++j)
        verifier(ps+i,ps+j);
    printf("%u paires de politiques vérifiées par énumération.\n",n*n);
}

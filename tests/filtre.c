/* Author : Dmytro Shytyi , date 21:12:2026 */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

bool uklean_accepte(const unsigned char *,size_t);
static unsigned t0,t1,l0,l1;
static unsigned char tampon[65537];
static unsigned long long essais;

static void verifier(unsigned b,unsigned t,unsigned l,unsigned n)
{
    unsigned char *p=tampon+1;
    p[0]=(unsigned char)b;
    p[2]=(unsigned char)(l>>8);
    p[3]=(unsigned char)l;
    p[8]=(unsigned char)t;
    bool ref=b>=69 && b<=79 && l>=4*(b-64) && n>=l &&
             t>=t0 && t<=t1 && l>=l0 && l<=l1;
    assert(uklean_accepte(p,n)==ref);
    assert(p[0]==b && p[2]==(l>>8) && p[3]==(l&255) && p[8]==t);
    essais++;
}
int main(int argc,char **argv)
{
    assert(argc==5);
    t0=(unsigned)atoi(argv[1]);t1=(unsigned)atoi(argv[2]);
    l0=(unsigned)atoi(argv[3]);l1=(unsigned)atoi(argv[4]);
    assert(!uklean_accepte(NULL,0));
    assert(!uklean_accepte(NULL,SIZE_MAX));
    for(unsigned n=1;n<20;++n){
        unsigned char *p=calloc(n,1);
        assert(p && !uklean_accepte(p,n));
        free(p);
    }
    for(unsigned l=0;l<=65535;++l)
        for(unsigned t=0;t<=255;++t)
            verifier(69,t,l,65536);
    for(unsigned b=0;b<=255;++b)
        for(unsigned l=0;l<=65535;++l) {
            verifier(b,t1,l,l);
            verifier(b,t1,l,l?l-1:0);
        }
    printf("%llu essais\n",essais);
}

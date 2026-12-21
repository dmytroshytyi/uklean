/* Author : Dmytro Shytyi , date 21:12:2026 */
#include <assert.h>
#include "fragment.c"

int main(void)
{
    unsigned char b[68]={0x45,0,0,28,0,0,0x20,0,64};
    struct uklean_vue v=uklean_fragment(b,sizeof b);
    assert(v.valide && v.suite && v.debut==20 && v.longueur==8 && !v.position);
    assert(!uklean_fragment(NULL,68).valide);
    for (unsigned i=0;i<28;++i) assert(!uklean_fragment(b,i).valide);
    b[3]=27;
    assert(!uklean_fragment(b,sizeof b).valide);
    b[6]=0;
    b[7]=1;
    v=uklean_fragment(b,sizeof b);
    assert(v.valide && !v.suite && v.position==8 && v.longueur==7);
    b[6]=0x40;
    assert(!uklean_fragment(b,sizeof b).valide);
    b[6]=0x80;
    assert(!uklean_fragment(b,sizeof b).valide);
    b[6]=0x1f;
    b[7]=0xfd;
    b[3]=23;
    v=uklean_fragment(b,sizeof b);
    assert(v.valide && v.position==65512 && v.longueur==3);
    b[3]=24;
    assert(!uklean_fragment(b,sizeof b).valide);
    b[6]=0;
    b[7]=1;
    b[0]=0x46;
    assert(!uklean_fragment(b,sizeof b).valide);
    b[3]=32;
    v=uklean_fragment(b,sizeof b);
    assert(v.valide && v.debut==24 && v.longueur==8 && v.position==8);
    b[8]=0;
    assert(!uklean_fragment(b,sizeof b).valide);
}

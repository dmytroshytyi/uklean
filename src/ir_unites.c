/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_unites.h"
#include <string.h>

Dim ir_dimension(enum Axe axe, uint16_t objet, enum Monnaie devise)
{
    Dim d={0};
    if ((unsigned)axe<AXES_IR) d.exposant[axe]=1;
    if (axe==COMPTE_IR) d.objet=objet;
    if (axe==ARGENT_IR) d.devise=devise;
    return d;
}

Grandeur ir_unite(const char *forme)
{
    static const struct {
        const char *formes;
        enum Axe axe;
        int n, d;
        enum Monnaie devise;
    } table[]={
        {"мс мілісекунда мілісекунди мілісекунд мілісекунду мілісекундах",TEMPS_IR,1,1000,0},
        {"с сек секунда секунди секунд секунду секундах",TEMPS_IR,1,1,0},
        {"хв хвилина хвилини хвилин хвилину хвилинах щохвилини",TEMPS_IR,60,1,0},
        {"год година години годин годину годинах щогодини",TEMPS_IR,3600,1,0},
        {"день дня дні днів доба доби діб добу щодня щоденно",TEMPS_IR,86400,1,0},
        {"тиждень тижні тижнів тижня щотижня",TEMPS_IR,604800,1,0},
        {"м метр метри метрів метра метрах",LONGUEUR_IR,1,1,0},
        {"км кілометр кілометри кілометрів кілометра кілометрах",LONGUEUR_IR,1000,1,0},
        {"см сантиметр сантиметри сантиметрів сантиметрах",LONGUEUR_IR,1,100,0},
        {"мм міліметр міліметри міліметрів",LONGUEUR_IR,1,1000,0},
        {"г грам грами грамів грама грамах",MASSE_IR,1,1,0},
        {"кг кілограм кілограми кілограмів кілограма кілограмах",MASSE_IR,1000,1,0},
        {"мг міліграм міліграми міліграмів",MASSE_IR,1,1000,0},
        {"т тонна тонни тонн тонну",MASSE_IR,1000000,1,0},
        {"грн гривня гривні гривень гривню ₴",ARGENT_IR,1,1,UAH},
        {"коп копійка копійки копійок копійку",ARGENT_IR,1,100,UAH},
        {"долар долари доларів долара $",ARGENT_IR,1,1,USD},
        {"цент центи центів",ARGENT_IR,1,100,USD},
        {"дайм дайми даймів",ARGENT_IR,1,10,USD},
        {"четвертак четвертаки четвертаків",ARGENT_IR,1,4,USD},
        {"євро €",ARGENT_IR,1,1,EUR}
    };
    if (!forme || !*forme) return (Grandeur){0};
    /* Le volume est une longueur au cube. Le mètre cube est son unité
       de base, sans ajouter de colonne dans les traces existantes. */
    if (!strcmp(forme,"л") || !strcmp(forme,"літр") || !strcmp(forme,"літри") ||
        !strcmp(forme,"літра") || !strcmp(forme,"літрів"))
        return (Grandeur){rat(1,1000),{.exposant={[LONGUEUR_IR]=3}}};
    if (!strcmp(forme,"мл") || !strcmp(forme,"мілілітр") || !strcmp(forme,"мілілітри") ||
        !strcmp(forme,"мілілітра") || !strcmp(forme,"мілілітрів"))
        return (Grandeur){rat(1,1000000),{.exposant={[LONGUEUR_IR]=3}}};
    size_t n=strlen(forme);
    for (size_t i=0;i<sizeof table/sizeof *table;++i) {
        const char *s=table[i].formes;
        while (*s) {
            size_t k=strcspn(s," ");
            if (n==k && !memcmp(s,forme,n))
                return (Grandeur){rat(table[i].n,table[i].d),
                                  ir_dimension(table[i].axe,0,table[i].devise)};
            s+=k+(s[k]!=0);
        }
    }
    return (Grandeur){0};
}

bool ir_meme_dim(Dim a, Dim b)
{
    return a.objet==b.objet && a.devise==b.devise &&
           !memcmp(a.exposant,b.exposant,sizeof a.exposant);
}

Grandeur ir_operation(Grandeur a, char op, Grandeur b)
{
    if (op=='+' || op=='-') {
        if (!ir_meme_dim(a.dim,b.dim)) return (Grandeur){0};
        return (Grandeur){op=='+' ? rat_add(a.valeur,b.valeur) : rat_sub(a.valeur,b.valeur),a.dim};
    }
    if ((op!='*' && op!='/') ||
        (a.dim.objet && b.dim.objet && a.dim.objet!=b.dim.objet) ||
        (a.dim.devise && b.dim.devise && a.dim.devise!=b.dim.devise)) return (Grandeur){0};
    Dim d={0};
    for (unsigned i=0;i<AXES_IR;++i) {
        int e=a.dim.exposant[i]+(op=='*'?1:-1)*b.dim.exposant[i];
        if (e<INT8_MIN || e>INT8_MAX) return (Grandeur){0};
        d.exposant[i]=(int8_t)e;
    }
    if (d.exposant[COMPTE_IR]) d.objet=a.dim.objet?a.dim.objet:b.dim.objet;
    if (d.exposant[ARGENT_IR]) d.devise=a.dim.devise?a.dim.devise:b.dim.devise;
    return (Grandeur){op=='*'?rat_mul(a.valeur,b.valeur):rat_div(a.valeur,b.valeur),d};
}

/* Une liaison de cadence doit simplifier au moins une dimension.
   Seule une opération compatible avec la cible est admise. */
char ir_lier(Grandeur a, Grandeur b, Dim cible)
{
    char choix=0;
    for (const char *op="*/";*op;++op) {
        bool annulation=false;
        for (unsigned i=0;i<AXES_IR;++i) {
            int produit=a.dim.exposant[i]*b.dim.exposant[i];
            if (*op=='*'?produit<0:produit>0) annulation=true;
        }
        Grandeur r=ir_operation(a,*op,b);
        if (!annulation || !r.valeur.d || !ir_meme_dim(r.dim,cible)) continue;
        if (choix) return 0;
        choix=*op;
    }
    return choix;
}

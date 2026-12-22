/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "modele.h"
#include "delta.h"
#include "proposition.h"
#include "preuve.h"
#include "prose.h"
#include "noms.h"
#include "politique.inc"
#include <locale.h>
#include <string.h>

/* Les littéraux encadrent quatre entiers. Aucun code Lean fourni
   par le lecteur ne passe dans le module reconstruit. */
static const char *const mots[][5]={
    {"Прийняти пакет IPv4, якщо TTL від "," до "," і довжина від "," до "," байтів."},
    {"Accepter le paquet IPv4 si le TTL est compris entre "," et "," et la longueur entre "," et "," octets."},
    {"Accept the IPv4 packet if the TTL is between "," and "," and the length is between "," and "," bytes."},
    {"def politique : Politique := ⟨",", ",", ",", ","⟩"}
};

static bool lire_borne(const char **texte, unsigned maximum, unsigned *n)
{
    const char *s=*texte;
    if (*s<'0' || *s>'9' || (*s=='0' && s[1]>='0' && s[1]<='9')) return false;
    *n=0;
    while (*s>='0' && *s<='9') {
        unsigned chiffre=(unsigned)(*s++-'0');
        if (*n>(maximum-chiffre)/10) return false;
        *n=10 * *n+chiffre;
    }
    *texte=s;
    return true;
}

static bool lire_politique(const char *texte, unsigned langue, Politique *p)
{
    if (langue>3) return false;
    unsigned n[4];
    for (unsigned i=0;i<5;++i) {
        size_t k=strlen(mots[langue][i]);
        if (strncmp(texte,mots[langue][i],k)) return false;
        texte+=k;
        if (i<4 && !lire_borne(&texte,i<2?255:65535,&n[i])) return false;
    }
    if (*texte || n[0]>n[1] || n[2]>n[3]) return false;
    *p=(Politique){n[0],n[1],n[2],n[3]};
    return true;
}

static void exprimer(char texte[256], const Politique *p)
{
    const char *const *v=mots[0];
    snprintf(texte,256,"%s%u%s%u%s%u%s%u%s",v[0],p->ttl_min,v[1],p->ttl_max,
             v[2],p->longueur_min,v[3],p->longueur_max,v[4]);
}

/* Seuls les lemmes attendus peuvent entrer dans le certificat. */
static bool extraire_lexique(FILE *sortie)
{
    static const char *const formes[]={"прийняти","пакет","довжина","байтів"};
    static const char *const lemmes[]={"прийняти","пакет","довжина","байт"};
    const char roles[]="vzqm";
    char l[64];
    fputs("def extrait : List (String × String × String) := [",sortie);
    for (unsigned i=0;i<4;++i) {
        if (!nom_vesum(formes[i],roles[i],l) || strcmp(l,lemmes[i])) return false;
        fprintf(sortie,"%s(\"%s\", \"%s\", \"%c\")",i?", ":"",formes[i],l,roles[i]);
    }
    fputs("]\n",sortie);
    return true;
}

static void ecrire_politique(FILE *sortie, const char *nom, const Politique *p)
{
    fprintf(sortie,"def %s : Politique := ⟨%u, %u, %u, %u⟩\n",nom,p->ttl_min,p->ttl_max,
            p->longueur_min,p->longueur_max);
}

static bool preambule_politique(FILE *sortie)
{
    fwrite(certificat,1,sizeof certificat,sortie);
    fputs("\n\n",sortie);
    return extraire_lexique(sortie);
}

static void octets(FILE *s, const char *nom, const char *ligne)
{
    fprintf(s,"def %s : List UInt8 := [",nom);
    for (size_t i=0;ligne[i];++i)
        fprintf(s,"%s%u",i?",":"",(unsigned char)ligne[i]);
    fputs("]\n",s);
}

static void certifier(FILE *s, const char *nom, const char *ligne, const Politique *p)
{
    char source[64];
    snprintf(source,sizeof source,"source_%s",nom);
    ecrire_politique(s,nom,p);
    octets(s,source,ligne);
    fprintf(s,"theorem lecture_%s : verifier %s %s = true := by decide +kernel\n",nom,source,nom);
    fprintf(s,"theorem morphologie_%s : verifierLexique %s extrait = true := by decide +kernel\n",nom,source);
    fprintf(s,"theorem sens_%s (t l : Nat) : analyserAvecLexique %s extrait t l ↔ accepte %s t l :=\n"
              "  sensCertifie _ _ _ lecture_%s morphologie_%s t l\n",nom,source,nom,nom,nom);
    fprintf(s,"theorem litteral_%s : Grammaire.lireLean (Grammaire.octets (litteral %s)) = some %s := by decide +kernel\n",
            nom,nom,nom);
}

/* Conserver aussi les octets de départ si la ligne n’est pas ukrainienne. */
static int documenter(FILE *s, const char *texte, bool toutes)
{
    unsigned langue=0;
    Politique p;
    while (langue<4 && !lire_politique(texte,langue,&p)) ++langue;
    if (langue==4 || (!toutes && langue)) return 2;
    if (!preambule_politique(s)) return 5;
    char uk[256];
    if (langue) {
        exprimer(uk,&p);
        octets(s,"original",texte);
    }
    certifier(s,"politique",langue?uk:texte,&p);
    if (langue)
        fprintf(s,"theorem origine : Grammaire.relire %u original = some politique := by decide +kernel\n",langue);
    return ferror(s)?5:0;
}

static void afficher(FILE *s)
{
    fputs("#eval ukrainien politique\n#eval francais politique\n#eval anglais politique\n",s);
}

/* Une fin de ligne appartient au transport. Aucune autre normalisation. */
enum { CAPACITE = 2048 };
static int copier(char ligne[CAPACITE], const char *source, size_t n)
{
    if (!n || n>=CAPACITE || memchr(source,0,n)) return 2;
    if (source[n-1]=='\n' && --n && source[n-1]=='\r') --n;
    if (!n) return 2;
    memcpy(ligne,source,n);
    ligne[n]=0;
    return 0;
}

static int question(FILE *s, const char *x, const char *y);

/* Les deux bornes indépendantes donnent quatre rectangles. Pour chaque
   question, Lean contrôle aussi la réponse sur les deux autres rectangles. */
static int deux_questions(FILE *s, FILE *resultat, const char *op, const char *texte,
                          const char *arg, Politique large, Politique stricte, Politique *retenue)
{
    Politique p[4]={large,large,large,stricte};
    p[1].longueur_max=stricte.longueur_max;
    p[2].ttl_max=stricte.ttl_max;
    const char *noms[]={"ouiOui","nonOui","ouiNon","nonNon"};
    const char *choix[]={"oui,oui","non,oui","oui,non","non,non"};
    char lignes[4][256];
    if (!preambule_politique(s)) return 5;
    octets(s,"consigneInitiale",texte);
    for (unsigned i=0;i<4;++i) {
        exprimer(lignes[i],&p[i]);
        certifier(s,noms[i],lignes[i],&p[i]);
    }
    unsigned ttl[2], longueur[2];
    for (unsigned i=0;i<2;++i) {
        unsigned bit=1u<<i;
        if (!separer_politiques(p,p+bit,&ttl[i],&longueur[i])) return 3;
        fprintf(s,"namespace Borne%u\n",i);
        ecrire_politique(s,"v1",p);
        ecrire_politique(s,"v2",p+bit);
        fprintf(s,"example : v1 = ouiOui ∧ v2 = %s := by decide +kernel\n",noms[bit]);
        /* Réduire les définitions littérales dans la preuve de minimalité. */
        ecrire_delta(s,p,p+bit);
        fprintf(s,"theorem point : Delta.temoin = (%u, %u) := by decide +kernel\n",ttl[i],longueur[i]);
        for (unsigned j=0;j<4;++j)
            fprintf(s,"theorem cas%u : decide (accepte %s %u %u) = %s := by decide +kernel\n",
                    j,noms[j],ttl[i],longueur[i],j&bit?"false":"true");
        fprintf(s,"#eval IO.println \"Чи прийняти пакет IPv4 з TTL = %u і довжиною %u байт? (так/ні)\"\n"
                  "end Borne%u\n",ttl[i],longueur[i],i);
    }
    bool reprise=!strcmp(op,"rejouer");
    if (!reprise && strcmp(op,"choisir")) {
        int code=verifier(s);
        return code || !strcmp(op,"question") ? code : 3;
    }
    char recu[CAPACITE];
    int k=snprintf(recu,sizeof recu,"uklean/2\n%s\n%s\n%s\n%s\n%s\n%u %u\n%u %u\n",texte,
                   lignes[0],lignes[1],lignes[2],lignes[3],ttl[0],longueur[0],ttl[1],longueur[1]);
    if (k<0 || (size_t)k+9>=sizeof recu) return 5;
    if (reprise) {
        if (strncmp(arg,recu,(size_t)k)) return 3;
        arg+=k;
    }
    unsigned j=0;
    while (j<4 && strcmp(arg,choix[j])) ++j;
    if (j==4) return 2;
    fprintf(s,"def politique := %s\n",noms[j]);
    if (retenue) *retenue=p[j];
    if (reprise) afficher(s);
    int code=verifier(s);
    if (!code && !reprise && fprintf(resultat,"%s%s\n",recu,arg)<0) return 5;
    return code;
}

/* Le mode automatique peut poser une question, mais une proposition
   du lecteur heuristique ne se substitue jamais à la règle contrôlée. */
int compiler_politique(const char *source, size_t taille, FILE *sortie)
{
    char texte[CAPACITE];
    int code=copier(texte,source,taille);
    if (code) return code;
    code=documenter(sortie,texte,false);
    if (!code) afficher(sortie);
    if (code!=2) return code;
    Politique a,b;
    unsigned n=proposer(texte,&a,&b);
    if (n==4) return deux_questions(sortie,NULL,"auto",texte,NULL,a,b,NULL);
    if (n==2) {
        char x[256], y[256];
        exprimer(x,&a);
        exprimer(y,&b);
        code=question(sortie,x,y);
        if (!code) code=verifier(sortie);
        return code?code:3;
    }
    if (n==1) fputs("Utiliser politique proposer pour relire la consigne.\n",stderr);
    return 2;
}

static int charger(char ligne[CAPACITE], const char *nom)
{
    FILE *f=nom?fopen(nom,"rb"):stdin;
    if (!f) return 5;
    char source[CAPACITE];
    size_t n=fread(source,1,sizeof source,f);
    int code=ferror(f)?5:copier(ligne,source,n);
    if (nom && fclose(f)) return 5;
    return code;
}

/* Les quatre syntaxes partagent le même arbre. Garder les octets de
   chaque version, même quand sa phrase ukrainienne doit être produite. */
static bool version(FILE *s, unsigned i, const char *texte, Politique *p)
{
    unsigned langue=0;
    while (langue<4 && !lire_politique(texte,langue,p)) ++langue;
    if (langue==4) return false;
    char uk[256];
    exprimer(uk,p);
    certifier(s,i==1?"v1":"v2",uk,p);
    fprintf(s,"namespace Version%u\n",i);
    octets(s,"original",texte);
    fprintf(s,"def langue : Nat := %u\n"
              "theorem lecture : Grammaire.relire langue original = some v%u := by decide +kernel\n"
              "def sens (t l : Nat) : Prop :=\n"
              "  ∃ p, Grammaire.relire langue original = some p ∧ accepte p t l\n"
              "theorem retour (t l : Nat) : sens t l ↔ accepte v%u t l := by simp [sens, lecture]\n"
              "theorem traduction (t l : Nat) : sens t l ↔ analyserAvecLexique source_v%u extrait t l :=\n"
              "  (retour t l).trans (sens_v%u t l).symm\n"
              "end Version%u\n",langue,i,i,i,i,i);
    return true;
}

static int comparer(FILE *s, const char *x, const char *y)
{
    Politique a,b;
    if (!preambule_politique(s)) return 5;
    if (!version(s,1,x,&a) || !version(s,2,y,&b)) return 2;
    ecrire_delta(s,&a,&b);
    fputs("theorem direction12 : (∀ t l, Version1.sens t l → Version2.sens t l) ↔ Delta.inclusion v1 v2 := by\n"
          "  simp only [Version1.retour, Version2.retour, Delta.inclusion]\n"
          "theorem direction21 : (∀ t l, Version2.sens t l → Version1.sens t l) ↔ Delta.inclusion v2 v1 := by\n"
          "  simp only [Version1.retour, Version2.retour, Delta.inclusion]\n",s);
    unsigned t,l;
    if (separer_politiques(&a,&b,&t,&l)) {
        fputs("theorem premiereDivergence : Delta.premier (fun t l =>\n"
              "    (Version1.sens t l ∧ ¬ Version2.sens t l) ∨ (Version2.sens t l ∧ ¬ Version1.sens t l)) Delta.temoin := by\n"
              "  simpa only [Delta.premier, Version1.retour, Version2.retour, Delta.ecart, Delta.exclusif] using Delta.minimum_temoin\n",s);
    } else {
        fputs("theorem memesTextes (t l : Nat) : Version1.sens t l ↔ Version2.sens t l :=\n"
              "  (Version1.retour t l).trans ((Delta.equivalence t l).trans (Version2.retour t l).symm)\n",s);
    }
    return ferror(s)?5:0;
}

/* Deux lectures de « до ». Lean vérifie que le témoin minimal est bien
   accepté par la première et refusé par la seconde avant de le montrer. */
static int question(FILE *s, const char *x, const char *y)
{
    int code=comparer(s,x,y);
    if (code) return code;
    fputs("theorem orientation : Delta.exclusif v1 v2 Delta.temoin.1 Delta.temoin.2 := by\n"
          "  dsimp only [Delta.exclusif, Delta.temoin, accepte, v1, v2]\n"
          "  omega\n"
          "#eval IO.println s!\"Чи прийняти пакет IPv4 з TTL = {Delta.temoin.1} і довжиною {Delta.temoin.2} байт? (так/ні)\"\n",s);
    return 0;
}

static int consigne(FILE *s, FILE *resultat, const char *option, const char *texte, const char *arg, Politique *retenue)
{
    Politique a,b;
    /* Les bornes de la syntaxe canonique sont toujours inclusives. */
    unsigned n=lire_politique(texte,0,&a)?1:proposer(texte,&a,&b);
    if (!n) return 2;
    if (n==4) return deux_questions(s,resultat,option,texte,arg,a,b,retenue);
    char x[256], y[256];
    exprimer(x,&a);
    if (n==2) exprimer(y,&b);
    if (!strcmp(option,"proposer") || !strcmp(option,"verifier")) {
        if (n==2) {
            int code=question(s,x,y);
            if (!code) code=verifier(s);
            return code?code:3;
        }
        if (arg && strcmp(arg,x)) return 3;
        int code=documenter(s,x,false);
        if (code) return code;
        fputs("Proposition à relire. La preuve porte sur la phrase contrôlée.\n",stderr);
        if (arg) {
            octets(s,"consigneInitiale",texte);
            afficher(s);
            return verifier(s);
        }
        fputs("#eval IO.println (ukrainien politique)\n",s);
        return verifier_vers(s,resultat);
    }
    if (n!=2) return 2;
    int code=question(s,x,y);
    if (code) return code;
    if (!strcmp(option,"question")) return verifier(s);

    /* Une décision est liée à la consigne exacte, aux deux lectures,
       à la question et à la réponse. Recalculer avant toute réutilisation. */
    unsigned t,l;
    if (!separer_politiques(&a,&b,&t,&l)) return 3;
    char decision[CAPACITE];
    int k=snprintf(decision,sizeof decision,"uklean/1\n%s\n%s\n%s\n%u %u\n",texte,x,y,t,l);
    if (k<0 || (size_t)k>=sizeof decision) return 5;
    bool rejouer=!strcmp(option,"rejouer");
    if (rejouer) {
        if (strncmp(arg,decision,(size_t)k)) return 3;
        arg+=k;
    }
    bool oui=!strcmp(arg,"oui");
    if (!oui && strcmp(arg,"non")) return 2;
    octets(s,"consigneInitiale",texte);
    fprintf(s,"def politique := %s\n"
              "theorem decision : decide (accepte politique %u %u) = %s := by decide +kernel\n"
              "theorem temoinEnregistre : Delta.temoin = (%u, %u) := by decide +kernel\n",
            oui?"v1":"v2",t,l,oui?"true":"false",t,l);
    if (retenue) *retenue=oui?a:b;
    if (rejouer) afficher(s);
    code=verifier(s);
    if (!code && !rejouer) fprintf(resultat,"%s%s\n",decision,arg);
    return code;
}

/* Le reçu est toujours relu. Seule la règle effectivement choisie
   devient la nouvelle entrée canonique du vérificateur de grammaire. */
static int resoudre_choix(char ligne[CAPACITE], const char *recu)
{
    char decision[CAPACITE];
    int code=charger(decision,recu);
    if (code) return code;
    FILE *preuve=tmpfile();
    if (!preuve) return 5;
    Politique p;
    code=consigne(preuve,NULL,"rejouer",ligne,decision,&p);
    if (fclose(preuve)) return 5;
    if (!code) exprimer(ligne,&p);
    return code;
}

/* Le diagnostic reste sur le flux d'erreur. Le flux de sortie est
   réservé au C contrôlé ou au dossier Lean demandé explicitement. */
static int livrer(FILE *s, FILE *resultat, const char *ancienne, const char *recu, bool dossier)
{
    char reference[CAPACITE], brut[CAPACITE+1], ligne[CAPACITE];
    int code=charger(reference,ancienne);
    if (code) return code;
    size_t n=fread(brut,1,CAPACITE,stdin);
    if (ferror(stdin)) return 5;
    code=copier(ligne,brut,n);
    if (code) return code;
    brut[n]=0;
    if (recu && (code=resoudre_choix(ligne,recu))) return code;

    Politique a,b;
    if (!lire_politique(reference,0,&a) || !lire_politique(ligne,0,&b)) return 2;
    FILE *delta=tmpfile();
    if (!delta) return 5;
    code=comparer(delta,reference,ligne);
    if (!code) {
        fputs("#eval IO.println (traductions v2)\n",delta);
        code=verifier(delta);
    }
    if (fclose(delta)) return 5;
    if (code) return code;
    /* Un élargissement a déjà son témoin vérifié. Lean redémontre
       l'inclusion positive dans le module qui porte l'extraction. */
    if (b.ttl_min<a.ttl_min || b.ttl_max>a.ttl_max ||
        b.longueur_min<a.longueur_min || b.longueur_max>a.longueur_max) return 3;
    code=documenter(s,ligne,false);
    if (code) return code;
    certifier(s,"ancienne",reference,&a);
    octets(s,"fichier",recu?ligne:brut);
    fputs("namespace Lecture\n",s);
    code=attester_vesum(s);
    if (code) return code;
    fputs("end Lecture\nnamespace Generation\n",s);
    fwrite(extraction,1,sizeof extraction,s);
    fputs("\nend Generation\nopen Lecture Generation\n"
          "def main (args : List String) : IO Unit := do\n"
          "  let [texte, code] := args | throw (IO.userError \"Indiquer la règle et le fichier C.\")\n"
          "  Lecture.main [texte]\n"
          "  Generation.main [code]\n",s);
    fputs("\ntheorem conservation (t l : Nat) (h : Attestation.sens fichier analyses t l) :\n"
          "    analyserAvecLexique source_ancienne extrait t l := by\n"
          "  apply (sens_ancienne t l).mpr\n"
          "  have h1 := (interpretation t l).mp h\n"
          "  dsimp only [accepte, politique, ancienne] at h1 ⊢\n"
          "  omega\n"
          "theorem filtreRaffine (t l : Nat) (h : ExtractionC.filtrer t l = true) :\n"
          "    analyserAvecLexique source_ancienne extrait t l :=\n"
          "  conservation t l ((interpretation t l).mpr ((ExtractionC.filtreCorrect t l).mp h))\n",s);
    if (dossier) return verifier(s);
    fputs("#eval IO.print (ExtractionC.sourceC politique)\n",s);
    code=verifier_vers(s,resultat);
    return code?code:controler_c(resultat);
}

/* Le certificat doit permettre de rejouer aussi les fins de ligne.
   Aucun octet externe n'entre dans le module comme instruction Lean. */
static int fichier_brut(char brut[CAPACITE+1], const char *nom)
{
    FILE *f=fopen(nom,"rb");
    if (!f) return 5;
    size_t n=fread(brut,1,CAPACITE,f);
    bool erreur=ferror(f);
    if (fclose(f) || erreur) return 5;
    if (!n || n>=CAPACITE || memchr(brut,0,n)) return 2;
    brut[n]=0;
    return 0;
}

static int garantir(FILE *s, const char *source, const char *candidat, const char *recu)
{
    char demande[CAPACITE+1], brut[CAPACITE+1], decision[CAPACITE+1]={0}, ligne[CAPACITE];
    int code=fichier_brut(demande,source);
    if (!code) code=fichier_brut(brut,candidat);
    if (!code && recu) code=fichier_brut(decision,recu);
    if (!code) code=copier(ligne,brut,strlen(brut));
    if (!code) code=documenter(s,ligne,false);
    if (code) return code;
    octets(s,"demande",demande);
    octets(s,"decision",decision);
    octets(s,"fichier",brut);
    fputs("namespace Candidat\n",s);
    code=attester_vesum(s);
    if (code) return code;
    fputs("\nend Candidat\nopen Candidat\n",s);
    fwrite(accordsource,1,sizeof accordsource,s);
    return verifier(s);
}

static int traiter(int argc, char **argv, FILE *s, FILE *resultat, bool *module)
{
    const char *op=argv[0];
    if (!strcmp(op,"garantir")) {
        if (argc!=3 && argc!=4) return 2;
        return garantir(s,argv[1],argv[2],argc==4?argv[3]:NULL);
    }
    if (!strcmp(op,"livrer") || !strcmp(op,"dossier")) {
        if (argc!=2 && argc!=3) return 2;
        *module=!strcmp(op,"dossier");
        return livrer(s,resultat,argv[1],argc==3?argv[2]:NULL,*module);
    }
    if (argc==1 && (!strcmp(op,"attester") || !strcmp(op,"certificat"))) {
        char brut[CAPACITE+1], ligne[CAPACITE];
        size_t n=fread(brut,1,CAPACITE,stdin);
        if (ferror(stdin)) return 5;
        int code=copier(ligne,brut,n);
        if (!code) code=documenter(s,ligne,false);
        if (code) return code;
        brut[n]=0;
        octets(s,"fichier",brut);
        code=attester_vesum(s);
        if (code) return code;
        if (!strcmp(op,"attester")) return verifier(s);
        *module=false;
        fputs("#eval IO.print (Attestation.donnees fichier analyses politique)\n",s);
        return verifier_vers(s,resultat);
    }
    bool deux=!strcmp(op,"comparer") || !strcmp(op,"verifier");
    bool choix=!strcmp(op,"choisir"), reprise=!strcmp(op,"rejouer");
    if (argc!=(choix || reprise?2:1) && !(deux && argc==3)) return 2;
    char texte[CAPACITE], autre[CAPACITE];
    int code=charger(texte,argc==3?argv[1]:NULL);
    if (code) return code;
    const char *arg=NULL;
    if (argc==3 || reprise) {
        code=charger(autre,argv[argc-1]);
        if (code) return code;
        arg=autre;
    } else if (choix) arg=argv[1];
    else if (deux) {
        char *sep=strchr(texte,'\n');
        if (!sep || sep==texte) return 2;
        if (sep[-1]=='\r') sep[-1]=0;
        *sep=0;
        arg=sep+1;
    }
    if (!strcmp(op,"comparer")) {
        code=comparer(s,texte,arg);
        return code?code:verifier(s);
    }
    if (deux || choix || reprise || !strcmp(op,"proposer") || !strcmp(op,"question")) {
        *module=!choix && strcmp(op,"proposer");
        return consigne(s,resultat,op,texte,arg,NULL);
    }
    bool traduire=!strcmp(op,"traduire"), c=!strcmp(op,"c") || !strcmp(op,"c-verifie");
    if (strcmp(op,"lean") && !traduire && !c && strcmp(op,"preuve-c")) return 2;
    code=documenter(s,texte,true);
    if (code) return code;
    *module=!(traduire || c);
    if (traduire) fputs("#eval IO.println (traductions politique)\n",s);
    else if (!strcmp(op,"lean")) afficher(s);
    else {
        fwrite(extraction,1,sizeof extraction,s);
        if (c) fputs("\n#eval IO.print (ExtractionC.sourceC politique)\n",s);
    }
    return *module?verifier(s):verifier_vers(s,resultat);
}

int politique_cli(int argc, char **argv)
{
    FILE *s=tmpfile();
    if (!s) return 5;
    FILE *resultat=tmpfile();
    bool module=true;
    int code=resultat?traiter(argc,argv,s,resultat,&module):5;
    if (!code && !strcmp(argv[0],"c-verifie")) code=controler_c(resultat);
    if (!code) code=publier(module?s:resultat);
    if (resultat && fclose(resultat)) code=5;
    if (fclose(s)) code=5;
    if (code==2) fputs("Vérifier la syntaxe, les unités et les bornes de la politique.\n",stderr);
    if (code==3) fputs("Lecture ambiguë ou proposition incompatible avec la consigne.\n",stderr);
    if (code==5) fputs("Erreur de ressource ou de configuration.\n",stderr);
    return code;
}

int automate_cli(const char *option)
{
    bool module=!strcmp(option,"lean"), c=!strcmp(option,"c") || !strcmp(option,"c-verifie");
    if (!module && !c && strcmp(option,"traduire")) return 2;
    if (!setlocale(LC_CTYPE,"C.UTF-8")) return 5;
    char texte[LIGNE];
    size_t n=fread(texte,1,sizeof texte,stdin);
    if (ferror(stdin)) return 5;
    if (!n || n==sizeof texte || memchr(texte,0,n)) return 2;
    texte[n]=0;
    char *debut=texte;
    if (*debut=='#') {
        char *fin=strchr(texte,'\n');
        if (!fin) return 2;
        *fin=0;
        if (fin>texte && fin[-1]=='\r') fin[-1]=0;
        if (!entete_datee(texte)) return 2;
        debut=fin+1;
    }
    FILE *s=tmpfile();
    if (!s) return 5;
    FILE *resultat=tmpfile();
    int code=resultat?decrire_automate(debut,strlen(debut),s):5;
    if (!code) {
        fwrite(automate,1,sizeof automate,s);
        if (module)
            fputs("\n#eval Protocole.solution\n",s);
        else
            fputs(c?"\n#eval IO.print Protocole.sourceC\n":"\n#eval IO.println Protocole.documentation\n",s);
        code=module?verifier(s):verifier_vers(s,resultat);
    }
    if (!code && !strcmp(option,"c-verifie")) code=controler_c(resultat);
    if (!code) code=publier(module?s:resultat);
    if (resultat && fclose(resultat)) code=5;
    if (fclose(s)) code=5;
    return code;
}

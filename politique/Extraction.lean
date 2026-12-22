-- Author : Dmytro Shytyi , date 21:12:2026
namespace ExtractionC

-- Le premier octet contient la version et le nombre de mots de quatre octets.
-- Le total est codé en ordre réseau, octet de poids fort en premier.
def filtrer (ttl total : Nat) : Bool :=
  decide (politique.ttlMin ≤ ttl) && decide (ttl ≤ politique.ttlMax) &&
  decide (politique.longueurMin ≤ total) && decide (total ≤ politique.longueurMax)

theorem filtreCorrect (ttl total : Nat) :
    filtrer ttl total = true ↔ accepte politique ttl total := by
  simp only [filtrer, accepte, Bool.and_eq_true, decide_eq_true_eq, and_assoc]

-- Les indices sont justifiés dans chaque lecture. Le cas vide inclut
-- la représentation du pointeur nul par un tableau vide.
def verifier (a : Array UInt8) : Bool :=
  if h : 20 ≤ a.size then
    let debut := (a[0]'(by omega)).toNat
    let total := 256 * (a[2]'(by omega)).toNat + (a[3]'(by omega)).toNat
    let ttl := (a[8]'(by omega)).toNat
    decide (debut / 16 = 4) && decide (5 ≤ debut % 16) &&
      decide (4 * (debut % 16) ≤ total) && decide (total ≤ a.size) &&
      filtrer ttl total
  else false

theorem lecturesBornees (a : Array UInt8) (h : 20 ≤ a.size) :
    0 < a.size ∧ 2 < a.size ∧ 3 < a.size ∧ 8 < a.size := by omega

-- Tous les calculs intermédiaires tiennent dans un entier non signé de 16 bits.
theorem calculsBornes (debut haut bas ttl : UInt8) :
    4 * (debut.toNat % 16) ≤ 60 ∧
    256 * haut.toNat + bas.toNat ≤ 65535 ∧ ttl.toNat ≤ 255 := by
  have := haut.toNat_lt
  have := bas.toNat_lt
  have := ttl.toNat_lt
  omega

-- Une version 4 et un IHL licite correspondent aux octets 69 à 79.
theorem enTeteCorrect (b total : Nat) :
    (b / 16 = 4 ∧ 5 ≤ b % 16 ∧ 4 * (b % 16) ≤ total) ↔
    (69 ≤ b ∧ b ≤ 79 ∧ 4 * (b - 64) ≤ total) := by omega

-- La spécification exige un en-tête complet. Des octets de bourrage
-- peuvent suivre le datagramme sans changer sa longueur déclarée.
def conforme (a : Array UInt8) : Prop :=
  ∃ h : 20 ≤ a.size,
    let b := (a[0]'(by omega)).toNat
    let total := 256 * (a[2]'(by omega)).toNat + (a[3]'(by omega)).toNat
    (69 ≤ b ∧ b ≤ 79 ∧ 4 * (b - 64) ≤ total) ∧ total ≤ a.size ∧
      accepte politique (a[8]'(by omega)).toNat total

theorem validationCorrecte (a : Array UInt8) :
    verifier a = true ↔ conforme a := by
  unfold verifier conforme
  split
  · rename_i h
    simp only [h, exists_prop_of_true, Bool.and_eq_true, decide_eq_true_eq, filtreCorrect,
      ← enTeteCorrect, and_assoc]
  · rename_i h
    simp [h]

-- Le filtre de base autorise le bourrage. Le second contrôle impose la
-- structure d'un fragment, sans lire les options ni la charge utile.
def fragment (ttl : UInt8) (entete total champ : Nat) : Bool :=
  let n := total - entete
  let position := champ % 8192
  let suite := champ / 8192 % 2 == 1
  let interdit := champ / 16384 == 1
  ttl != 0 && entete ≤ total && total ≤ 65535 && champ < 32768 &&
    position ≤ (65535 - total) / 8 &&
    (!suite || n % 8 == 0) &&
    ((!suite && position == 0) || (!interdit && n > 0))

theorem capacite (total position : Nat) (h : total ≤ 65535) :
    position ≤ (65535 - total) / 8 ↔ total + 8 * position ≤ 65535 := by omega

theorem zoneLisible (ttl : UInt8) (entete total champ taille : Nat)
    (h : fragment ttl entete total champ = true) (lu : total ≤ taille) :
    entete ≤ total ∧ entete + (total - entete) ≤ taille ∧
    total + 8 * (champ % 8192) ≤ 65535 := by
  simp only [fragment, Bool.and_eq_true, decide_eq_true_eq] at h
  omega

-- Un indice relatif à la charge ne peut désigner ni l’en-tête ni le
-- bourrage. La dernière inégalité porte sur la position réassemblée.
theorem indiceCharge (ttl : UInt8) (entete total champ taille i : Nat)
    (h : fragment ttl entete total champ = true) (lu : total ≤ taille)
    (indice : i < total - entete) :
    entete ≤ entete + i ∧ entete + i < total ∧ entete + i < taille ∧
    8 * (champ % 8192) + i < 65535 - entete := by
  have borne := zoneLisible ttl entete total champ taille h lu
  omega

-- Le harnais reste absent du programme compilé sans UKLEAN_CBMC.
-- Les vingt premiers octets suffisent même si le datagramme est plus long.
def harnais (p : Politique) : String :=
  r#"
#ifdef UKLEAN_CBMC
#include <assert.h>
int main(void)
{
    size_t n;
    __CPROVER_havoc_object(&n);
    assert(!uklean_accepte(NULL, n));
    assert(!uklean_fragment(NULL, n).valide);
    assert(!uklean_charge(NULL, n).valide);
    if (n < 20u) {
        unsigned char court[n ? n : 1u];
        __CPROVER_havoc_object(court);
        assert(!uklean_accepte(court, n));
        assert(!uklean_fragment(court, n).valide);
        assert(!uklean_charge(court, n).valide);
        return 0;
    }
    unsigned char b[20];
    __CPROVER_havoc_object(b);
    const unsigned total = ((unsigned)b[2] << 8) | b[3];
    const unsigned t = b[8];
    const bool reference = b[0] >= 69u && b[0] <= 79u &&
        total >= 4u * (b[0] - 64u) && total <= n &&
"# ++
  s!"        {p.ttlMin}u <= t && t <= {p.ttlMax}u &&\n" ++
  s!"        {p.longueurMin}u <= total && total <= {p.longueurMax}u;\n" ++
  r#"    assert(uklean_accepte(b, n) == reference);
    const struct uklean_vue v = uklean_fragment(b, n);
    const unsigned position = 8u * (256u * (b[6] & 31u) + b[7]);
    const bool suite = (b[6] & 32u) != 0;
    const unsigned entete = 4u * (b[0] & 15u);
    const bool valide = reference && t != 0u && b[6] < 128u &&
        (unsigned long)total + position <= 65535ul &&
        (!suite || (total - entete) % 8u == 0u) &&
        ((!suite && !position) || (b[6] < 64u && total > entete));
    assert(v.valide == valide);
    if (v.valide) {
        assert(v.debut == entete && v.longueur == total - entete);
        assert(v.position == position && v.suite == suite);
        assert(v.debut <= n && v.longueur <= n - v.debut);
    } else {
        assert(!v.debut && !v.longueur && !v.position && !v.suite);
    }
    /* La première vérification garde le tampon minimal de vingt octets.
       Une zone distincte couvre tous les décalages de données possibles. */
    unsigned char zone[65535];
    zone[0] = b[0];
    zone[2] = b[2];
    zone[3] = b[3];
    zone[6] = b[6];
    zone[7] = b[7];
    zone[8] = b[8];
    const struct uklean_charge c = uklean_charge(zone, n);
    assert(c.valide == valide);
    if (valide && total > entete) {
        assert(c.donnees == zone + entete && c.longueur == total - entete);
        unsigned i;
        __CPROVER_havoc_object(&i);
        if (i < c.longueur) {
            assert(entete + i < total && entete + i < n);
            assert(c.donnees + i == zone + entete + i);
            assert(position + i < 65535u - entete);
        }
    } else {
        assert(!c.donnees && !c.longueur);
    }
    return 0;
}
#endif
"#

-- Les bornes du validateur proviennent de la politique certifiée.
def sourceC (p : Politique) : String :=
  r#"/* Author : Dmytro Shytyi , date 21:12:2026 */
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>

_Static_assert(CHAR_BIT == 8, "IPv4 exige des octets de huit bits.");

/*@ assigns \nothing;
    ensures (\result != 0) <==> (bas <= valeur && valeur <= haut);
*/
static bool dans_intervalle(unsigned valeur, unsigned bas, unsigned haut)
{
    return bas <= valeur && valeur <= haut;
}

/* Le pointeur désigne le début du datagramme, sans en-tête de liaison.
   Le tampon peut contenir du bourrage après la longueur IPv4.
   La somme de contrôle et le contenu des options sont hors périmètre. */
/*@ requires paquet == \null || taille < 20 ||
             \valid_read(paquet + (0 .. taille - 1));
    assigns \nothing;
    ensures (\result != 0) <==>
      (paquet != \null && taille >= 20 &&
       69 <= paquet[0] && paquet[0] <= 79 &&
       4 * (paquet[0] - 64) <= 256 * paquet[2] + paquet[3] &&
       256 * paquet[2] + paquet[3] <= taille &&
"# ++
  s!"       {p.ttlMin} <= paquet[8] && paquet[8] <= {p.ttlMax} &&\n" ++
  s!"       {p.longueurMin} <= 256 * paquet[2] + paquet[3] && 256 * paquet[2] + paquet[3] <= {p.longueurMax});\n" ++
  r#"*/
bool uklean_accepte(const unsigned char *paquet, size_t taille)
{
    if (!paquet || taille < 20u) return false;
    const unsigned debut = paquet[0];
    const unsigned ihl = debut % 16u;
    const unsigned total = 256u * paquet[2] + paquet[3];
    const unsigned ttl = paquet[8];
    return debut / 16u == 4u && ihl >= 5u &&
           4u * ihl <= total && total <= taille &&
"# ++
  s!"           dans_intervalle(ttl, {p.ttlMin}u, {p.ttlMax}u) &&\n" ++
  s!"           dans_intervalle(total, {p.longueurMin}u, {p.longueurMax}u);\n" ++
  r#"}

/* Le contrôle de base justifie les six lectures et les soustractions.
   La vue emprunte les octets du tampon de l'appelant. */
struct uklean_vue {
    unsigned debut, longueur, position;
    bool suite, valide;
};

struct uklean_vue uklean_fragment(const unsigned char *paquet, size_t taille)
{
    const struct uklean_vue rejet = {0};
    if (!uklean_accepte(paquet, taille) || !paquet[8]) return rejet;
    const unsigned entete = 4u * (paquet[0] % 16u);
    const unsigned total = 256u * paquet[2] + paquet[3];
    const unsigned champ = 256u * paquet[6] + paquet[7];
    const unsigned position = champ % 8192u;
    const bool suite = (champ & 8192u) != 0;
    const unsigned longueur = total - entete;
    if (champ >= 32768u || position > (65535u - total) / 8u ||
        (suite && longueur % 8u) ||
        ((suite || position) && ((champ & 16384u) || !longueur))) return rejet;
    return (struct uklean_vue){entete, longueur, 8u * position, suite, true};
}

/* Vue empruntée. Le tampon doit rester lisible pendant toute la durée
   d’utilisation. Un paquet valide sans données garde un pointeur nul. */
struct uklean_charge {
    const unsigned char *donnees;
    unsigned longueur;
    bool valide;
};

struct uklean_charge uklean_charge(const unsigned char *paquet, size_t taille)
{
    const struct uklean_vue v = uklean_fragment(paquet, taille);
    if (!v.valide || !v.longueur) return (struct uklean_charge){NULL, 0u, v.valide};
    return (struct uklean_charge){paquet + v.debut, v.longueur, true};
}
"# ++ harnais p

def sourceExacte (fichier : ByteArray) : Bool :=
  fichier == (sourceC politique).toUTF8

-- L'égalité porte sur le fichier et la correction fonctionnelle sur le modèle.
-- La sémantique du compilateur C reste hors de cette preuve.
theorem certificatSource (fichier : ByteArray) (h : sourceExacte fichier = true) :
    fichier = (sourceC politique).toUTF8 ∧
    ∀ a : Array UInt8, verifier a = true ↔ conforme a :=
  ⟨beq_iff_eq.mp h, validationCorrecte⟩

end ExtractionC

-- Lancer avec lean --run CertificatGenere.lean Validateur.c
def main (args : List String) : IO Unit := do
  let [chemin] := args | throw (IO.userError "Indiquer le chemin du fichier C.")
  let fichier ← IO.FS.readBinFile chemin
  unless ExtractionC.sourceExacte fichier do
    throw (IO.userError "Le fichier C diffère du modèle de la politique.")
  IO.println "Source C conforme octet par octet."

-- Author : Dmytro Shytyi , date 21:12:2026
import Std

/- Pour chaque énoncé litigieux, isoler la relation qui sépare deux lectures.
   Les preuves portent sur les contraintes écrites ci-dessous. Le choix de ces
   contraintes à partir de la phrase ukrainienne reste vérifiable par le lecteur. -/
namespace Lectures

-- 19. Une dizaine et une douzaine utilisent des unités différentes.
theorem dizaines :
    (3 * 4 * 7 / 10 : Rat) = 42 / 5 ∧ (3 * 4 * 7 / 12 : Rat) = 7 := by
  decide +kernel

-- 94. Sur une même distance, la vitesse multipliée par la durée reste constante.
def vitesse : Rat := 400 / (38 + 2) * (1 + 10 / 100)
theorem course : vitesse * (400 / 11) = 400 ∧ vitesse * 36 ≠ 400 := by
  decide +kernel

-- 120. Le salaire de Laila est la base de la comparaison initiale.
theorem baseSalaire :
    (40000 / (1 + 30 / 100) : Rat) * (1 + 30 / 100) = 40000 ∧
    (40000 * (1 - 30 / 100) : Rat) * (1 + 30 / 100) ≠ 40000 := by
  decide +kernel

-- 183. Les deux relations déterminent déjà les âges, avant de lire l'âge annoncé.
theorem deuxAges (jean marc : Int) (ecart : jean = marc + 2)
    (passe : 2 * (marc - 2 - 5) = jean - 2) :
    jean = 16 ∧ marc = 14 ∧ jean ≠ 30 := by
  omega

-- 256. Au plus huit des huit enclos choisis étaient occupés avant la livraison.
theorem enclos (occupes : Nat) (borne : occupes ≤ 8) :
    20 * occupes + 8 * (40 / 20) ≤ 176 := by
  omega

-- 291. La division donne un rationnel qui ne peut compter des médailles entières.
theorem rapport :
    (22 + (22 - 5) : Rat) / 10 = 39 / 10 ∧ (22 + (22 - 5) : Nat) % 10 ≠ 0 := by
  decide +kernel

-- 307. Les deux parts égales constituent ensemble la moitié du reste.
theorem pains (apresMidi soir : Nat) (egalite : apresMidi = soir)
    (moitie : 2 * (apresMidi + soir) = 60 - 2 * 60 / 3) : apresMidi = 5 := by
  omega

-- 369. Les points gagnés se rajoutent au score de départ.
theorem score (avant : Nat) (triple : avant + 14 = 3 * 8) : avant = 10 := by
  omega

-- 404. Exprimer l'énergie en Wh avant de passer aux kWh.
def energieWh (heures : Nat) := 900 * heures * 30
theorem climatisation :
    energieWh 8 - energieWh (8 - 5) = 135 * 1000 ∧ energieWh (8 - 5) = 81 * 1000 := by
  decide

-- 455. Chaque personne consomme la même quantité par jour.
theorem pommes (marin nancy : Nat) (premier : marin = 4) (meme : nancy = marin) :
    (marin + nancy) * 30 = 240 := by
  omega

-- 513. Quelle longueur de tour imposerait la réponse du corrigé ?
theorem longueurRequise (metres : Nat) :
    60 * 8 * metres = 120 * 1000 ↔ metres = 250 := by
  omega

-- 650. Le multiplicateur s'applique au total intermédiaire.
theorem mentions (intermediaire : Nat) (facteur : intermediaire = 70 * 2000) :
    intermediaire + 20000 = 160000 := by
  omega

-- 655. Le nombre de boîtes entières doit couvrir toutes les demi-portions.
theorem boites (nombre : Nat) : 2 * 10 * nombre ≥ 16 * 3 ↔ nombre ≥ 3 := by
  omega

-- 676. Une seule variation d'effectif précède le départ des trois chiens.
theorem jouets (avant apres : Nat) (arrivee : avant = 4 + 8)
    (doublement : apres = 2 * avant) : apres - 3 = 21 := by
  omega

-- 707. Le premier versement est acquis à l'instant de la question.
theorem collecte (taux reste : Nat) (deja : 3 * taux = 2100)
    (objectif : 2100 + reste * taux = 6300) : reste = 6 := by
  have tarif : taux = 700 := by omega
  rw [tarif] at objectif
  omega

-- 750. La taille d'un groupe et le nombre de groupes jouent des rôles distincts.
theorem groupes (taille autres : Nat) (repartition : 6 * taille = 54)
    (demande : 6 + autres = 12) : taille = 9 ∧ autres = 6 := by
  omega

-- 769. La proportion n'est donnée que pour la première heure.
def livres (suiteEzra suiteAhmed : Nat) := 300 + 300 / 2 + suiteEzra + suiteAhmed
theorem lectures :
    livres 0 0 = 450 ∧ livres 150 0 = 600 ∧ livres 150 (150 / 2) = 675 := by
  decide

-- 815. Les quatre joueurs paient séparément, en pièces de 25 cents.
theorem arcade (jack ami1 ami2 ami3 : Nat)
    (j : 20 * jack = 240) (a : 10 * ami1 = 240)
    (b : 10 * ami2 = 240) (c : 30 * ami3 = 240) :
    25 * (jack + ami1 + ami2 + ami3) = 1700 := by
  omega

-- 824. Le premier score de Julia sert à déduire le second de Sasha.
theorem matchs (julia sasha2 : Nat) (premier : julia + 4 = 14)
    (second : sasha2 + 6 = julia) : 14 + sasha2 = 18 := by
  omega

-- 975. Le taux de rémunération qu'imposeraient cinq heures de travail est unique.
theorem salaireRequis (dollarsParHeure : Nat) :
    5 * dollarsParHeure + 14 = 18 + 13 + 8 ↔ dollarsParHeure = 5 := by
  omega

-- 1043. Garder le gain entier de la deuxième course dans la troisième perte.
def gain : Rat := 2 * 5 + 1
theorem courses :
    (5 - gain + 3 / 2 * gain) / 3 = 7 / 2 ∧
    (5 - gain + 3 / 2 * (gain - 1)) / 3 = 3 := by
  decide +kernel

-- 1310. Chaque supplément est relatif au don de la personne citée.
theorem dons (kim alexandra maryam sarah : Nat)
    (a : alexandra = 430) (k : kim = alexandra + 320)
    (s : sarah = 300) (m : maryam = sarah + 400) :
    kim + alexandra + maryam + sarah = 2180 := by
  omega

end Lectures

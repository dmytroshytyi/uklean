-- Author : Dmytro Shytyi , date 20:12:2026
import Std

namespace Contexte

-- Le vocabulaire commun aux trois lectures est annoté à la main.
inductive Sujet where
  | soir
  | lumiere

inductive Geste where
  | monter
  | tournerAGauche

inductive Image where
  | apprendACompter (sujet : Sujet) (lieu : String)
  | aChaqueEtape (sujet : Sujet) (gestes : List Geste)
  | commeSi (sujet : Sujet) (impression : String)

def ouverture : Image :=
  .apprendACompter .soir "У будинку навпроти"

def mouvement : Image :=
  .aChaqueEtape .lumiere [.monter, .tournerAGauche]

-- « Наче » marque une comparaison. La lumière ne reçoit aucune faculté de mémoire.
def comparaison : Image :=
  .commeSi .lumiere "згадувало дорогу до тебе"

end Contexte

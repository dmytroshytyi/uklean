<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Une règle de réception IPv4

Le filtre porte sur deux champs de l’en-tête. Le TTL va de 0 à 255 et la
longueur totale de 0 à 65 535 octets. Les intervalles incluent leurs bornes.
Une règle de filtrage ne décrit pas à elle seule un routeur.

Après `make vesum` et `make build/uklean`, essayer la règle suivante.

```sh
printf '%s\n' 'Прийняти пакет IPv4, якщо TTL від 2 до 255 і довжина від 20 до 1500 байтів.' > build/v1.txt
build/uklean semantique --auto < build/v1.txt > build/Regle.lean
lean build/Regle.lean
build/uklean politique traduire < build/v1.txt
make test-politique
```

La commande de traduction accepte une ligne dans chacune des trois
langues ou une définition littérale de la forme
`def politique : Politique := ⟨2, 255, 20, 1500⟩`. Les quatre écritures
produisent le même arbre. Un terme Lean quelconque, du code ajouté ou un
intervalle vide provoque un refus. Le texte fourni ne s’exécute jamais.
L’entrée ukrainienne est la référence pour la vérification.

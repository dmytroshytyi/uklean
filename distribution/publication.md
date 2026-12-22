<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
**uklean | Auteur — Dmytro Shytyi**

Le fichier `uklean-linux-x86_64` réunit le compilateur C17, l’atelier local, les données ukrainiennes, Lean 4.37.1 et le contrôle du C17. Il fonctionne hors ligne sur Linux x86-64. La construction et les essais de publication utilisent Ubuntu 24.04.

Télécharger le fichier, puis lancer les commandes suivantes.

~~~sh
chmod +x uklean-linux-x86_64
./uklean-linux-x86_64 --version
./uklean-linux-x86_64 atelier
~~~

Ouvrir http://127.0.0.1:8765/ dans un navigateur. Prévoir 2 Gio libres pour le cache privé au premier démarrage. Le terminal accepte aussi la commande `semantique --auto`.

Les données VESUM sont attribuées à Andriy Rysin, Vasyl Starko et l’équipe BrUK. Elles sont distribuées sous [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/). La commande `--licences` affiche les mentions des composants embarqués.

This product includes software developed by Daniel Kroening, Edmund Clarke, Computer Science Department, University of Oxford, Computer Science Department, Carnegie Mellon University.

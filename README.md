<!-- Author : Dmytro Shytyi , date 20:12:2026 -->

[Українська](README.uk.md) · **Français** · [English](README.en.md)

# uklean

uklean transforme des énoncés ukrainiens en code Lean 4. Le compilateur C17 s’appuie sur le dictionnaire VESUM pour identifier les mots et leurs relations. Lean vérifie ce qui découle du modèle obtenu. Vérifiez que ce modèle traduit bien votre énoncé.

Auteur — Dmytro Shytyi

## L’arithmétique du soir

<a href="https://github.com/dmytroshytyi/uklean"><img src="demo/ArithmetiqueDuSoir.svg#fr" width="100%" alt="Une fenêtre s’allume, puis trois de plus, puis cinq, puis sept… Les cent fenêtres restent allumées. Le regard en retient une seule."></a>

[Lire le poème strophe par strophe et consulter les preuves Lean 4](https://raw.githack.com/dmytroshytyi/uklean/main/demo/ArithmetiqueDuSoir.html#fr)

## [Ouvrir l’atelier](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Atelier.html)

Si raw.githack.com affiche un avertissement, cliquez sur **Open the page**. Saisissez votre propre texte en ukrainien ou collez cet exemple.

> В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?

Olena reçoit 5 pommes et en a donc **17**. Remplacez la deuxième phrase par `Олена віддала Оксані 5 яблук.` Les terminaisons des prénoms inversent les rôles. Cette fois, Olena donne 5 pommes et il lui en reste **7**.

L’atelier génère le code dans le navigateur. Pour le vérifier en ligne, choisissez « Exécuter dans Lean Playground ».

## Utiliser uklean hors ligne sous Linux x86-64

Téléchargez `uklean-linux-x86_64` depuis [GitHub Releases](https://github.com/dmytroshytyi/uklean/releases/latest). Comparez le résultat de `sha256sum uklean-linux-x86_64` à l’empreinte publiée. Prévoyez 2 Gio pour le cache.

```sh
chmod +x uklean-linux-x86_64
./uklean-linux-x86_64 atelier
```

Ouvrez [l’atelier local](http://127.0.0.1:8765/). Lean vérifie le code sur votre machine. Pour arrêter le serveur, appuyez sur Ctrl+C.

<a id="premier-essai"></a>

## Compiler les sources

Sous Ubuntu 24.04 x86-64, prévoyez 6 Go libres et les paquets `build-essential git python3 libssl-dev curl bzip2 zstd`.

```sh
git clone --recurse-submodules=tiers/dict_uk --shallow-submodules https://github.com/dmytroshytyi/uklean.git
cd uklean
sh scripts/lean.sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
make vesum
make
make test-don
```

`make test-don` vérifie la réponse **17** et le rejet d’une preuve modifiée. Lancez `make atelier` pour démarrer le serveur local.

## Pour aller plus loin

- [Exemples dans l’atelier](docs/atelier.md) · [Règles personnalisées](docs/relations.md)
- [Terminal et service Linux](docs/distribution.md) · [Architecture](docs/architecture.md) · [Tests](docs/validation.md)

Le code et la documentation d’origine sont sous [licence Apache-2.0](LICENSE). Les [données VESUM](docs/vesum.md) sont sous **CC BY-NC-SA 4.0**. Consultez les [mentions d’attribution](NOTICE) et les [licences des dépendances](docs/dependances.md).

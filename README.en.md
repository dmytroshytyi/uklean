<!-- Author : Dmytro Shytyi , date 20:12:2026 -->

[Українська мова](README.uk.md) | [La langue française](README.md) | [English language](README.en.md)

# uklean

The C17 compiler uses VESUM to analyse Ukrainian text and builds a model from the relations it recognises. Lean 4 checks the properties expressed in the model.

Author — Dmytro Shytyi

[Registration and downloads](docs/inscription.md) | [Linux installation](docs/distribution.md)

The portal requires a verified GitHub email, LinkedIn sign-in and a phone number confirmed by Telegram.
Sign the declaration to use uklean exclusively for positive purposes.
Read-only cloning and downloads open automatically. Enforcement across all
downloads requires the planned transition to a private source repository.

## The Arithmetic of Dusk

[![One window lights up, then three more, then five, then seven… All hundred stay lit. The eye singles out one.](demo/ArithmetiqueDuSoir.svg#en)](https://raw.githack.com/dmytroshytyi/uklean/main/demo/ArithmetiqueDuSoir.html#en)

[Read the poem stanza by stanza and explore the Lean 4 proofs](https://raw.githack.com/dmytroshytyi/uklean/main/demo/ArithmetiqueDuSoir.html#en)

The gold line marks the verse that matches the Lean 4 code below the scene. In `Recit.lean`, uklean reconstructs the count from nine lines of the poem. `Contexte.lean` contains the handwritten annotations for the imagery of evening and light.

## [Open the workshop](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Atelier.html)

Start with your own text. The input is empty and the workshop has no stored answers. Review the words, relations and assumptions whenever the meaning is uncertain.

Free text is welcome. The available reasoning depends on the implemented rules. Reproducing the words of a statement does not prove its truth.

[Trilingual analysis](docs/ancrage.md) | [Protocols and policies](docs/politiques.md) | [Coverage](docs/corpus.md)

Start a block with `Відношення.` to [define your own relations](docs/relations.md).
Rules can join several facts, follow chains and bind an unfamiliar verb to a
variable. This mode runs without querying VESUM. For an unresolved goal,
the engine can suggest a rule from examples and prove what follows if the rule holds.
[Worked examples](docs/exploration.md) show how to find a missing fact,
distinguish competing hypotheses, generalize several premises, transfer a
rule through explicit domain correspondences and reuse rules in another task.
[Combined reasoning](docs/raisonnement.md) tests several assumptions together,
shows each derivation and checks which individual removals change an answer.

## Architecture

The Ukrainian statement determines the rule to be proved. The C17 compiler uses VESUM to analyse the words and a controlled grammar to interpret the sentence. It then looks for a witness, a set of values that satisfies all the hypotheses.

The compiler uses the French and English translations for triangulation. For each translation, Lean 4 checks the hypotheses and the conclusion separately against the Ukrainian original. After checking all four equivalences, Lean proves the Ukrainian rule.

The compiler writes the verified module to standard output. An unsupported word, an unresolved ambiguity, a disagreement or a missing witness stops compilation.

![Ukrainian as the reference language with French and English for triangulation](docs/architecture.en.svg)

## Getting started

On x86_64 Linux, install Git, GNU Make 4.3+, Python 3, a C17 compiler, the C.UTF-8 locale, the OpenSSL 3 development headers (libssl-dev on Debian), curl, sha256sum, bzip2, tar and zstd. The installation script installs Lean 4.37.1 in the project directory and verifies its checksum. Allow 6 GB of free space for the build and its dependencies.

Compiling sentences requires [VESUM 6.8.6](docs/vesum.md). Its data is licensed under CC BY-NC-SA 4.0. Check that you have the necessary rights before any commercial use.

After cloning, save the Ukrainian text as UTF-8 in `entree.txt` at the repository root.

~~~sh
git clone https://github.com/dmytroshytyi/uklean.git
cd uklean
git submodule update --init --recursive --single-branch --depth=1 --jobs=4
sh scripts/lean.sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
make vesum
make
build/uklean analyser < entree.txt > build/Analyse.lean && lean build/Analyse.lean
build/uklean semantique --auto < entree.txt > build/Resultat.lean && lean build/Resultat.lean
~~~

The `analyser` command preserves the text, lists possible lexical readings and examines the stated facts. In the workshop, select “Analyse Ukrainian text”. Use `semantique --auto` for calculations or models.

## Running the tests

~~~sh
make test
make verification
make sanitizers
~~~

The first command tests the C modules. The second adds Lean verification and end-to-end tests. The third rebuilds the project with AddressSanitizer and UndefinedBehaviorSanitizer.

Two additional tests are available. The `make test-tagtext` command compares the Ukrainian analyses with those produced by TagText. The `make test-comparaisons` command checks all six relations using the values 0, 1 and 2. Both tests require Python 3. The first also requires Java 21.

## Technical guides in French

- [How the compiler processes a sentence and what the proof covers](docs/conformite.md)
- [UML architecture and guide to making changes](docs/architecture.md)
- [Semantic rules and proofs for counting problems](docs/semantique.md)
- [Run the interactive demo](docs/atelier.md)
- [Grammar, limits and diagnostics](docs/grammaire.md)
- [Lexical graph condensation](docs/miroir.md)
- [VESUM data and licence](docs/vesum.md)
- [Verification and deployment requirements](docs/validation.md)
- [Dependencies and third-party licences](docs/dependances.md)

## Licence

The original code and documentation are available under the [Apache-2.0 licence](LICENSE).
See the [attribution notices](NOTICE) and [third-party terms](docs/dependances.md).
The code licence grants no additional rights to the VESUM data.
For commercial use of the compiler with this data, obtain the necessary rights from the rights holders.

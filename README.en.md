<!-- Author : Dmytro Shytyi , date 20:12:2026 -->

[Українська мова](README.uk.md) | [La langue française](README.md) | [English language](README.en.md)

# uklean

The same mathematical idea can be expressed in several ways. The uklean project explores how the meaning of a Ukrainian statement carries over into its French and English translations.

The first examples use natural numbers. They combine addition, six comparison relations and implications.

## Demonstrations

### 1. [The Arithmetic of Dusk](https://rawcdn.githack.com/dmytroshytyi/uklean/f1f30864b50a48cfa4dc09fae657ac5805436532/demo/ArithmetiqueDuSoir.html)

1. uklean handles the arithmetic.
2. The proof by induction and the formal interpretation of the final line were added manually for this demonstration.

### 2. [Interactive demo](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#libre)

[Groups and activities](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#groupes) | [Objects on a tree](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#support) | [Volume of water](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#volume)

Change the numbers, activity or location. The calculation shows what was counted. A suggested answer is checked separately.

[Apply a rule to a new subject](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#inference). The same person must satisfy every condition on that variable. Each answer lists its supporting clauses.

Try “Якщо хтось уважний, то він читає. Олег уважний. Чи читає Олег?” Change only the name in the question to see which conclusion remains open. [Evaluation and limits](docs/mesurer.md).

[Infer an answer](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#discours) from conditions in your text. Remove “Марія читає книжку.” and the answer becomes undetermined. [Track a movement](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#trajet) to distinguish the origin, the destination and the group total.

[Infer a rule](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#synthese) from examples. When [two rules](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#ambiguite) predict different results, Lean checks both. An [unspecified count](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#contraintes) remains a variable.

[Connect quantities](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#dependances), [convert invented units](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#conversions) or [score a game](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#points). Move the question, rename the objects or change their relationships in the same text.

[Define a packet](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#paquet). The text defines the fields, their widths and the rules. Change the counter from 9 to 1 to trigger a rejection.

[Describe transitions](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#automate). Change the states and events in the text. Lean checks every step in the trace.

[Build the IPv4 model](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#ipv4) in the same text field. The request “побудувати математичну модель інтернет протоколу версії чотири” produces a [Lean 4 program](lean/IPv4.lean) that validates a datagram and simulates one hop. The TTL falls from 64 to 63. Try “Змоделюй IPv4 з TTL 10” to change the initial value.

[Fragment and reassemble](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#mtu) the 115-byte packet. An MTU of 68 produces two fragments. The [model](docs/atelier.md#construire-un-modèle-de-protocole) checks options and reconstructed data.

[Try an equation](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#algebre), [a discount](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#remise) or [fractions](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#fractions). For `3(x + 4) = 42`, the reader finds `x = 10`. Lean substitutes 10 for x and checks the equality. Try replacing 42 with 54.

After the corrections, all [6,301 Kmit Math 5 exercises](docs/kmit.md) matched the reference answers without prepared formulas. These generated variants cover 35 fifth-grade maths skills.

[Open the problem workbook](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#cahier/1). Each of the [1,319 exercises has a prepared formula](docs/cahier.md). In problem 1, change the number of eggs from 16 to 21. Revenue rises from 18 to 28. You can edit the numbers, formula and extra assumptions.

Paste any of the 1,319 workbook problems into “Custom text”. The demo now shows a calculation or explains why the question has no unique answer. A problem number identifies any use of a prepared formula. [Try the rules alone](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#regles).

Problem 513 leaves out the lap length. Entering 0.4 km gives 192 ml. [The 22 reviewed cases](docs/cahier.md#coller-une-question) distinguish missing information, contradictions and assumptions in the reference solutions.

Enter or paste Ukrainian text in “Custom text”. The Lean 4 code appears after a short pause. Analysis runs in the browser without a language model. Ordinary prose requires no translations.

Enter a question or choose “Geometry”.

> Скільки кутів в прямокутній квартирі?

Lean counts pairs of endpoints along the two axes of a rectangle and returns **4**. The outline excludes interior partitions. If the floor plan has no specified shape, the demo asks for clarification.

Try changing just the question.

> Було 4 книги. Додали ще 3 книги. Скільки книг додали?

The question asks how many books were added. The answer is `3`. Change it to “Скільки книг стало?” to ask for the new total. Lean evaluates `4 + 3` and returns `7`. You can also try problems about ages, purchases, discounts and proportions.

Try two consecutive changes in price.

> Ціна 100 грн. Її підвищили на 20%, потім знизили на 20%. Яка тепер ціна?

The increase brings the price to 120 hryvnias. The discount applies to that new price. Lean returns **96**.

[Count the ducklings’ calls](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#repetitions). Twenty-three ducklings quack twice each. Lean checks `23 * 2 = 46`. With “загалом 2 рази”, two is the total for the whole group.

[Linked quantities](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#reseau) shows how the reader works back through a chain of comparisons. It also tracks transfers between people and checks equations by substitution.

With the workbook removed, [the standalone reader](docs/corpus.md) matched 532 of 1,319 reference answers, up from 421. It also produced one justified alternative and two formulas with a missing quantity. The remaining 784 prompts have no solution in this mode.

> Кіт спить. Я читаю книжку.

VESUM suggests the base forms of the words. Lean checks that the original text can be restored exactly and prints `description`. Add “Чи читаю я книжку?” to query these statements. “Words and lemmas only” still returns the count of five words.

Select “Words and lemmas only” to read a passage without performing arithmetic. Running this module in Lean Playground sends the full text to the service. For private material, use `make atelier`.

For an arithmetic example, select “The wind of the stars”.

> Третя зірка зберегла двадцять п’ять мрій, а ранковий вітер приніс ще шість. Скільки мрій?

The compiler generates `#eval (25 + 6 : Nat)`. Lean 4 returns `31`. Replace “приніс ще” with “забрав” and generate the code again. The calculation changes to `25 - 6` and the result becomes `19`.

Choose “Masha and Vasyl” in the menu to try “У Маші 3 яблука, у Василя 5 яблук. Скільки яблук всього?” The total is `8`. Ask about Vasyl alone to get `5`.

Select “Run in Lean Playground” and open “All Messages”. Run `make atelier` to execute Lean locally. Lean checks the calculation. Compare the formula with the original wording, especially when using automatic translations. If information is missing, clarify the wording or enter the expression manually.

## Checked policies and documentation

[Compare two Ukrainian IPv4 policies](docs/politiques.md), ask a yes/no question about a disputed bound, or generate a C17 filter. Lean checks the smallest distinguishing input. The [guide](docs/politiques.md#extraire-et-contrôler-un-filtre-c17) explains what the model proves and how to check the emitted source. State machines and a fragment of Lean arithmetic also have Ukrainian, French and English renderings.

## Architecture

The Ukrainian statement determines the rule to be proved. The C17 compiler uses VESUM to analyse the words and a controlled grammar to interpret the sentence. It then looks for a witness, a set of values that satisfies all the hypotheses.

The compiler uses the French and English translations for triangulation. For each translation, Lean 4 checks the hypotheses and the conclusion separately against the Ukrainian original. After checking all four equivalences, Lean proves the Ukrainian rule.

The compiler writes the verified module to standard output. An unsupported word, an unresolved ambiguity, a disagreement or a missing witness stops compilation.

![Ukrainian as the reference language with French and English for triangulation](docs/architecture.en.svg)

## Getting started

On x86_64 Linux, install Git, GNU Make 4.3+, Python 3, a C17 compiler, the C.UTF-8 locale, the OpenSSL 3 development headers (libssl-dev on Debian), curl, sha256sum, bzip2, tar and zstd. The installation script installs Lean 4.37.1 in the project directory and verifies its checksum. Allow 6 GB of free space for the build and its dependencies.

Compiling sentences requires [VESUM 6.8.6](docs/vesum.md). Its data is licensed under CC BY-NC-SA 4.0. Check that you have the necessary rights before any commercial use.

~~~sh
git clone https://github.com/dmytroshytyi/uklean.git
cd uklean
git submodule update --init --recursive --single-branch --depth=1 --jobs=4
sh scripts/lean.sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
make vesum
make
build/uklean --trace < exemples/transitivite.txt > build/Transitivite.lean
lean build/Transitivite.lean
~~~

If the required version of Lean is already on your PATH, you can skip the installation and PATH configuration steps. If you have already cloned the repository, start with the `git submodule update` command from the project directory. This command limits the amount of history downloaded and checks out the versions recorded in the project. If the connection drops, run the same command again.

## Understanding an example

The input contains three lines in the following order. The first is Ukrainian, the second French and the third English. Each sentence ends with a period. The file may begin with the header shown in the example files.

~~~text
Число x плюс число 1 більше від числа x.
Le nombre x plus le nombre 1 est supérieur au nombre x.
The number x is less than the number 1 plus the number x.
~~~

The first two sentences yield `x + 1 > x`. The third yields `x < 1 + x`. The comparator allows the operands of a comparison to switch places if the relation is reversed. It also allows the terms of a sum to switch places. Lean then verifies the equivalence and proves the theorem for every natural number x.

Replacing 1 with 2 in the French sentence alone gives another true statement. This change alters the calculation that the statement asks the compiler to verify. uklean rejects the change before invoking Lean. It also rejects the input if both translations replace 1 with 2. Neither translation can override the reference statement.

## Using the dictionary

Run uklean from the repository root. It reads the dictionary export at `build/dict_corp_vis.txt` and the semantic tables in the `tiers/dict_uk` submodule. The `--vesum` option changes only the location of the export. The compiler verifies the entire export and then requires exactly one compatible analysis for each Ukrainian lexical item. If the export is missing or has changed, the compiler exits with code 5 and writes nothing to standard output.

The grammar specifies which constructions are allowed. VESUM supplies the morphological analyses. The mathematical rules give the expressions their meaning.

~~~sh
build/uklean --vesum build/dict_corp_vis.txt < exemples/egalite.txt > build/Egalite.lean
make test-vesum
~~~

## Examining a lexical cycle

~~~sh
build/uklean miroir < exemples/cycle.tsv > build/Miroir.lean
~~~

For every accepted set of three sentences, the module already contains a graph of the Ukrainian lemmas. The `miroir` command reads previously identified relations and works without a dictionary. It preserves the names and relations, groups words that can reach each other in both directions and proves that there are no cycles between groups. This analysis is independent of the arithmetic proofs.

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
- [Reproduce the demo from scratch](docs/demonstration.md)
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

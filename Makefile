# Author : Dmytro Shytyi , date 20:12:2026
CC ?= cc
CFLAGS ?= -O2 -g -D_FORTIFY_SOURCE=2 -fstack-protector-strong
CPPFLAGS += -Isrc -Ibuild -D_POSIX_C_SOURCE=200809L
WARN = -std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -Werror
OUT ?= build
LIER = $(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) $(filter %.c %.o,$^) $(LDFLAGS) $(LDLIBS)
COMPILE = $(LIER) -o $@
LDLIBS += -lcrypto

.PHONY: test
test: test-ir $(OUT)/test-continu $(OUT)/test-variation dictionnaire $(OUT)/test-formule $(OUT)/test-dag $(OUT)/test-morpho $(OUT)/test-miroir $(OUT)/test-langue $(OUT)/test-logique
	$(OUT)/test-continu
	$(OUT)/test-variation
	$(OUT)/test-formule
	$(OUT)/test-dag
	$(OUT)/test-morpho
	$(OUT)/test-miroir 2>$(OUT)/miroir.log || { cat $(OUT)/miroir.log; exit 1; }
	$(OUT)/test-langue $(EXEMPLES)
	$(OUT)/test-logique

$(OUT)/test-continu: tests/continu.c src/registre_subdivision.c src/ir_rat.c $(wildcard src/*.h) | $(OUT)
	$(COMPILE)

.PHONY: test-ir
test-ir: $(OUT)/test-ir $(OUT)/test-ir-lean
	$(OUT)/test-ir
	$(OUT)/test-ir-lean > $(OUT)/Registre.lean
	test "$$(lean -DwarningAsError=true $(OUT)/Registre.lean)" = 118

$(OUT)/test-ir-lean: tests/ir_lean.c $(wildcard src/ir_*.c src/ir_*.h) build/genres.inc | $(OUT)
	$(COMPILE)

$(OUT)/test-ir: tests/ir.c $(wildcard src/ir_*.c src/ir_*.h) build/genres.inc | $(OUT)
	$(COMPILE)

$(OUT):
	mkdir -p $@

build/traces.inc: politique/Traces.lean | build
	od -An -v -tu1 $< | awk '{ for (i=1;i<=NF;i++) printf "%s,", $$i; print "" }' > $@.tmp
	mv $@.tmp $@

$(OUT)/uklean: build/traces.inc
.PHONY: test-traces
test-traces: $(OUT)/uklean
	sh tests/traces.sh $(OUT)/uklean
verification: test-traces

build/proposition.inc: lean/Proposition.lean | build
	od -An -v -tu1 $< > $@.octets
	awk '{ for (i=1;i<=NF;i++) printf "%s,", $$i; print "" }' $@.octets > $@.tmp
	mv $@.tmp $@
	rm -f $@.octets

build/inference.inc: lean/Inference.lean scripts/inference.py | build
	python3 -B scripts/inference.py

build/relations.inc: lean/Relations.lean | build build/choix.inc
build/choix.inc: lean/Choix.lean | build
build/relations.inc build/choix.inc:
	sed '1,2d' $< | od -An -v -tu1 | awk '{ for (i=1;i<=NF;i++) printf "%s,", $$i; print "" }' > $@.tmp
	mv $@.tmp $@

build/don.inc: lean/Don.lean | build
build/ferme.inc: lean/Ferme.lean | build
build/pareto.inc: lean/Pareto.lean | build
build/continu.inc: lean/Continu.lean | build
build/variation.inc: lean/Variation.lean | build
build/don.inc build/ferme.inc build/pareto.inc build/continu.inc build/variation.inc:
	od -An -v -tu1 $< | awk '{ for (i=1;i<=NF;i++) printf "%s,", $$i; print "" }' > $@.tmp
	mv $@.tmp $@

.PHONY: test-relations
test-relations: $(OUT)/uklean
	lean -DwarningAsError=true -o $(OUT)/Relations.olean lean/Relations.lean
	LEAN_PATH=$(OUT) lean -DwarningAsError=true lean/Choix.lean
	python3 -B tests/relations.py $(OUT)/uklean
verification: test-relations

.PHONY: test-don
test-don: $(OUT)/uklean
	sh tests/don.sh $(OUT)/uklean
verification: test-don

.PHONY: test-ferme
test-ferme: $(OUT)/uklean
	sh tests/ferme.sh $(OUT)/uklean
verification: test-ferme

build/ancrage.inc: lean/Ancrage.lean | build
	od -An -v -tu1 $< > $@.octets
	awk '{ for (i=1;i<=NF;i++) printf "%s,", $$i; print "" }' $@.octets > $@.tmp
	mv $@.tmp $@
	rm -f $@.octets

build/ipv4.inc: lean/IPv4.lean scripts/ipv4.py | build
	python3 -B scripts/ipv4.py

# Les trois programmes partagent les mêmes objets. Chaque profil conserve
# son répertoire pour ne jamais mélanger les contrôles mémoire et le binaire usuel.
SOURCES = $(filter-out src/main.c,$(wildcard src/*.c))
OBJETS = $(patsubst src/%.c,$(OUT)/obj/%.o,$(SOURCES))
INCLUSIONS = build/relations.inc build/don.inc build/ancrage.inc build/ferme.inc build/pareto.inc build/continu.inc build/variation.inc build/proposition.inc build/ipv4.inc build/inference.inc build/geometrie.inc $(FORMES)

$(OUT)/obj:
	mkdir -p $@

$(OUT)/obj/%.o: src/%.c Makefile | $(OUT)/obj
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -MMD -MP -c $< -o $@

-include $(OBJETS:.o=.d)

$(OUT)/test-variation: tests/variation.c $(OBJETS) $(wildcard src/*.h) | $(OUT)
	$(COMPILE)

$(OUT)/test-formule: tests/formule.c
$(OUT)/diagnostic-lecteurs: tests/diagnostic.c
$(OUT)/test-formule $(OUT)/diagnostic-lecteurs: $(OBJETS) $(wildcard src/*.h) | $(OUT)
	$(COMPILE)

$(OUT)/test-dag: tests/dag.c src/dag.c src/dag.h | $(OUT)
	$(COMPILE)

$(OUT)/test-morpho: tests/morpho.c src/morpho.c src/morpho.h src/empreinte.h | $(OUT)
	$(COMPILE)

.PHONY: vesum test-vesum
vesum:
	sh scripts/vesum.sh

test-vesum: dictionnaire $(OUT)/test-morpho
	$(OUT)/test-morpho build/dict_corp_vis.txt

$(OUT)/test-miroir: tests/test_miroir.c src/miroir.c src/miroir.h src/entete.h | $(OUT)
	$(COMPILE)

EXEMPLES = $(addprefix exemples/,transitivite.txt somme.txt borne.txt negation.txt egalite.txt)
LANGUE = src/lexique.c src/lexique.h src/ukrainien.c src/lecture.c src/grammaire.c src/morpho.c src/morpho.h src/empreinte.h src/langue.h src/entete.h
$(OUT)/test-langue: tests/langue.c $(LANGUE) | $(OUT)
	$(COMPILE)

$(OUT)/test-logique: tests/logique.c src/logique.c src/logique.h src/langue.h | $(OUT)
	$(COMPILE)

PREUVE = src/logique.c src/preuve.c src/verification.c src/preuve.h src/logique.h src/langue.h src/entete.h
$(OUT)/test-preuve: tests/preuve.c $(PREUVE) | $(OUT)
	$(COMPILE)

.PHONY: test-lean
test-lean: $(OUT)/test-preuve
	lean -DwarningAsError=true -o $(OUT)/Documenter.olean lean/Documenter.lean
	LEAN_PATH=$(OUT) lean -DwarningAsError=true tests/Documenter.lean
	cat lean/IPv4.lean tests/IPv4.lean | lean --stdin -DwarningAsError=true > $(OUT)/ipv4.log
	test "$$(cat $(OUT)/ipv4.log)" = 63
	lean -DwarningAsError=true tests/Coherence.lean
	lean -DwarningAsError=true tests/Lectures.lean
	lean -DwarningAsError=true lean/Inference.lean
	lean -DwarningAsError=true lean/Taux.lean
	test "$$(lean -g)" = 6be762c4573d467cf3159beda61a8e74cc269a36
	$(OUT)/test-preuve 2>$(OUT)/preuve.log || { cat $(OUT)/preuve.log; exit 1; }

.DEFAULT_GOAL := all
.PHONY: all
all: $(OUT)/uklean

build/noms.tsv: scripts/noms.py build/dict_corp_vis.txt | build
	python3 scripts/noms.py

build/lemmes.tsv: scripts/lemmes.py scripts/noms.py scripts/verbes.py build/dict_corp_vis.txt | build
	python3 -B scripts/lemmes.py

build/geometrie.inc: scripts/geometrie.py scripts/noms.py build/dict_corp_vis.txt | build
	python3 -B scripts/geometrie.py

FORMES = build/verbes.inc build/destinataires.inc build/datifs.inc build/genitifs.inc build/genres.inc
$(FORMES) &: scripts/verbes.py scripts/noms.py build/dict_corp_vis.txt | build
	python3 -B scripts/verbes.py

build/attestation.inc: politique/Attestation.lean | build
	od -An -v -tu1 $< | awk '{ for (i=1;i<=NF;i++) printf "%s,", $$i; print "" }' > $@.tmp
	mv $@.tmp $@

$(OUT)/uklean: build/attestation.inc
.PHONY: test-attestation
LECTURE_SURE = politique/Certificat.lean politique/Attestation.lean politique/LireOctets.lean
build/ControleDonnees.lean: $(LECTURE_SURE) politique/ControleDonnees.lean | build
build/ControleAccord.lean: $(LECTURE_SURE) politique/ControleAccord.lean politique/AccordSource.lean | build
build/ControleDonnees.lean build/ControleAccord.lean:
	{ echo '-- Author : Dmytro Shytyi , date 21:12:2026'; echo 'import Lean'; cat $^; } > $@.tmp
	mv $@.tmp $@

test-attestation: $(OUT)/uklean build/ControleDonnees.lean
	sh tests/attestation.sh $(OUT)/uklean
verification: test-attestation

build/politique.inc: politique/Certificat.lean politique/Extraction.lean politique/Automate.lean politique/AccordSource.lean scripts/politique.py | build
	python3 -B scripts/politique.py

POLITIQUE = $(wildcard politique/*.c politique/*.h)

# Le premier passage fournit les fichiers générés. Les fichiers .d gardent
# ensuite la liste précise des dépendances de chaque source.
$(OBJETS): | $(INCLUSIONS)
# Le serveur et les tests peuvent lancer la version en place pendant la liaison.
# Publier par renommage sur le même système de fichiers, après succès.
$(OUT)/uklean: distribution/version $(POLITIQUE) build/politique.inc src/main.c $(wildcard src/*.h) $(OBJETS) | $(OUT) build/noms.tsv build/lemmes.tsv
	@set -eu; tmp=$$(mktemp -d "$(@D)/.edition.XXXXXXXX"); \
	trap 'rm -rf "$$tmp"' EXIT; trap 'exit 1' HUP INT TERM; \
	$(LIER) -DVERSION_UKLEAN='"$(shell tail -n 1 distribution/version)"' -o "$$tmp/uklean"; \
	mv -f "$$tmp/uklean" "$@"

.PHONY: integration verification
integration: dictionnaire $(OUT)/uklean
	python3 -B tests/auteur.py $(OUT)/uklean
	python3 -B tests/pareto.py $(OUT)/uklean
	python3 -B tests/continu.py $(OUT)/uklean
	python3 -B tests/apprentissage.py $(OUT)/uklean
	python3 -B tests/propositions_ir.py $(OUT)/uklean
	python3 -B tests/ancrage.py $(OUT)/uklean
	LC_ALL=C sh tests/parcours.sh $(OUT)/uklean
	LC_ALL=C sh tests/semantique.sh $(OUT)/uklean
	LC_ALL=C sh tests/recours.sh $(OUT)/uklean

verification: test test-lean integration test-vesum demonstration test-poeme test-politique

.PHONY: demonstration test-poeme
demonstration:
	python3 -B scripts/atelier.py
	mkdir -p build/demo
	cp demo/Atelier.html demo/ArithmetiqueDuSoir.html demo/ArithmetiqueDuSoir.svg build/demo/
	cmp demo/Atelier.html build/demo/Atelier.html
	cmp demo/ArithmetiqueDuSoir.html build/demo/ArithmetiqueDuSoir.html
	cmp demo/ArithmetiqueDuSoir.svg build/demo/ArithmetiqueDuSoir.svg

test-poeme: dictionnaire $(OUT)/uklean
	sh tests/poeme/verifier.sh $(OUT)/uklean

.PHONY: dictionnaire
dictionnaire:
	@test -r build/dict_corp_vis.txt || { echo "VESUM obligatoire. Lancer make vesum." >&2; exit 1; }

.PHONY: sanitizers
sanitizers:
	$(MAKE) OUT=build/san CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -fno-pie -no-pie" verification

.PHONY: test-tagtext
test-tagtext: dictionnaire build/uklean
	python3 scripts/tagtext.py
	python3 -B tests/test_confronter.py --tagtext

.PHONY: test-comparaisons
test-comparaisons: dictionnaire build/uklean
	python3 tests/comparaisons.py

# Le serveur écoute uniquement sur l'interface locale.
build/atelier: demo/atelier.c src/entete.h src/ressources.h
	mkdir -p build
	$(COMPILE)

.PHONY: atelier atelier-web
atelier: dictionnaire build/uklean build/atelier
	./build/atelier

atelier-web: dictionnaire build/uklean
	sh demo/wasm/construire.sh
	node tests/wasm/test.js
	python3 scripts/atelier.py --ecrire

.PHONY: test-atelier
test-atelier: dictionnaire build/uklean build/atelier
	node tests/roles-ud.cjs --test
	python3 -B tests/test_confronter.py
	python3 scripts/atelier.py
	$(MAKE) -j2 verifier-page verifier-parametres
	python3 tests/atelier.py

# Les deux parcours lisent la même page et lancent des processus Lean distincts.
.PHONY: verifier-page verifier-parametres
verifier-page:
	node tests/wasm/test.js --page

verifier-parametres:
	node tests/wasm/test.js --page --parametres

# Diagnostic facultatif sur la page publiée. Voir docs/corpus.md.
.PHONY: test-corpus
test-corpus:
	python3 scripts/gsm8k.py
	python3 scripts/evaluer.py build/corpus-uk/gsm8k.jsonl build/corpus-uk/resultats.jsonl

# Conserver les énoncés du lot initial et les deux journaux séparément.
.PHONY: test-revisions
test-revisions:
	python3 -B scripts/gsm8k.py
	python3 -B scripts/reviser.py
	python3 -B scripts/evaluer.py --strict --travailleurs 1 build/corpus-uk/revise.jsonl build/corpus-uk/resolu.jsonl
	python3 -B tests/revisions.py --journal build/corpus-uk/resolu.jsonl

# Refaire les deux passages dans des contextes de navigation distincts.
.PHONY: test-scolaire
test-scolaire:
	python3 -B scripts/gsm8k.py
	python3 -B scripts/evaluer.py --travailleurs 1 build/corpus-uk/gsm8k.jsonl build/corpus-uk/resultats.jsonl
	python3 -B scripts/evaluer.py --travailleurs 1 --scolaire build/corpus-uk/gsm8k.jsonl build/corpus-uk/scolaire.jsonl
	python3 -B tests/scolaire.py --complet

# Les données du corrigé ne sont lues qu’après le passage dans Lean.
.PHONY: test-cahier comparer-cahier
test-cahier:
	python3 -B scripts/verifier_cahier.py

comparer-cahier: test-cahier
	python3 scripts/gsm8k.py
	python3 -B scripts/verifier_cahier.py --comparer

# Les choix simulés et les corrections restent réservés au banc de test.
.PHONY: test-parcours
test-parcours: dictionnaire build/uklean
	python3 -B scripts/gsm8k.py
	python3 -B scripts/evaluer.py --propositions build/corpus-uk/gsm8k.jsonl build/corpus-uk/propositions.jsonl
	python3 -B tests/guidage.py build/corpus-uk/propositions.jsonl --complet

.PHONY: test-resolution
test-resolution:
	python3 scripts/gsm8k.py
	python3 -B scripts/resoudre.py

# Les réponses ne sont consultées qu'après la production des modules Lean.
.PHONY: test-kmit
test-kmit:
	python3 -B scripts/kmit.py
	python3 -B scripts/evaluer.py build/kmit/developpement.jsonl build/kmit/developpement-lean.jsonl
	python3 -B scripts/evaluer.py build/kmit/controle.jsonl build/kmit/controle-lean.jsonl
	python3 -B scripts/kmit.py --verifier

.PHONY: test-variantes
test-variantes: | $(OUT)
	python3 -B tests/variantes.py
	python3 -B scripts/evaluer.py --strict build/variantes.jsonl build/variantes-lean.jsonl

.PHONY: test-discours
test-discours:
	python3 -B tests/couverture.py

.PHONY: test-epreuves
test-epreuves:
	python3 -B tests/epreuves.py --lean demo/Atelier.html

.PHONY: test-scenes
test-scenes:
	python3 -B tests/scenes.py --strict --lean demo/Atelier.html
	python3 -B tests/scenes.py --strict --lean --jeu reserve56 demo/Atelier.html
	python3 -B tests/scenes.py --strict --lean --jeu temoin56 demo/Atelier.html
	python3 -B tests/scenes.py --strict --lean --jeu controle56 demo/Atelier.html
	python3 -B tests/variantes_scenes.py --lean demo/Atelier.html

.PHONY: test-politique
$(OUT)/test-delta: tests/delta.c politique/delta.c politique/delta.h politique/modele.h | $(OUT)
	$(COMPILE)

test-politique: $(OUT)/uklean $(OUT)/test-delta
	$(OUT)/test-delta
	python3 -B tests/politique.py $(OUT)/uklean
	python3 -B tests/propositions.py $(OUT)/uklean

.PHONY: test-cbmc
test-cbmc: $(OUT)/uklean
	sh tests/cbmc.sh $(OUT)/uklean
	sh tests/livraison.sh $(OUT)/uklean

.PHONY: test-seuils
test-seuils: dictionnaire $(OUT)/uklean
	sh tests/seuils.sh $(OUT)/uklean
verification: test-seuils

.PHONY: test-diagnostic
test-diagnostic: dictionnaire $(OUT)/diagnostic-lecteurs
	python3 -B tests/diagnostic.py $(OUT)/diagnostic-lecteurs
	python3 -B tests/suivi.py
	python3 -B tests/revisions.py
	python3 -B tests/resolution.py
	python3 -B tests/parcours.py
	python3 -B scripts/suivi.py
verification: test-diagnostic

include distribution/distribution.mk

# Les quatre lectures restent indépendantes. Les deux valeurs manquantes
# ne sont fournies qu'au dernier passage. Aucune formule annotée en entrée.
.PHONY: test-examen
test-examen:
	python3 -B scripts/gsm8k.py
	python3 -B scripts/evaluer.py --travailleurs 2 build/corpus-uk/gsm8k.jsonl build/corpus-uk/resultats.jsonl
	python3 -B scripts/evaluer.py --travailleurs 2 --scolaire build/corpus-uk/gsm8k.jsonl build/corpus-uk/scolaire.jsonl
	python3 -B scripts/evaluer.py --travailleurs 2 --examen build/corpus-uk/gsm8k.jsonl build/corpus-uk/sans-complement.jsonl
	python3 -B scripts/evaluer.py --travailleurs 2 --strict --examen --km-tour 0.25 --salaire-horaire 5 build/corpus-uk/gsm8k.jsonl build/corpus-uk/examen.jsonl
	python3 -B tests/examen.py

.PHONY: test-accord
test-accord: $(OUT)/uklean build/ControleAccord.lean
	sh tests/accord-source.sh $(OUT)/uklean
verification: test-accord

.PHONY: test-publication
test-publication: $(OUT)/uklean
	+sh tests/publication.sh
verification: test-publication

.PHONY: test-portail
test-portail:
	node --test tests/portail.mjs
verification: test-portail

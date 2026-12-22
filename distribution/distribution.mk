# Author : Dmytro Shytyi , date 22:12:2026
# Le terminal et le serveur partagent les mêmes objets dans cet exécutable.
DIST = build/distribution
BINAIRE = build/uklean-linux-x86_64
DRAPEAUX = $(CPPFLAGS) $(CFLAGS) $(WARN) -g0 -DUKLEAN_MONOFICHIER
OBJETS_DIST = $(patsubst src/%.c,$(DIST)/%.o,$(SOURCES))
-include $(OBJETS_DIST:.o=.d)

$(DIST):
	mkdir -p $@

$(DIST)/%.o: src/%.c distribution/distribution.mk | $(DIST) $(INCLUSIONS)
	$(CC) $(DRAPEAUX) -MMD -MP -c $< -o $@

$(DIST)/terminal.o: src/main.c $(wildcard src/*.h) $(POLITIQUE) | $(DIST) $(INCLUSIONS)
	$(CC) $(DRAPEAUX) -Dmain=uklean_cli -c $< -o $@

$(DIST)/atelier.o: demo/atelier.c src/entete.h src/ressources.h | $(DIST)
	$(CC) $(DRAPEAUX) -Dmain=uklean_serveur -c $< -o $@

$(DIST)/preprocesseur: distribution/preprocesseur.c distribution/distribution.mk | $(DIST)
	$(COMPILE) -g0 -s

.PHONY: distribution test-distribution
distribution: $(OBJETS_DIST) $(DIST)/terminal.o $(DIST)/atelier.o $(DIST)/preprocesseur \
		build/noms.tsv build/lemmes.tsv build/politique.inc build/traces.inc build/attestation.inc
	python3 -B distribution/assembler.py
	$(CC) $(DRAPEAUX) -I$(DIST) $(OBJETS_DIST) $(DIST)/terminal.o $(DIST)/atelier.o \
		$(filter %.c,$(POLITIQUE)) distribution/lanceur.c distribution/donnees.S \
		$(LDFLAGS) -Wl,-z,relro,-z,now,-Bstatic -lcrypto -lz -lzstd -Wl,-Bdynamic -ldl -pthread \
		-s -o $(BINAIRE).tmp
	mv -T $(BINAIRE).tmp $(BINAIRE)
	sha256sum $(BINAIRE)

test-distribution: distribution
	python3 -B tests/distribution.py $(BINAIRE)

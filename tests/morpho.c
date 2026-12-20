/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "morpho.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CHECK(test) do { \
    if (!(test)) { \
        fprintf(stderr, "Échec de morphologie, ligne %d, %s\n", __LINE__, #test); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static Morpho *sample(const char *text, size_t size)
{
    char path[] = "/tmp/uklean-dico-XXXXXX";
    int fd = mkstemp(path);
    CHECK(fd >= 0);
    FILE *f = fdopen(fd, "wb");
    CHECK(f);
    CHECK(fwrite(text, 1, size, f) == size);
    CHECK(fclose(f) == 0);

    const char *forms[] = {"z", "z", "a", "z", "b", "a"};
    Morpho *m = morpho_load(path, forms, sizeof(forms)/sizeof(forms[0]));
    int error = errno;
    CHECK(unlink(path) == 0);
    errno = error;
    return m;
}

static void rejected(const char *text, size_t size)
{
    CHECK(sample(text, size) == NULL);
    CHECK(errno == EINVAL);
}

static void fixture(void)
{
    /* Exemples artificiels. La forme z porte trois analyses. */
    const char text[] =
        "a noun:inanim:n:v_naz    # essai\r\n"
        "  z noun:inanim:n:v_dav\r\n"
        "b noun:m:v_naz\n"
        "  z noun:m:v_naz:xp1\n"
        "  z noun:m:v_naz:xp2\n"
        "c adj\n";
    Morpho *m = sample(text, sizeof(text) - 1);
    CHECK(m && !vesum_valide(m));
    CHECK(morpho_count(m, "z", NULL, NULL) == 3);
    CHECK(morpho_count(m, "z", "b", "v_naz:noun") == 2);
    CHECK(morpho_count(m, "z", "b", "m:xp2") == 1);
    CHECK(morpho_count(m, "z", "a", "noun:n:v_dav") == 1);
    CHECK(morpho_count(m, "z", "a", "v_naz") == 0);
    CHECK(morpho_count(m, "z", NULL, "no") == 0);
    CHECK(morpho_count(m, "z", NULL, "anim") == 0);
    CHECK(morpho_count(m, "z", NULL, "noun:") == 0);
    CHECK(morpho_count(m, "a", "a", "noun") == 1);
    CHECK(morpho_count(m, "c", NULL, NULL) == 0);
    CHECK(morpho_count(m, "d", NULL, NULL) == 0);
    const char *lemme, *traits;
    CHECK(morpho_candidat(m, "z", "v_dav:noun", 0, &lemme, &traits));
    CHECK(strcmp(lemme, "a") == 0 && strcmp(traits, "noun:inanim:n:v_dav") == 0);
    CHECK(!morpho_candidat(m, "z", "v_dav:noun", 1, &lemme, &traits));
    CHECK(!lemme && !traits);
    CHECK(morpho_candidat(m, "z", NULL, 2, &lemme, &traits));
    CHECK(!morpho_candidat(m, "z", NULL, 3, &lemme, &traits));
    CHECK(!morpho_candidat(m, "z", "anim", 0, &lemme, &traits));
    CHECK(!morpho_candidat(m, "z", "noun:", 0, &lemme, &traits));
    CHECK(!morpho_candidat(m, "c", NULL, 0, &lemme, &traits));
    CHECK(!morpho_candidat(NULL, "z", NULL, 0, &lemme, &traits));
    CHECK(!morpho_candidat(m, NULL, NULL, 0, &lemme, &traits));
    CHECK(!morpho_candidat(m, "z", NULL, 0, NULL, &traits));
    CHECK(!morpho_candidat(m, "z", NULL, 0, &lemme, NULL));
    CHECK(!morpho_candidat(m, "z", NULL, 0, &lemme, &lemme));
    morpho_free(m);

    const char *bad[] = {
        "", "  a noun\n", "a\n", "a noun extra\n", "a noun", "a noun::n\n",
        "a noun:n\n z noun\n", "a noun\n   b noun\n", "a noun\rfoo\n",
        "a noun\n  b noun\nfoo\n", "a :noun\n", "a noun:\n"
    };
    for (size_t i = 0; i < sizeof(bad)/sizeof(bad[0]); ++i)
        rejected(bad[i], strlen(bad[i]));
    const char nul[] = "a noun\0:trait\n";
    rejected(nul, sizeof(nul) - 1);
    char long_line[700];
    memset(long_line, 'a', sizeof(long_line));
    rejected(long_line, sizeof(long_line));
    CHECK(!morpho_load("", NULL, 0));
    const char *invalid[] = {"a", NULL};
    CHECK(!morpho_load("", invalid, 2));
    CHECK(!morpho_load("", invalid, 1));
    morpho_free(NULL);
}

static void homonymes(const Morpho *m)
{
    const char *lemme, *traits;
    int serrure = 0, chateau = 0;
    size_t i = 0;
    while (morpho_candidat(m, "замок", "noun:m:v_naz", i, &lemme, &traits)) {
        CHECK(i < 2 && strcmp(lemme, "замок") == 0);
        serrure += strcmp(traits, "noun:inanim:m:v_naz:xp1") == 0;
        chateau += strcmp(traits, "noun:inanim:m:v_naz:xp2") == 0;
        ++i;
    }
    CHECK(serrure == 1 && chateau == 1);
    CHECK(i == morpho_count(m, "замок", NULL, "noun:m:v_naz"));
    CHECK(!lemme && !traits);
    CHECK(morpho_candidat(m, "замок", "verb", 0, &lemme, &traits));
    CHECK(strcmp(lemme, "замокти") == 0);
    CHECK(strcmp(traits, "verb:perf:past:m") == 0);
    CHECK(morpho_count(m, "замок", NULL, NULL) == 5);
}

static void vesum(const char *path)
{
    const char *forms[] = {
        "число", "числа", "числу", "замок", "дорівнює", "менше", "більше",
        "натуральне", "натурального", "натуральному", "натуральні",
        "прилад", "пристрій", "обладнання"
    };
    Morpho *m = vesum_load(path, forms, sizeof(forms)/sizeof(forms[0]));
    if (!m)
        perror("Lecture de VESUM");
    CHECK(vesum_valide(m));
    CHECK(m);
    CHECK(morpho_count(m, "число", "число", "noun:n:v_naz") == 1);
    CHECK(morpho_count(m, "числа", "число", "noun:p:v_naz") == 1);
    CHECK(morpho_count(m, "числа", "число", "noun:n:v_rod") == 1);
    CHECK(morpho_count(m, "числу", "число", "noun:n:v_dav") == 1);
    CHECK(morpho_count(m, "числу", "число", "noun:n:v_naz") == 0);
    CHECK(morpho_count(m, "замок", "замок", "noun:m:v_naz") == 2);
    CHECK(morpho_count(m, "дорівнює", "дорівнювати", "verb:pres:s:3") == 1);
    CHECK(morpho_count(m, "менше", "менший", "adj:n:v_naz") == 1);
    CHECK(morpho_count(m, "більше", "більше", "adv:compc") == 1);
    CHECK(morpho_count(m, "натуральне", "натуральний", "adj:n:v_naz") == 1);
    CHECK(morpho_count(m, "натурального", "натуральний", "adj:n:v_rod") == 1);
    CHECK(morpho_count(m, "натуральному", "натуральний", "adj:n:v_dav") == 1);
    CHECK(morpho_count(m, "натуральні", "натуральний", "adj:p:v_naz") == 1);
    CHECK(morpho_count(m, "прилад", "прилад", "noun:m:v_naz") == 1);
    CHECK(morpho_count(m, "пристрій", "пристрій", "noun:m:v_naz") == 1);
    CHECK(morpho_count(m, "обладнання", "обладнання", "noun:n:v_naz") == 1);
    homonymes(m);
    morpho_free(m);
}

int main(int argc, char **argv)
{
    CHECK(argc <= 2);
    fixture();
    if (argc == 2)
        vesum(argv[1]);
    puts("Contrôles morphologiques réussis.");
    return 0;
}

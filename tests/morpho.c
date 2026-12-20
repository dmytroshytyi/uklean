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

static void vesum(const char *path)
{
    const char *forms[] = {"число", "числа", "числу", "замок", "дорівнює", "менше", "більше"};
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

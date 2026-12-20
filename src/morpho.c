/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "morpho.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Limites supérieures aux besoins de la grammaire et de VESUM 6.8.6. */
enum { LINE_SIZE = 512, MAX_FORMS = 4096, MAX_ANALYSES = 65536 };

typedef struct Analysis {
    struct Analysis *next;
    const char *tags;
    char lemma[];
} Analysis;

typedef struct {
    char text[LINE_SIZE];
    Analysis *head;
} Form;

struct Morpho {
    size_t count;
    size_t analyses;
    Form forms[];
};

void morpho_free(Morpho *m)
{
    if (!m)
        return;
    for (size_t i = 0; i < m->count; ++i) {
        Analysis *a = m->forms[i].head;
        while (a) {
            Analysis *next = a->next;
            free(a);
            a = next;
        }
    }
    free(m);
}

static int compare(const void *left, const void *right)
{
    const Form *a = left;
    const Form *b = right;
    return strcmp(a->text, b->text);
}

static int compare_key(const void *key, const void *entry)
{
    const Form *form = entry;
    return strcmp(key, form->text);
}

static Form *lookup(const Morpho *m, const char *text)
{
    return bsearch(text, m->forms, m->count, sizeof(Form), compare_key);
}

static int valid_tags(const char *tags)
{
    const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_:";
    size_t n = strspn(tags, chars);
    return n && tags[n] == '\0' && tags[0] != ':' && tags[n-1] != ':' && !strstr(tags, "::");
}

/* La première ligne donne le lemme. Les lignes en retrait en héritent. */
static int read_line(Morpho *m, char *line, char *lemma)
{
    char *end = strchr(line, '\n');
    if (!end)
        return EINVAL;
    if (end > line && end[-1] == '\r')
        --end;
    *end = '\0';

    int inflected = line[0] == ' ';
    if (inflected && (line[1] != ' ' || !lemma[0]))
        return EINVAL;
    char *word = line + (inflected ? 2 : 0);
    char *tags = strchr(word, ' ');
    if (!tags || word == tags)
        return EINVAL;
    *tags++ = '\0';
    char *comment = strchr(tags, ' ');
    if (comment) {
        *comment++ = '\0';
        if (comment[strspn(comment, " ")] != '#')
            return EINVAL;
    }
    if (!valid_tags(tags) || strpbrk(word, "\t\r\v\f"))
        return EINVAL;
    if (!inflected)
        memcpy(lemma, word, strlen(word) + 1);

    Form *form = lookup(m, word);
    if (!form)
        return 0;
    if (m->analyses == MAX_ANALYSES)
        return EOVERFLOW;

    /* Une allocation par analyse. Les deux chaînes se suivent en mémoire. */
    size_t len = strlen(lemma) + 1;
    Analysis *a = malloc(sizeof(*a) + len + strlen(tags) + 1);
    if (!a)
        return ENOMEM;
    memcpy(a->lemma, lemma, len);
    a->tags = memcpy(a->lemma + len, tags, strlen(tags) + 1);
    a->next = form->head;
    form->head = a;
    ++m->analyses;
    return 0;
}

static int read_dict(Morpho *m, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return errno;
    char line[LINE_SIZE], lemma[LINE_SIZE] = "";
    int error = 0;
    while (fgets(line, sizeof(line), f)) {
        error = read_line(m, line, lemma);
        if (error)
            break;
    }
    if (ferror(f))
        error = EIO;
    if (fclose(f) != 0)
        error = EIO;
    if (!error && !lemma[0])
        error = EINVAL;
    return error;
}

Morpho *morpho_load(const char *path, const char *const forms[], size_t count)
{
    if (!path || !forms || !count || count > MAX_FORMS) {
        errno = EINVAL;
        return NULL;
    }
    for (size_t i = 0; i < count; ++i) {
        if (!forms[i] || !forms[i][0] || strlen(forms[i]) >= LINE_SIZE) {
            errno = EINVAL;
            return NULL;
        }
    }
    Morpho *m = calloc(1, sizeof(*m) + count * sizeof(Form));
    if (!m)
        return NULL;
    for (size_t i = 0; i < count; ++i)
        memcpy(m->forms[i].text, forms[i], strlen(forms[i]) + 1);

    /* Plusieurs occurrences du même mot partagent leurs analyses. */
    qsort(m->forms, count, sizeof(Form), compare);
    m->count = 1;
    for (size_t i = 1; i < count; ++i) {
        if (compare(&m->forms[m->count - 1], &m->forms[i]) != 0)
            m->forms[m->count++] = m->forms[i];
    }

    int error = read_dict(m, path);
    if (error) {
        morpho_free(m);
        errno = error;
        return NULL;
    }
    return m;
}

/* "n" ne doit correspondre ni à "noun" ni à "inanim". */
static int matches(const char *actual, const char *wanted)
{
    while (*wanted) {
        size_t n = strcspn(wanted, ":");
        const char *tag = actual;
        while (strncmp(tag, wanted, n) || (tag[n] && tag[n] != ':')) {
            tag = strchr(tag, ':');
            if (!tag)
                return 0;
            ++tag;
        }
        wanted += n;
        if (*wanted)
            ++wanted;
    }
    return 1;
}

size_t morpho_count(const Morpho *m, const char *form, const char *lemma, const char *tags)
{
    if (!m || !form || (tags && !valid_tags(tags)))
        return 0;
    const Form *entry = lookup(m, form);
    if (!entry)
        return 0;
    size_t count = 0;
    for (const Analysis *a = entry->head; a; a = a->next) {
        if ((!lemma || strcmp(a->lemma, lemma) == 0) && (!tags || matches(a->tags, tags)))
            ++count;
    }
    return count;
}

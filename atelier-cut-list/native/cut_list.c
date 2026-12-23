#define _GNU_SOURCE
#include "../../singularity-atelier/native/atelier_plugin.h"
#include <foundation/runtime.h>
#include <libintl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define EXPORT __attribute__((visibility("default")))
#define N_(text) dgettext("singularity-atelier", text)

extern int32_t atelier_cut_list_pieces(const fdn_string *project);
extern int32_t atelier_cut_list_rules(const fdn_string *pattern);

static char *given;
static size_t given_size;

/* Keeps the table, the rules or the problem that a run made. */
void atelier_cut_list_give(const fdn_string *value)
{
    free(given);
    given_size = value->length;
    given = strndup(value->data ? value->data : "", value->length);
}

static int32_t run(int32_t (*make)(const fdn_string *), const char *input, char **data, size_t *size, char **error)
{
    fdn_string text = fdn_string_static(input, strlen(input));
    int32_t made = make(&text);
    if (made) {
        *data = given;
        *size = given_size;
    } else {
        *error = given;
    }
    given = NULL;
    return made;
}

EXPORT const char *atelier_exporter_id(void) { return "cut-list"; }

EXPORT const char *atelier_exporter_title(void) { return N_("Cut List (CSV)"); }

EXPORT const char *atelier_exporter_suffix(void) { return "csv"; }

EXPORT int32_t atelier_exporter_export(const char *project, char **data, size_t *size, char **error)
{
    return run(atelier_cut_list_pieces, project, data, size, error);
}

EXPORT const char *atelier_rules_id(void) { return "company-rules"; }

EXPORT const char *atelier_rules_title(void) { return N_("Example Company Rules"); }

EXPORT int32_t atelier_rules_text(const char *pattern, char **data, size_t *size, char **error)
{
    return run(atelier_cut_list_rules, pattern, data, size, error);
}

EXPORT void atelier_plugin_release(void *data) { free(data); }

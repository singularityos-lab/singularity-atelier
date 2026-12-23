#define _GNU_SOURCE
#include "atelier_plugin.h"
#include <dlfcn.h>
#include <foundation/runtime.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    void *library;
    const char *(*text[5])(void);
    atelier_plugin_export *make;
    atelier_plugin_rules *rules;
    atelier_plugin_free *release;
} plugin;

static void give(fdn_string *result, const char *value, size_t length)
{
    fdn_string source = fdn_string_static(value ? value : "", value ? length : 0);
    *result = foundation_runtime_string_copy(&source);
}

static char *plain(const fdn_string *value)
{
    char *text = strndup(value->data ? value->data : "", value->length);
    if (!text)
        abort();
    return text;
}

/* Loads the library of a plugin and gives 0 when it cannot be used. It stays loaded with the program. */
uint64_t atelier_plugin_load(const fdn_string *path)
{
    static const char *const names[] = { "atelier_exporter_id", "atelier_exporter_title", "atelier_exporter_suffix",
                                         "atelier_rules_id", "atelier_rules_title" };
    char *file = plain(path);
    void *library = dlopen(file, RTLD_NOW | RTLD_LOCAL);
    free(file);
    if (!library)
        return 0;
    plugin *p = calloc(1, sizeof *p);
    if (!p)
        abort();
    p->library = library;
    for (int i = 0; i < 5; i++)
        *(void **)&p->text[i] = dlsym(library, names[i]);
    *(void **)&p->make = dlsym(library, "atelier_exporter_export");
    *(void **)&p->rules = dlsym(library, "atelier_rules_text");
    *(void **)&p->release = dlsym(library, "atelier_plugin_release");
    if (!p->release || (!p->make && !p->rules)) {
        free(p);
        dlclose(library);
        return 0;
    }
    return (uint64_t)(uintptr_t)p;
}

int32_t atelier_plugin_offers(uint64_t handle, int32_t kind)
{
    plugin *p = (plugin *)(uintptr_t)handle;
    if (kind == 0)
        return p->make && p->text[0] && p->text[1] && p->text[2];
    return p->rules && p->text[3] && p->text[4];
}

void atelier_plugin_text(uint64_t handle, int32_t which, fdn_string *result)
{
    const char *value = ((plugin *)(uintptr_t)handle)->text[which]();
    give(result, value, value ? strlen(value) : 0);
}

/* Runs the exporter (kind 0) or the rule provider (kind 1). Gives 0 with the problem on failure. */
int32_t atelier_plugin_run(uint64_t handle, int32_t kind, const fdn_string *input, fdn_string *result,
                           fdn_string *problem)
{
    plugin *p = (plugin *)(uintptr_t)handle;
    char *text = plain(input);
    char *data = NULL;
    char *error = NULL;
    size_t size = 0;
    int32_t done = kind == 0 ? p->make(text, &data, &size, &error) : p->rules(text, &data, &size, &error);
    free(text);
    give(result, data, size);
    give(problem, error, error ? strlen(error) : 0);
    p->release(data);
    p->release(error);
    return done;
}

#ifndef ATELIER_PLUGIN_H
#define ATELIER_PLUGIN_H

#include <stddef.h>
#include <stdint.h>

/*
 * A plugin is a shared library beside a NAME.plugin file whose Module key gives the library without "lib" and ".so".
 * It offers an exporter, a grade rule provider, or both, with the functions below.
 *
 *   const char *atelier_exporter_id(void);
 *   const char *atelier_exporter_title(void);
 *   const char *atelier_exporter_suffix(void);
 *   atelier_plugin_export atelier_exporter_export;
 *
 *   const char *atelier_rules_id(void);
 *   const char *atelier_rules_title(void);
 *   atelier_plugin_rules atelier_rules_text;
 *
 *   atelier_plugin_free atelier_plugin_release;
 *
 * Export receives the project as JSON, rules receives the pattern as JSON. Both give 1 with the result, or 0 with an
 * error text; the program hands both back to release.
 */
typedef int32_t atelier_plugin_export(const char *project, char **data, size_t *size, char **error);
typedef int32_t atelier_plugin_rules(const char *pattern, char **data, size_t *size, char **error);
typedef void atelier_plugin_free(void *data);

#endif

#define _GNU_SOURCE
#include <foundation/runtime.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { STATE_NULL = 1, STATE_PLAYING = 4, MESSAGE_EOS = 1 << 0, MESSAGE_ERROR = 1 << 1 };

typedef struct {
    uint32_t domain;
    int code;
    char *message;
} gst_error;

typedef struct {
    size_t type;
    int refcount;
    int lockstate;
    unsigned flags;
    void *copy;
    void *dispose;
    void *free;
    unsigned priv_uint;
    void *priv_pointer;
} mini_object;

typedef struct {
    mini_object mini;
    unsigned type;
} bus_message;

extern int gst_is_initialized(void);
extern int gst_init_check(int *count, char ***values, gst_error **error);
extern void *gst_parse_launch(const char *description, gst_error **error);
extern void *gst_element_get_bus(void *element);
extern int gst_element_set_state(void *element, int state);
extern bus_message *gst_bus_timed_pop_filtered(void *bus, uint64_t timeout, int types);
extern void gst_message_parse_error(bus_message *message, gst_error **error, char **debug);
extern void gst_mini_object_unref(void *object);
extern void gst_object_unref(void *object);
extern void g_error_free(gst_error *error);

static void give(fdn_string *result, const char *value)
{
    fdn_string source = fdn_string_static(value, strlen(value));
    *result = foundation_runtime_string_copy(&source);
}

static void drop(gst_error *error)
{
    if (error)
        g_error_free(error);
}

/* Runs a pipeline until it ends. Gives 0, 1 when it cannot be made, 2 when it fails. */
int32_t atelier_encode(const fdn_string *description, fdn_string *problem)
{
    gst_error *error = NULL;
    if (!gst_is_initialized() && !gst_init_check(NULL, NULL, &error)) {
        give(problem, error ? error->message : "");
        drop(error);
        return 1;
    }
    char *text = strndup(description->data ? description->data : "", description->length);
    void *pipeline = gst_parse_launch(text, &error);
    free(text);
    if (error || !pipeline) {
        give(problem, error ? error->message : "");
        drop(error);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }
    int32_t result = 0;
    void *bus = gst_element_get_bus(pipeline);
    gst_element_set_state(pipeline, STATE_PLAYING);
    bus_message *message = gst_bus_timed_pop_filtered(bus, UINT64_MAX, MESSAGE_EOS | MESSAGE_ERROR);
    if (message && message->type == MESSAGE_ERROR) {
        gst_message_parse_error(message, &error, NULL);
        give(problem, error->message);
        drop(error);
        result = 2;
    }
    if (message)
        gst_mini_object_unref(message);
    gst_element_set_state(pipeline, STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return result;
}

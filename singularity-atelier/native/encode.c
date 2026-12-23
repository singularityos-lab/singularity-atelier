#include <foundation/runtime.h>
#include <gst/gst.h>
#include <stdint.h>
#include <string.h>

static void give(fdn_string *result, const char *value)
{
    fdn_string source = fdn_string_static(value, strlen(value));
    *result = foundation_runtime_string_copy(&source);
}

/* Runs a pipeline until it ends. Gives 0, 1 when it cannot be made, 2 when it fails. */
int32_t atelier_encode(const fdn_string *description, fdn_string *problem)
{
    GError *error = NULL;
    if (!gst_is_initialized() && !gst_init_check(NULL, NULL, &error)) {
        give(problem, error ? error->message : "");
        g_clear_error(&error);
        return 1;
    }
    char *text = strndup(description->data ? description->data : "", description->length);
    GstElement *pipeline = gst_parse_launch(text, &error);
    free(text);
    if (error || !pipeline) {
        give(problem, error ? error->message : "");
        g_clear_error(&error);
        if (pipeline)
            gst_object_unref(pipeline);
        return 1;
    }
    int32_t result = 0;
    GstBus *bus = gst_element_get_bus(pipeline);
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    GstMessage *message = gst_bus_timed_pop_filtered(bus, GST_CLOCK_TIME_NONE, GST_MESSAGE_EOS | GST_MESSAGE_ERROR);
    if (message && GST_MESSAGE_TYPE(message) == GST_MESSAGE_ERROR) {
        gst_message_parse_error(message, &error, NULL);
        give(problem, error->message);
        g_clear_error(&error);
        result = 2;
    }
    if (message)
        gst_message_unref(message);
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return result;
}

/* Minimal on-device plugin guest: draws a scene, counts input events, logs. No machine or sound use. */
#include "smoothie_control_plugin.h"

static uint32_t inputs;
static void ignore(void *context, sc_result result) { (void)context; sc_release_result(&result); }

#define TEXT(value) ((sc_text){value, sizeof(value) - 1})

static void present(void) {
    static uint8_t json[256];
    static const char head[] = "{\"schema_version\":\"0.1\",\"id\":\"hello\",\"root\":{\"id\":\"root\",\"kind\":\"container\","
                               "\"layout\":{\"direction\":\"column\",\"gap\":8},\"children\":[{\"id\":\"t\",\"kind\":\"text\",\"text\":\"Plugin inputs: ";
    static const char tail[] = "\"}]}}";
    uint32_t n = 0;
    for (uint32_t i = 0; i < sizeof(head) - 1; i++) json[n++] = (uint8_t)head[i];
    char digits[10];
    int d = 0;
    uint32_t v = inputs;
    do { digits[d++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (d) json[n++] = (uint8_t)digits[--d];
    for (uint32_t i = 0; i < sizeof(tail) - 1; i++) json[n++] = (uint8_t)tail[i];
    sc_callback callback = {ignore, 0};
    int32_t status = sc_scene_present((sc_json){json, n}, callback);
    if (status < 0) sc_log(3, TEXT("hello guest: scene_present rejected locally"));
}

static void on_event(void *context, sc_owned_bytes envelope) {
    (void)context;
    int back = 0;
    for (uint32_t i = 0; i + 6 <= envelope.len; i++)
        if (envelope.data[i] == '"' && envelope.data[i + 1] == 'b' && envelope.data[i + 2] == 'a' && envelope.data[i + 3] == 'c' &&
            envelope.data[i + 4] == 'k' && envelope.data[i + 5] == '"') back = 1;
    sc_release_bytes(envelope);
    if (back) {
        sc_log(1, TEXT("hello guest: back requested, leaving"));
        sc_callback callback = {ignore, 0};
        sc_navigation_back(callback);
        return;
    }
    inputs++;
    sc_log(1, TEXT("hello guest: input event"));
    present();
}

int32_t sc_application_init(sc_json initialization) {
    (void)initialization;
    sc_set_event_handler(on_event, 0);
    sc_log(1, TEXT("hello guest: init"));
    present();
    return 0;
}
int32_t sc_application_shutdown(void) {
    sc_log(1, TEXT("hello guest: shutdown"));
    return 0;
}

/* On-device plugin test guest. It draws a scene, counts input events and logs. At start it asks for a sound tone and a
 * read-only machine status refresh WITHOUT holding those permissions, and shows the host's denial codes on the scene
 * (nothing is ever actuated). Input kind "focus_next" grows linear memory by one page per event (an F is shown for every refused growth: allocation-failure check); kind "focus_previous" spins
 * forever to exercise the host's hang recovery. Every other input only redraws the counter. */
#include "smoothie_control_plugin.h"

static uint32_t inputs, grown;
static char sound_code[24] = "pending", machine_code[24] = "pending";
static uint32_t grow_failed;
static void present(void);
static void store(char *target, sc_result result) {
    sc_error_view error;
    const char *text = "ok";
    uint32_t n = 2;
    if (result.status < 0) { text = "local"; n = 5; }
    else if (!sc_result_is_success(&result) && sc_result_error(&result, &error) == 0) { text = (const char *)error.code.data; n = error.code.len; }
    if (n > 22) n = 22;
    for (uint32_t i = 0; i < n; i++) target[i] = text[i] == '"' ? '_' : text[i];
    target[n] = 0;
}
static void sound_done(void *context, sc_result result) { (void)context; store(sound_code, result); sc_release_result(&result); present(); }
static void machine_done(void *context, sc_result result) { (void)context; store(machine_code, result); sc_release_result(&result); present(); }
static void ignore(void *context, sc_result result) { (void)context; sc_release_result(&result); }

#define TEXT(value) ((sc_text){value, sizeof(value) - 1})

static void present(void) {
    static uint8_t json[384];
    static const char head[] = "{\"schema_version\":\"0.1\",\"id\":\"hello\",\"root\":{\"id\":\"root\",\"kind\":\"container\","
                               "\"layout\":{\"direction\":\"column\",\"gap\":8},\"children\":[{\"id\":\"t\",\"kind\":\"text\",\"text\":\"Plugin inputs: ";
    static const char mid1[] = " sound:", mid2[] = " machine:", mid3[] = " grown:";
    static const char tail[] = "\"}]}}";
    uint32_t n = 0;
    for (uint32_t i = 0; i < sizeof(head) - 1; i++) json[n++] = (uint8_t)head[i];
    char digits[10];
    int d = 0;
    uint32_t v = inputs;
    do { digits[d++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (d) json[n++] = (uint8_t)digits[--d];
    for (uint32_t i = 0; i < sizeof(mid1) - 1; i++) json[n++] = (uint8_t)mid1[i];
    for (uint32_t i = 0; sound_code[i]; i++) json[n++] = (uint8_t)sound_code[i];
    for (uint32_t i = 0; i < sizeof(mid2) - 1; i++) json[n++] = (uint8_t)mid2[i];
    for (uint32_t i = 0; machine_code[i]; i++) json[n++] = (uint8_t)machine_code[i];
    for (uint32_t i = 0; i < sizeof(mid3) - 1; i++) json[n++] = (uint8_t)mid3[i];
    d = 0; v = grown;
    do { digits[d++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (d) json[n++] = (uint8_t)digits[--d];
    for (uint32_t f = 0; f < grow_failed && f < 3; f++) json[n++] = 'F';
    for (uint32_t i = 0; i < sizeof(tail) - 1; i++) json[n++] = (uint8_t)tail[i];
    sc_callback callback = {ignore, 0};
    int32_t status = sc_scene_present((sc_json){json, n}, callback);
    if (status < 0) sc_log(3, TEXT("hello guest: scene_present rejected locally"));
}

static int has(sc_owned_bytes envelope, const char *word, uint32_t length) {
    for (uint32_t i = 0; i + length + 2 <= envelope.len; i++) {
        if (envelope.data[i] != '"' || envelope.data[i + length + 1] != '"') continue;
        uint32_t j = 0;
        while (j < length && envelope.data[i + 1 + j] == (uint8_t)word[j]) j++;
        if (j == length) return 1;
    }
    return 0;
}
#define HAS(word) has(envelope, word, sizeof(word) - 1)

static void on_event(void *context, sc_owned_bytes envelope) {
    (void)context;
    const int back = HAS("back"), grow = HAS("focus_next"), hang = HAS("focus_previous");
    sc_release_bytes(envelope);
    if (back) {
        sc_log(1, TEXT("hello guest: back requested, leaving"));
        sc_callback callback = {ignore, 0};
        sc_navigation_back(callback);
        return;
    }
    if (hang) { sc_log(1, TEXT("hello guest: looping forever")); for (volatile uint32_t spin = 0;; spin++) {} }
    if (grow) { if (__builtin_wasm_memory_grow(0, 1) != (size_t)-1) grown++; else grow_failed++; }
    inputs++;
    sc_log(1, TEXT("hello guest: input event"));
    present();
}

int32_t sc_application_init(sc_json initialization) {
    (void)initialization;
    sc_set_event_handler(on_event, 0);
    sc_log(1, TEXT("hello guest: init"));
    present();
    int32_t sound_status = sc_sound_tone(440, 20, (sc_callback){sound_done, 0});
    if (sound_status < 0) { sound_code[0] = 'e'; sound_code[1] = (char)('0' + (-sound_status) % 10); sound_code[2] = 0; }
    int32_t machine_status = sc_machine_request((sc_json){(const uint8_t *)"{\"kind\":\"refresh_status\"}", 25}, (sc_callback){machine_done, 0});
    if (machine_status < 0) { machine_code[0] = 'e'; machine_code[1] = (char)('0' + (-machine_status) % 10); machine_code[2] = 0; }
    return 0;
}
int32_t sc_application_shutdown(void) {
    sc_log(1, TEXT("hello guest: shutdown"));
    return 0;
}

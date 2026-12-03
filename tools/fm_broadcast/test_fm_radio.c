/*
 * Host test (run from the repository root):
 * cc -std=c11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
 *   -Itools/fm_broadcast/test_include -Isrc/config -Isrc/hal -Isrc/drivers -Isrc/dmr \
 *   -Isrc/graphics -Isrc/graphics/fonts -Isrc/ui -Isrc/ui/text -Isrc/ui/widgets \
 *   -Isrc/services -Isrc/app tools/fm_broadcast/test_fm_radio.c \
 *   -Wl,--gc-sections -o /tmp/test_fm_radio && /tmp/test_fm_radio
 */
#include <assert.h>
#include <stdio.h>
#include "../../src/app/fm_radio.c"

const int16_t SOUND_ERROR[] = {-1, -1};
static int starts, stops, seeks, notices;
static uint16_t last_frequency;
static bool start_ok = true;
static ui_notice_kind_t notice_kind;

bool fm_broadcast_start(uint16_t f) { starts++; last_frequency = f; return start_ok; }
void fm_broadcast_stop(void) { stops++; }
bool fm_broadcast_tune(uint16_t f) { (void)f; return true; }
bool fm_broadcast_seek(bool up) { (void)up; seeks++; return true; }
bool fm_broadcast_get_status(fm_broadcast_status_t *s)
{
    *s = (fm_broadcast_status_t){.frequency = last_frequency, .station = true};
    return true;
}
bool fm_broadcast_mute(bool mute) { (void)mute; return true; }
bool fm_broadcast_poll_rds(void) { return false; }
void sound_play(const int16_t *melody) { (void)melody; }
void ui_key_beep(const int16_t *melody) { (void)melody; }
void ui_timer_start(uint32_t ms) { (void)ms; }
void ui_home(void) {}
void ui_pop(void) {}
int ui_key_digit(uint8_t key) { (void)key; return -1; }
bool ui_notify_text(text_id_t line1, const char *line2, ui_notice_kind_t kind, uint32_t ms)
{
    (void)line1;
    (void)line2;
    (void)ms;
    notices++;
    notice_kind = kind;
    return true;
}
void debug_log_line(const char *file, int line, const char *format, ...)
{
    (void)file;
    (void)line;
    (void)format;
}

int main(void)
{
    ui_event_t ev = {.type = UI_EVENT_KEY_PRESS, .key = UI_KEY_HASH, .modifiers = UI_MODIFIER_SK2};

    frequency = 1046;
    squelch = true;
    assert(handle(&ev));
    assert(stops == 1 && starts == 1 && seeks == 0 && last_frequency == 1046);
    assert(squelch && !command_error && notices == 1 && notice_kind == UI_NOTICE_OK);

    ev.type = UI_EVENT_KEY_REPEAT;
    assert(!handle(&ev));
    assert(starts == 1 && seeks == 0);

    ev.type = UI_EVENT_KEY_PRESS;
    ev.modifiers = 0;
    assert(handle(&ev));
    assert(seeks == 1 && starts == 1);

    ev.modifiers = UI_MODIFIER_SK2 | UI_MODIFIER_SK1;
    start_ok = false;
    assert(handle(&ev));
    assert(stops == 2 && starts == 2 && seeks == 1 && command_error && io_error);
    assert(notices == 2 && notice_kind == UI_NOTICE_ERROR);
    puts("FM restart key tests passed");
    return 0;
}

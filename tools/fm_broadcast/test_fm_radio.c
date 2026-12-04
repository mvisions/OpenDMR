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
static codeplug_channel_t requested_channel;
static bool channel_requested;
static bool channel_monitored;
static bool channel_at_start;
static bool receiver_on;
static bool screen_active;
static int pops;
static int32_t screen_state;

bool fm_broadcast_start(uint16_t f)
{
    starts++;
    last_frequency = f;
    channel_at_start = channel_requested;
    receiver_on = start_ok;
    return start_ok;
}
void fm_broadcast_stop(void)
{
    stops++;
    receiver_on = false;
}
bool fm_broadcast_is_on(void)
{
    return receiver_on;
}
bool fm_broadcast_pause(bool pause)
{
    (void)pause;
    return true;
}
bool fm_broadcast_tune(uint16_t f)
{
    (void)f;
    return true;
}
bool fm_broadcast_seek(bool up)
{
    (void)up;
    seeks++;
    return true;
}
bool fm_broadcast_get_status(fm_broadcast_status_t *s)
{
    *s = (fm_broadcast_status_t){.frequency = last_frequency, .station = true};
    return true;
}
bool fm_broadcast_mute(bool mute)
{
    (void)mute;
    return true;
}
bool fm_broadcast_poll_rds(void)
{
    return false;
}
void sound_play(const int16_t *melody)
{
    (void)melody;
}
void ui_key_beep(const int16_t *melody)
{
    (void)melody;
}
void ui_timer_start(uint32_t ms)
{
    (void)ms;
}
int32_t *ui_state(void)
{
    return &screen_state;
}
void ui_pop(void)
{
    pops++;
    if (screen_active) {
        leave();
        screen_active = false;
    }
}
void ui_home(void)
{
    ui_pop();
}
int ui_key_digit(uint8_t key)
{
    (void)key;
    return -1;
}
bool radio_get_channel(codeplug_channel_t *channel)
{
    if (channel_requested) {
        *channel = requested_channel;
    }
    return channel_requested;
}
void radio_set_channel(const codeplug_channel_t *channel)
{
    if (channel_monitored &&
        (!channel || channel->rx_freq != requested_channel.rx_freq || channel->mode != requested_channel.mode)) {
        channel_monitored = false;
    }
    channel_requested = channel != NULL;
    if (channel_requested) {
        requested_channel = *channel;
    }
}
bool radio_channel_busy(void)
{
    return channel_requested;
}
bool radio_monitoring_channel(const codeplug_channel_t *channel)
{
    return channel_monitored && channel && channel->rx_freq == requested_channel.rx_freq &&
           channel->mode == requested_channel.mode;
}
void radio_monitor(const codeplug_channel_t *channel)
{
    channel_monitored = channel && codeplug_mode_is_analog(channel->mode);
}
bool custom_data_read(uint32_t type, uint8_t *data, uint32_t length)
{
    (void)type;
    (void)data;
    (void)length;
    return false;
}
bool custom_data_write(uint32_t type, const uint8_t *data, uint32_t length)
{
    (void)type;
    (void)data;
    (void)length;
    return true;
}
void power_off_save_register(void (*callback)(void))
{
    (void)callback;
}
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

static void prepare_channel(uint8_t mode)
{
    requested_channel = (codeplug_channel_t){
        .mode = mode,
        .rx_freq = 14575000,
        .tx_freq = 14515000,
        .rx_tone = CODEPLUG_CSS_NONE,
        .tx_tone = 0x0825,
    };
    channel_requested = true;
    channel_monitored = false;
    receiver_on = false;
    screen_active = true;
    screen_state = 0;
    pops = 0;
    start_ok = true;
    playing = false;
    saved_read = false;
    frequency = 901;
}

static void exclusive_reception(void)
{
    const uint8_t modes[] = {CODEPLUG_MODE_FM, CODEPLUG_MODE_DMR, CODEPLUG_MODE_P25, CODEPLUG_MODE_NXDN};
    const uint8_t exits[] = {UI_KEY_RED, UI_KEY_SK1, UI_KEY_PTT, UI_KEY_RED};

    for (unsigned i = 0; i < sizeof(modes) / sizeof(modes[0]); i++) {
        prepare_channel(modes[i]);
        channel_monitored = modes[i] == CODEPLUG_MODE_FM;
        codeplug_channel_t before = requested_channel;
        bool monitor_before = channel_monitored;

        enter(NULL);
        assert(screen_active && playing && receiver_on);
        assert(!channel_requested && !channel_at_start && !channel_monitored);
        ui_event_t signal = {.type = UI_EVENT_DATA, .what = UI_DATA_SIGNAL};
        ui_event_t timer = {.type = UI_EVENT_TIMER};
        assert(handle(&signal));
        (void)handle(&timer);
        assert(screen_active && playing && receiver_on && !channel_requested && pops == 0);

        ui_event_t exit = {
            .type = exits[i] == UI_KEY_PTT ? UI_EVENT_KEY_PRESS : UI_EVENT_KEY_RELEASE,
            .key = exits[i],
        };
        (void)handle(&exit);
        assert(pops == 1 && !screen_active && !playing && !receiver_on);
        assert(channel_requested && memcmp(&requested_channel, &before, sizeof(before)) == 0);
        assert(channel_monitored == monitor_before);
    }
}

static void start_failure_restores_channel(void)
{
    const uint8_t modes[] = {CODEPLUG_MODE_P25, CODEPLUG_MODE_FM};

    for (unsigned i = 0; i < sizeof(modes) / sizeof(modes[0]); i++) {
        prepare_channel(modes[i]);
        channel_monitored = modes[i] == CODEPLUG_MODE_FM;
        codeplug_channel_t before = requested_channel;
        bool monitor_before = channel_monitored;

        start_ok = false;
        enter(NULL);
        assert(pops == 1 && !playing && !receiver_on);
        assert(!channel_at_start);
        assert(channel_requested && memcmp(&requested_channel, &before, sizeof(before)) == 0);
        assert(channel_monitored == monitor_before);
    }
}

static void no_channel_stays_disabled(void)
{
    prepare_channel(CODEPLUG_MODE_FM);
    channel_requested = false;
    enter(NULL);
    assert(playing && receiver_on && !channel_requested);
    ui_pop();
    assert(!playing && !receiver_on && !channel_requested);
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

    exclusive_reception();
    start_failure_restores_channel();
    no_channel_stays_disabled();
    puts("FM restart and exclusive reception tests passed");
    return 0;
}

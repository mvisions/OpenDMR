/*
 * Host test, from the repository root:
 * cc -std=c11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
 *   -Isrc/config -Isrc/hal -Isrc/drivers -Isrc/dmr -Isrc/graphics -Isrc/graphics/fonts \
 *   -Isrc/ui -Isrc/ui/text -Isrc/ui/widgets -Isrc/services -Isrc/app \
 *   tools/scan/test_p25_scan.c -Wl,--gc-sections -o /tmp/test_p25_scan && /tmp/test_p25_scan
 */
#include <assert.h>
#include <stdio.h>
#include "../../src/app/scan.c"

settings_t settings;
static uint32_t now;
static bool control, following, current, heard, audio, voice_reserved, locked, overlay;
static bool scanning, advancing;
static bool trunk_enabled;
static uint8_t scan_speed;
static uint8_t peak;
static uint16_t peak_samples;

bool extra_option(uint32_t bit) { return bit == EXTRA_OPTION_P25_TRUNK_FOLLOW && trunk_enabled; }
uint8_t extra_options_p25_scan_speed(void) { return scan_speed; }
uint32_t systime_get_ms(void) { return now; }
void radio_set_scanning(bool on) { scanning = on; if (!on) advancing = false; }
void dual_watch_scan_ended(void) {}
void ui_timer_start(uint32_t ms) { (void)ms; }
bool p25_lockout_ui_pauses_scan(void) { return overlay; }
bool p25_radio_call_is_current(void) { return current; }
bool p25_radio_following_call(void) { return following; }
bool p25_radio_control_heard(void) { return control; }
bool p25_radio_call(p25_call_t *call) { memset(call, 0, sizeof(*call)); call->active = locked; call->tgid = 42; return locked; }
bool p25_lockouts_has(uint16_t tgid) { return locked && tgid == 42; }
int p25_lockouts_count(bool permanent) { (void)permanent; return 0; }
bool p25_radio_heard_within(uint32_t ms) { (void)ms; return heard; }
bool nxdn_radio_heard_within(uint32_t ms) { (void)ms; return false; }
bool dmr_has_sync(void) { return false; }
bool radio_has_carrier(void) { return false; }
bool radio_audio_heard(void) { return audio; }
uint8_t radio_scan_peak(uint16_t *samples) { *samples = peak_samples; return peak; }
bool radio_p25_scan_move(bool force)
{
    if (!force && voice_reserved) return false;
    advancing = true;
    return true;
}

int main(void)
{
    scan_t scan = {0};
    settings.scan_delay = 5;
    trunk_enabled = true;
    assert(scan_dwell_ms(SCAN_P25, true) == 1000);
    assert(scan_dwell_ms(SCAN_P25, false) == 50);
    scan_speed = 1;
    assert(scan_dwell_ms(SCAN_P25, true) == 250);
    scan_speed = 2;
    assert(scan_dwell_ms(SCAN_P25, true) == 500);
    scan_speed = 3;
    assert(scan_dwell_ms(SCAN_P25, true) == 1000);
    scan_speed = 0;
    assert(scan_dwell_ms(SCAN_DMR, true) == 50);
    trunk_enabled = false;
    assert(scan_dwell_ms(SCAN_P25, true) == 50);
    trunk_enabled = true;
    current = true;
    now = 100;
    scan_moved(&scan, 1000);
    scan.floor = 70;
    peak = 90;
    peak_samples = 1;
    signal_check(&scan, SCAN_P25);
    assert(scan.waiting && scan.due_ms == 1100);
    peak_samples = 0;
    now = 0;
    scan_start(&scan, 50, 1);
    assert(scanning);

    now = 40;
    control = true;
    assert(!scan_tick(&scan, SCAN_P25));
    assert(scan_on_signal(&scan));
    now = 10039;
    assert(!scan_tick(&scan, SCAN_P25));
    now = 10040;
    assert(scan_tick(&scan, SCAN_P25));
    assert(advancing);

    advancing = false;
    scan_moved(&scan, 50);
    control = true;
    assert(!scan_tick(&scan, SCAN_P25));
    following = true;
    voice_reserved = true;
    audio = true;
    settings.scan_mode_pause = MODE_PAUSE;
    now += 30000;
    assert(!scan_tick(&scan, SCAN_P25));
    following = false;
    voice_reserved = false;
    audio = false;
    assert(!scan_tick(&scan, SCAN_P25));
    now += 4999;
    assert(!scan_tick(&scan, SCAN_P25));
    now++;
    assert(scan_tick(&scan, SCAN_P25));

    advancing = false;
    scan_moved(&scan, 50);
    control = false;
    voice_reserved = true;
    now += 50;
    assert(!scan_tick(&scan, SCAN_P25));
    following = true;
    assert(!scan_tick(&scan, SCAN_P25));
    ui_event_t up = {.type = UI_EVENT_KEY_PRESS, .key = UI_KEY_UP};
    assert(scan_key(&scan, &up) == SCAN_KEY_USED);
    assert(scan_tick(&scan, SCAN_P25));
    assert(advancing);

    scan_stop(&scan);
    assert(!scanning && !advancing);

    current = false;
    following = false;
    voice_reserved = false;
    control = true; // stale control data from the channel left
    now = 20000;
    scan_start(&scan, 1000, 1);
    now += 1000;
    assert(scan_tick(&scan, SCAN_P25));
    scan_stop(&scan);

    current = true;
    control = false;
    heard = true;
    audio = true;
    settings.scan_mode_pause = MODE_STOP;
    scan_start(&scan, 50, 1);
    now += 40;
    assert(!scan_tick(&scan, SCAN_P25));
    assert(!scan.active); // conventional P25 still obeys Stop mode

    heard = false;
    audio = false;
    control = true;
    scan_start(&scan, 1000, 1);
    assert(!scan_tick(&scan, SCAN_P25));
    following = true;
    voice_reserved = true;
    audio = true;
    now += 20000;
    assert(!scan_tick(&scan, SCAN_P25) && scan.active); // followed call is not cut by Stop
    scan_stop(&scan);
    puts("P25 scan tests passed");
    return 0;
}

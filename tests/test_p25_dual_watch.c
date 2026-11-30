#include <assert.h>
#include <stdio.h>

#include "../src/app/dual_watch.c"

settings_t settings;
const ui_screen_t channel_screen = {0};
const ui_screen_t vfo_screen = {0};
static bool blocked;
static bool modal;
static bool current_call = true;
static p25_call_t test_call = {.active = true, .tgid = 267};

bool p25_lockout_ui_pauses_scan(void) { return modal; }
bool p25_lockouts_has(uint16_t tgid) { return blocked && tgid == 267; }
bool p25_radio_call_is_current(void) { return current_call; }
bool p25_radio_call(p25_call_t *out) { *out = test_call; return test_call.active; }
bool p25_radio_heard_within(uint32_t ms) { (void)ms; return false; }
bool radio_audio_heard(void) { return true; }
bool radio_has_carrier(void) { return false; }
bool dmr_has_sync(void) { return false; }
bool vfo_screen_is_home(void) { return true; }
void dmr_set_tx_id(uint32_t id) { (void)id; }

int main(void)
{
    settings.dual_watch_path[0] = -1;
    settings.dual_watch_path[1] = -2;
    paths[0].channel.mode = CODEPLUG_MODE_P25;
    paths[1].channel.mode = CODEPLUG_MODE_FM;
    current = 0;
    state = STATE_RECEIVING;
    blocked = true;
    modal = true;
    assert(!watch(100));
    assert(current == 0);
    modal = false;
    current_call = false;
    watch(200);
    assert(current == 0);
    current_call = true;
    assert(watch(300));
    assert(current == 1 && state == STATE_WATCHING);
    puts("P25 dual-watch lockout tests passed");
    return 0;
}

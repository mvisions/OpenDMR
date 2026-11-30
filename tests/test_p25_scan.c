#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "dmr.h"
#include "nxdn_radio.h"
#include "p25_radio.h"
#include "radio.h"
#include "scan.h"
#include "settings.h"

settings_t settings;
static uint32_t now = 100;
static bool dialog_open;
static bool blocked;
static bool current = true;
static bool audio;
static p25_call_t call = {.active = true, .tgid = 267};

uint32_t systime_get_ms(void) { return now; }
bool p25_lockout_ui_pauses_scan(void) { return dialog_open; }
bool p25_lockouts_has(uint16_t tgid) { return blocked && tgid == 267; }
int p25_lockouts_count(bool permanent) { (void)permanent; return blocked ? 1 : 0; }
bool p25_radio_call(p25_call_t *out) { *out = call; return call.active; }
bool p25_radio_call_is_current(void) { return current; }
bool p25_radio_heard_within(uint32_t ms) { (void)ms; return false; }
bool nxdn_radio_heard_within(uint32_t ms) { (void)ms; return false; }
bool dmr_has_sync(void) { return false; }
bool radio_has_carrier(void) { return false; }
bool radio_audio_heard(void) { return audio; }
uint8_t radio_scan_peak(uint16_t *samples) { *samples = 0; return 0; }
void radio_set_scanning(bool on) { (void)on; }
void dual_watch_scan_ended(void) {}

int main(void)
{
    scan_t scan = {.active = true, .state = 1, .due_ms = 10000};

    blocked = true;
    dialog_open = true;
    assert(!scan_tick(&scan, SCAN_P25));
    dialog_open = false;
    assert(scan_tick(&scan, SCAN_P25));
    scan.move_now = true;
    assert(scan_tick(&scan, SCAN_P25));
    assert(!scan.move_now);
    scan.state = 1;
    current = false;
    assert(!scan_tick(&scan, SCAN_P25));
    current = true;
    assert(!scan_tick(&scan, SCAN_DMR));
    call.lco = P25_LCO_UNIT;
    assert(!scan_tick(&scan, SCAN_P25));
    call.lco = 0;
    blocked = false;
    assert(!scan_tick(&scan, SCAN_P25));
    blocked = true;
    audio = true;
    settings.scan_mode_pause = 2;
    call.tgid = 0;
    assert(!scan_tick(&scan, SCAN_P25) && scan.active);
    call.tgid = 267;
    assert(scan_tick(&scan, SCAN_P25) && scan.active);
    puts("P25 scan lockout tests passed");
    return 0;
}

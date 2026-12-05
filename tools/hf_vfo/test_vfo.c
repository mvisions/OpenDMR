/* Host regression test: build from the repository root as described in run.sh. */
#include <assert.h>
#include <stdio.h>
#include "../../src/app/vfo_screen.c"
#include "radio_internal.h"

settings_t settings;
const int16_t SOUND_KEY[] = {0}, SOUND_ACK[] = {0}, SOUND_ERROR[] = {0}, SOUND_KEY_FIRST_ITEM[] = {0};
static uint8_t stored[sizeof(codeplug_channel_t)];
static uint32_t stored_address;

void ui_key_beep(const int16_t *melody) { (void)melody; }
void power_off_save_register(void (*save)(void)) { (void)save; }
bool trx_locked(void) { return true; }

int ui_key_digit(uint8_t key)
{
    static const uint8_t keys[] = {UI_KEY_0, UI_KEY_1, UI_KEY_2, UI_KEY_3, UI_KEY_4, UI_KEY_5,
                                   UI_KEY_6, UI_KEY_7, UI_KEY_8, UI_KEY_9};
    for (int i = 0; i < 10; i++) {
        if (keys[i] == key) return i;
    }
    return -1;
}

bool flash_write(uint32_t addr, const uint8_t *data, uint32_t size)
{
    assert(size <= sizeof(stored));
    stored_address = addr;
    memcpy(stored, data, size);
    return true;
}

bool flash_read(uint32_t addr, uint8_t *data, uint32_t size)
{
    assert(addr == stored_address && size <= sizeof(stored));
    memcpy(data, stored, size);
    return true;
}

int main(void)
{
    loaded[0] = true;
    codeplug_channel_t *v = vfo();
    *v = (codeplug_channel_t){.rx_freq = 14400000, .tx_freq = 14500000, .mode = CODEPLUG_MODE_FM};
    ui_event_t key = {.key = UI_KEY_0, .type = UI_EVENT_KEY_PRESS};
    assert(!handle_entry(&key));
    for (unsigned mode = 0; mode < CODEPLUG_MODES; mode++) {
        v->mode = mode;
        assert(set_frequency(710000) == codeplug_mode_is_ssb(mode));
    }
    v->mode = CODEPLUG_MODE_LSB;
    const uint8_t digits[] = {UI_KEY_0, UI_KEY_0, UI_KEY_7, UI_KEY_1, UI_KEY_0, UI_KEY_0, UI_KEY_0, UI_KEY_0};
    for (unsigned i = 0; i < sizeof(digits); i++) {
        key.key = digits[i];
        assert(handle_entry(&key));
    }
    assert(!digit_entry_active(&entry) && v->rx_freq == 710000 && v->tx_freq == 14500000);
    step_frequency(1, false);
    assert(v->rx_freq == 710010);
    toggle_mode();
    assert(v->mode == CODEPLUG_MODE_USB);
    assert(codeplug_write_vfo(0, v));
    memset(v, 0, sizeof(*v));
    assert(codeplug_read_vfo(0, v) && v->mode == CODEPLUG_MODE_USB && v->rx_freq == 710010);
    assert(v->tx_freq == 14500000 && tx_check(v, true) != RADIO_TX_OK);
    v->mode = CODEPLUG_MODE_FM; // even a malformed split with an ordinary TX frequency must not key up
    assert(tx_check(v, true) != RADIO_TX_OK);
    v->mode = CODEPLUG_MODE_USB;
    assert(!set_frequency(699999) && !set_frequency(1400001));
    assert(set_frequency(700000) && set_frequency(1400000));
    uint32_t low, high;
    settings.vfo_scan_low[0] = 700000;
    settings.vfo_scan_high[0] = 14500000;
    scan_range(&low, &high);
    assert(low == 700000 && high == 1400000);
    editing_tx = true;
    assert(!set_frequency(700000) && !set_frequency(1400000) && v->tx_freq == 14500000);
    step_frequency(1, false);
    assert(v->rx_freq == 10800000);
    step_frequency(-1, false);
    assert(v->rx_freq == 1400000);
    assert(set_frequency(14500000));
    v->mode = CODEPLUG_MODE_FM;
    assert(tx_check(v, true) == RADIO_TX_OK);
    v->tx_freq = 710000;
    assert(tx_check(v, true) != RADIO_TX_OK);
    puts("PASS: VFO keypad, modes, limits, 100 Hz steps, scan, flash round-trip and PTT guard");
}

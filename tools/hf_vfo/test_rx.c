/* SPI and audio substitutes: test the tune request and the response to PLL status, not RF performance. */
#include <assert.h>
#include <stdio.h>
#include "../../src/drivers/trx_fd6818.c"
#include "radio_internal.h"
#include "settings.h"
#include "sound.h"
#include "ui.h"
#include "task.h"

radio_shared_t rs;
settings_t settings;
const int16_t SOUND_RX_BEGIN[] = {0};
static uint16_t regs[128];
static bool lock, af;

void trx_spi_write(uint8_t reg, uint16_t value) { assert(reg < 128); regs[reg] = value; }
bool trx_rx_locked_now(void) { return lock; }
void trx_read_signal(uint8_t *signal, uint8_t *noise) { *signal = 170; *noise = 0; }
bool trx_rx_tone_detected(uint16_t tone) { (void)tone; return true; }
void trx_af_out(bool on) { af = on; }
void leds_green(bool on) { (void)on; }
void modem_fm_audio(bool on) { (void)on; }
bool ui_post(const ui_event_t *ev) { (void)ev; return true; }
void sound_play(const int16_t *melody) { (void)melody; }
void gpio_output(uint32_t pin, bool on) { (void)pin; (void)on; }
uint32_t irq_save(void) { return 0; }
void irq_restore(uint32_t psr) { (void)psr; }
TickType_t xTaskGetTickCount(void) { return 100; }

int main(void)
{
    set_band(45000000);
    uint16_t uhf_band = regs[0x1a];
    set_band(1600000);
    uint16_t lowest_band = regs[0x1a];
    assert(uhf_band != lowest_band);
    set_band(45000000);
    set_band(710000);
    fd68xx_set_frequency(710000);
    assert(regs[0x1a] == lowest_band && (((uint32_t)regs[0x39] << 16) | regs[0x38]) == 710000);

    rs.has_channel = true;
    rs.channel = (codeplug_channel_t){.rx_freq = 710000, .mode = CODEPLUG_MODE_LSB, .sql = 1};
    rs.monitor = true;
    rs.monitor_freq = rs.channel.rx_freq;
    rs.monitor_mode = rs.channel.mode;
    squelch_check();
    assert(radio_hf_no_lock(710000) && !af && !rs.speaker_open);
    lock = true;
    squelch_check();
    assert(!rs.speaker_open);
    lock = false;
    squelch_check();
    lock = true;
    squelch_check(); squelch_check(); squelch_check();
    assert(!radio_hf_no_lock(710000) && af && rs.speaker_open);
    lock = false;
    squelch_check();
    assert(radio_hf_no_lock(710000) && !af && !rs.speaker_open);
    puts("PASS: actual HF frequency word, no stale UHF settings, loss/recovery of lock with monitor open (simulated)");
}

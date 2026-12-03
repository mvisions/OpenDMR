/*
 * Host test, from the repository root:
 * cc -std=c11 -O2 -ffunction-sections -fdata-sections \
 *   -Ivocoder/c/ambe -Ip25/c/p25 -Ip25/c/imbe -Isrc/config -Isrc/hal -Isrc/drivers \
 *   -Isrc/dmr -Isrc/graphics -Isrc/graphics/fonts -Isrc/ui -Isrc/ui/text -Isrc/ui/widgets \
 *   -Isrc/services -Isrc/app -Isrc/freertos/include -Isrc/freertos/portable/CK803 \
 *   tools/scan/test_p25_radio_scan.c src/services/radio.c -Wl,--gc-sections \
 *   -o /tmp/test_p25_radio_scan && /tmp/test_p25_radio_scan
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "radio_internal.h"
#include "extra_options.h"

static bool trunk_enabled;
static int critical_depth;
void vPortEnterCritical(void) { critical_depth++; }
void vPortExitCritical(void) { assert(critical_depth > 0); critical_depth--; }
BaseType_t xTaskGenericNotify(TaskHandle_t task, UBaseType_t index, uint32_t value,
                              eNotifyAction action, uint32_t *previous)
{
    (void)task; (void)index; (void)value; (void)action; (void)previous;
    return pdPASS;
}
bool extra_option(uint32_t bit) { return bit == EXTRA_OPTION_P25_TRUNK_FOLLOW && trunk_enabled; }
bool codeplug_frequency_is_valid(uint32_t frequency) { return frequency >= 10000000 && frequency <= 52000000; }

int main(void)
{
    const uint32_t control = 45000000, voice = 45100000;
    memset(&rs, 0, sizeof(rs));
    rs.has_requested = true;
    rs.requested.rx_freq = control;
    rs.requested.mode = CODEPLUG_MODE_P25;
    rs.requested.flag4 = FLAG4_RX_ONLY;
    rs.p25_running = true;

    assert(radio_p25_control_is_current(control, 0));
    assert(!radio_p25_control_is_current(control, 1));
    assert(radio_p25_follow_allowed());
    rs.is_scanning = true;
    assert(!radio_p25_follow_allowed());
    rs.dual_watch = true;
    assert(radio_p25_follow_allowed());
    rs.dual_watch = false;
    trunk_enabled = true;
    assert(radio_p25_follow_allowed());
    rs.requested.flag4 = 0;
    assert(!radio_p25_follow_allowed());
    assert(!radio_p25_follow_frequency(control, 0, voice));
    rs.requested.flag4 = FLAG4_RX_ONLY;
    assert(!radio_p25_follow_frequency(control + 1, 0, voice));

    assert(radio_p25_follow_frequency(control, 0, voice));
    assert(rs.p25_follow_pending && rs.p25_follow_voice);
    assert(!radio_p25_scan_move(false));
    assert(radio_p25_follow_frequency(control, 0, control));
    assert(!rs.p25_follow_voice);
    assert(radio_p25_scan_move(false));
    assert(!radio_p25_follow_frequency(control, 0, voice));

    codeplug_channel_t next = rs.requested;
    next.rx_freq += 1250;
    radio_set_channel(&next);
    assert(!rs.p25_scan_advancing && !rs.p25_follow_voice && rs.has_new_channel);
    assert(!radio_p25_control_is_current(control, 0));
    assert(!radio_p25_control_is_current(next.rx_freq, 0));
    assert(!radio_p25_follow_frequency(control, 0, voice));
    rs.has_new_channel = false;
    assert(!radio_p25_follow_frequency(control, 0, voice));
    assert(!radio_p25_follow_frequency(next.rx_freq, 0, voice));
    assert(radio_p25_follow_frequency(next.rx_freq, rs.channel_gen, voice));
    assert(radio_p25_scan_move(true));
    assert(!radio_p25_follow_frequency(next.rx_freq, rs.channel_gen, voice));
    assert(critical_depth == 0);
    puts("P25 radio scan arbitration tests passed");
    return 0;
}

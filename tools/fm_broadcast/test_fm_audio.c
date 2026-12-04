/*
 * Host test (run from the repository root):
 * cc -std=c11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
 *   -Itools/fm_broadcast/test_include -Isrc/config -Isrc/hal -Isrc/drivers
 * -Isrc/dmr \
 *   -Isrc/graphics -Isrc/graphics/fonts -Isrc/ui -Isrc/ui/text -Isrc/ui/widgets
 * \
 *   -Isrc/services -Isrc/app tools/fm_broadcast/test_fm_audio.c \
 *   -Wl,--gc-sections -o /tmp/test_fm_audio && /tmp/test_fm_audio
 */
#include "../../src/services/radio_rx.c"
#include <assert.h>
#include <stdio.h>

radio_shared_t rs;
static bool speaker_path;
static bool speaker_amp;
static bool raw_audio;
static int raw_audio_changes;

void gpio_output(uint32_t pin, bool level)
{
    if (pin == PIN_AUDIO_SW) {
        speaker_path = level;
    } else if (pin == PIN_AUDIO_AMP) {
        speaker_amp = level;
    } else {
        assert(false);
    }
}

uint32_t irq_save(void)
{
    return 0;
}
void irq_restore(uint32_t psr)
{
    (void)psr;
}
void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}
void trx_dmr_af(bool on)
{
    raw_audio = on;
    raw_audio_changes++;
}

static void reset_path(void)
{
    memset(&rs, 0, sizeof(rs));
    beep_path = false;
    audio_sw_fm = false;
    audio_sw_broadcast = false;
    speaker_path = false;
    speaker_amp = false;
    raw_audio = false;
    raw_audio_changes = 0;
}

static void without_channel(void)
{
    reset_path();
    radio_broadcast_amp(true);
    assert(speaker_path && speaker_amp && rs.broadcast_needs_amp);
    assert(raw_audio_changes == 0);

    radio_beep_path(true);
    assert(!speaker_path);
    radio_beep_path(false);
    assert(speaker_path);

    radio_broadcast_amp(false);
    assert(!speaker_path && !speaker_amp && !rs.broadcast_needs_amp);
    assert(raw_audio_changes == 0);
}

static void channel_stops_after_fm_starts(void)
{
    reset_path();
    rs.has_channel = true;
    rs.channel.mode = CODEPLUG_MODE_FM;
    audio_sw_fm = true;
    radio_broadcast_amp(true);

    rs.has_channel = false;
    audio_sw_fm = false;
    audio_switch();
    assert(speaker_path && speaker_amp);

    radio_broadcast_amp(false);
    assert(!speaker_path && !speaker_amp);
}

static void digital_path_restored(void)
{
    reset_path();
    rs.has_channel = true;
    rs.channel.mode = CODEPLUG_MODE_P25;
    raw_audio = true;

    radio_broadcast_amp(true);
    assert(speaker_path && speaker_amp && !raw_audio && raw_audio_changes == 1);
    radio_broadcast_amp(false);
    assert(!speaker_path && !speaker_amp && raw_audio && raw_audio_changes == 2);
}

int main(void)
{
    without_channel();
    channel_stops_after_fm_starts();
    digital_path_restored();
    puts("FM audio path tests passed");
    return 0;
}

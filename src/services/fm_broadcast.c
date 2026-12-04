/*
 * Copyright (C) 2026      OpenDM32 contributors
 * Copyright (C) 2026      Junqiang Shi, VA3BPF / BG8AM
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer
 *    in the documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * 4. Use of this source code or binary releases for commercial purposes is strictly forbidden. This includes, without limitation,
 *    incorporation in a commercial product or incorporation into a product or project which allows commercial use.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
 * USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * OpenDMR, service: the FM broadcast receiver. From firmware/dh4570_IAP/user/SOURCE/functions/fmRadio.c (the
 * register use and the RDS decoding) and hardware/RDA5807.c (the chip access).
 *
 * The chip is an RDA5807M on a software I2C (SDIO GPIO 0x19, SCLK GPIO 0x1A, the DM-32 pin map of the OpenDM32 forum thread),
 * 16-bit registers through the random access address 0x11 (drivers/rda5807.c); 32.768 kHz crystal, antenna on LNAP,
 * its audio straight to the speaker amplifier (radio.c: the amplifier's broadcast user).
 */

#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "rda5807.h"
#include "radio.h"
#include "radio_hooks.h"
#include "fm_broadcast.h"
#include "fm_rds.h"
#include "debug_log.h"

// Registers
#define REG_CTRL    0x02
#define REG_CHANNEL 0x03
#define REG_VOLUME  0x05
#define REG_STATUS  0x0A
#define REG_RSSI    0x0B
#define REG_RDS_A   0x0C // blocks A - D: 0x0C - 0x0F

// REG_CTRL
#define CTRL_DHIZ       0x8000 // audio outputs driven
#define CTRL_DMUTE      0x4000 // not muted
#define CTRL_SEEKUP     0x0200
#define CTRL_SEEK       0x0100
#define CTRL_RDS_EN     0x0008
#define CTRL_NEW_METHOD 0x0004
#define CTRL_SOFT_RESET 0x0002
#define CTRL_ENABLE     0x0001
#define CTRL_ON         (CTRL_DHIZ | CTRL_RDS_EN | CTRL_NEW_METHOD | CTRL_ENABLE) // 32.768 kHz clock: CLK_MODE 000

// REG_CHANNEL: channel in bits 15 - 6, TUNE; band 87 - 108 MHz (00), 100 kHz spacing (00)
#define CHANNEL_SHIFT 6
#define CHANNEL_TUNE  0x0010
// REG_VOLUME: LNAP input (the antenna is there), volume 15 (the volume knob does the rest)
#define VOLUME_VALUE 0x888F
// REG_STATUS
#define STATUS_RDSR 0x8000 // an RDS group is ready
#define STATUS_STC  0x4000 // seek / tune complete
#define STATUS_ST   0x0400 // stereo
#define STATUS_CHAN 0x03FF
// REG_RSSI
#define RSSI_SHIFT   9
#define RSSI_FM_TRUE 0x0100
#define RSSI_BLERB   0x0003 // block B errors (0: none)

#define CRYSTAL_START_MS 500 // datasheet: 0.5 s after enabling, before the volume and the tune
#define AMP_START_MS     75  // the amplifier on before the sound (voice_play.c): no click
#define CHIP_ATTEMPTS    3

#define RDS_SAME_GROUP_MS   60   // the same blocks again sooner: the group read twice (a group every 88 ms)

static bool is_on = false;
static bool seeking = false;
static uint16_t seek_bits = 0; // CTRL_SEEK and its direction while seeking
static bool muted = false;
static uint16_t frequency = 999;

static uint16_t rds_last_blocks[4];
static TickType_t rds_last_tick;
static bool rds_io_error_logged;

/* The chip */

static bool chip_write(uint8_t reg, uint16_t value)
{
    for (int i = 0; i < CHIP_ATTEMPTS; i++) {
        if (rda5807_write(reg, value)) {
            return true;
        }
    }
    return false;
}

static bool chip_read(uint8_t reg, uint16_t *value)
{
    *value = 0;
    for (int i = 0; i < CHIP_ATTEMPTS; i++) {
        if (rda5807_read(reg, value)) {
            return true;
        }
    }
    return false;
}

static void chip_wait_crystal(void)
{
    vTaskDelay(pdMS_TO_TICKS(CRYSTAL_START_MS)); // the caller is the UI task
}

static void audio_amplifier(bool on)
{
    radio_broadcast_amp(on);
}

/* RDS */

bool fm_broadcast_poll_rds(void)
{
    uint16_t status = 0;
    uint16_t errors = 0;
    uint16_t block[4];

    if (!is_on || seeking) {
        return false;
    }
    if (!chip_read(REG_STATUS, &status)) {
        goto read_failed;
    }
    if ((status & STATUS_RDSR) == 0) {
        return false;
    }
    if (!chip_read(REG_RSSI, &errors)) {
        goto read_failed;
    }
    for (int i = 0; i < 4; i++) {
        if (!chip_read(REG_RDS_A + i, &block[i])) {
            goto read_failed;
        }
    }
    rds_io_error_logged = false;
    if (errors & RSSI_BLERB) {
        return false; // the group type is not certain
    }

    TickType_t now = xTaskGetTickCount();

    if ((memcmp(block, rds_last_blocks, sizeof(block)) == 0) && ((now - rds_last_tick) < pdMS_TO_TICKS(RDS_SAME_GROUP_MS))) {
        return false; // the group just read: not a second reception
    }
    memcpy(rds_last_blocks, block, sizeof(block));
    rds_last_tick = now;

    return fm_rds_decode(block);

read_failed:
    if (!rds_io_error_logged) {
        debug_log("FM RDS I2C read failed");
        rds_io_error_logged = true;
    }
    return false;
}

const char *fm_broadcast_rds_name(void)
{
    return fm_rds_name();
}

const char *fm_broadcast_rds_text(void)
{
    return fm_rds_text();
}

/* Receiver */

static uint16_t ctrl(void)
{
    return CTRL_ON | (muted ? 0 : CTRL_DMUTE);
}

bool fm_broadcast_mute(bool mute)
{
    if (is_on && (mute != muted)) {
        uint16_t value = CTRL_ON | (mute ? 0 : CTRL_DMUTE) | (seeking ? seek_bits : 0);

        if (!chip_write(REG_CTRL, value)) {
            return false;
        }
        muted = mute;
    }
    return true;
}

bool fm_broadcast_start(uint16_t start_frequency)
{
    if (!chip_write(REG_CTRL, CTRL_SOFT_RESET)) {
        return false;
    }
    muted = true; // until the amplifier has started
    if (!chip_write(REG_CTRL, ctrl())) {
        goto failed;
    }
    chip_wait_crystal();
    if (!chip_write(REG_VOLUME, VOLUME_VALUE)) {
        goto failed;
    }
    is_on = true;
    seeking = false;
    if (!fm_broadcast_tune(start_frequency) || !fm_broadcast_pause(false)) {
        goto failed;
    }
    return true;

failed:
    audio_amplifier(false);
    if (!chip_write(REG_CTRL, 0x0000)) {
        debug_log("FM receiver power down failed");
    }
    is_on = false;
    seeking = false;
    return false;
}

// The amplifier on, then the sound; the sound off, then the amplifier (the caller sets the squelch's mute after)
bool fm_broadcast_pause(bool pause)
{
    if (!is_on) {
        return true;
    }
    if (pause) {
        bool ok = fm_broadcast_mute(true);

        audio_amplifier(false);
        return ok;
    } else {
        audio_amplifier(true);
        vTaskDelay(pdMS_TO_TICKS(AMP_START_MS));
        if (!fm_broadcast_mute(false)) {
            audio_amplifier(false);
            return false;
        }
    }
    return true;
}

void fm_broadcast_stop(void)
{
    if (is_on) {
        if (!fm_broadcast_mute(true)) {
            debug_log("FM receiver mute failed on stop");
        }
        audio_amplifier(false);
        if (!chip_write(REG_CTRL, 0x0000)) {
            debug_log("FM receiver power down failed");
        }
        is_on = false;
        seeking = false;
    }
}

bool fm_broadcast_is_on(void)
{
    return is_on;
}

bool fm_broadcast_tune(uint16_t to)
{
    if (to < FM_BROADCAST_FREQ_MIN) {
        to = FM_BROADCAST_FREQ_MAX;
    } else if (to > FM_BROADCAST_FREQ_MAX) {
        to = FM_BROADCAST_FREQ_MIN;
    }
    if (seeking) {
        if (!chip_write(REG_CTRL, ctrl())) {
            return false;
        }
        seeking = false;
    }
    if (!chip_write(REG_CHANNEL, ((to - FM_BROADCAST_FREQ_MIN) << CHANNEL_SHIFT) | CHANNEL_TUNE)) {
        return false;
    }
    frequency = to;
    fm_rds_clear();
    return true;
}

bool fm_broadcast_seek(bool up)
{
    uint16_t bits = CTRL_SEEK | (up ? CTRL_SEEKUP : 0);

    if (!chip_write(REG_CTRL, ctrl() | bits)) {
        return false;
    }
    seek_bits = bits;
    seeking = true;
    fm_rds_clear();
    return true;
}

bool fm_broadcast_get_status(fm_broadcast_status_t *status)
{
    uint16_t chip_status = 0;
    uint16_t rssi = 0;

    if (!chip_read(REG_STATUS, &chip_status) || !chip_read(REG_RSSI, &rssi)) {
        return false;
    }
    if (seeking) {
        if (chip_status & STATUS_STC) {
            if (!chip_write(REG_CTRL, ctrl())) {
                return false;
            }
            seeking = false;
        }
        frequency = FM_BROADCAST_FREQ_MIN + (chip_status & STATUS_CHAN);
    }

    status->frequency = frequency;
    status->rssi = rssi >> RSSI_SHIFT;
    status->station = ((rssi & RSSI_FM_TRUE) != 0);
    status->stereo = ((chip_status & STATUS_ST) != 0);
    status->seeking = seeking;
    return true;
}

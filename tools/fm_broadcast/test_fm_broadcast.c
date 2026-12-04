/*
 * Host test:
 * cc -std=c11 -Wall -Wextra -Werror -Itools/fm_broadcast/test_include -Isrc/services -Isrc/drivers \
 *   tools/fm_broadcast/test_fm_broadcast.c src/services/fm_broadcast.c src/services/fm_rds.c -o /tmp/test_fm_broadcast
 * /tmp/test_fm_broadcast
 */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "fm_broadcast.h"

static int fail_write_reg = -1;
static int fail_write_count;
static int fail_read_reg = -1;
static int fail_read_count;
static int writes;
static uint16_t chip_frequency;
static uint16_t chip_status;
static uint16_t chip_rssi = (50u << 9) | 0x100;
static uint16_t chip_rds[4];
static bool amplifier;
static int log_lines;

bool rda5807_write(uint8_t reg, uint16_t value)
{
    writes++;
    if (reg == fail_write_reg && fail_write_count > 0) {
        fail_write_count--;
        return false;
    }
    if (reg == 0x03) {
        chip_frequency = 870 + (value >> 6);
    }
    return true;
}

bool rda5807_read(uint8_t reg, uint16_t *value)
{
    if (reg == fail_read_reg && fail_read_count > 0) {
        fail_read_count--;
        return false;
    }
    if (reg == 0x0a) {
        *value = chip_status;
    } else if (reg >= 0x0c && reg <= 0x0f) {
        *value = chip_rds[reg - 0x0c];
    } else {
        *value = chip_rssi;
    }
    return true;
}

TickType_t xTaskGetTickCount(void) { return 0; }
void vTaskDelay(TickType_t ticks) { (void)ticks; }
void radio_broadcast_amp(bool on) { amplifier = on; }
void debug_log_line(const char *file, int line, const char *format, ...)
{
    (void)file;
    (void)line;
    (void)format;
    log_lines++;
}

int main(void)
{
    fm_broadcast_status_t status = {0};
    int before;

    assert(fm_broadcast_start(901));
    assert(amplifier && chip_frequency == 901);

    chip_status = 0x8000;
    chip_rds[1] = 0x2000;
    chip_rds[2] = 0x4142;
    chip_rds[3] = 0x4344;
    for (int reg = 0x0b; reg <= 0x0f; reg++) {
        fail_read_reg = reg;
        fail_read_count = 3;
        assert(!fm_broadcast_poll_rds());
        assert(fm_broadcast_rds_text()[0] == '\0');
    }
    assert(log_lines == 1);
    assert(fm_broadcast_poll_rds());
    assert(strcmp(fm_broadcast_rds_text(), "ABCD") == 0);
    chip_status = 0;

    fail_write_reg = 0x03;
    fail_write_count = 3;
    assert(!fm_broadcast_tune(1046));
    assert(fm_broadcast_get_status(&status));
    assert(status.frequency == 901 && chip_frequency == 901);

    fail_write_count = 2;
    before = writes;
    assert(fm_broadcast_tune(1046));
    assert(writes - before == 3 && chip_frequency == 1046);

    assert(fm_broadcast_get_status(&status));
    assert(status.frequency == 1046 && status.station && status.rssi == 50);
    fail_read_reg = 0x0b;
    fail_read_count = 3;
    assert(!fm_broadcast_get_status(&status));
    assert(status.frequency == 1046 && status.station && status.rssi == 50);

    fail_write_reg = 0x02;
    fail_write_count = 3;
    assert(!fm_broadcast_seek(true));
    assert(fm_broadcast_get_status(&status) && !status.seeking);
    assert(fm_broadcast_seek(true));
    fail_read_reg = 0x0a;
    fail_read_count = 3;
    assert(!fm_broadcast_get_status(&status));
    chip_status = 1046 - 870;
    assert(fm_broadcast_get_status(&status) && status.seeking);
    chip_status = 0x4000 | (1046 - 870);
    fail_write_count = 3;
    assert(!fm_broadcast_get_status(&status));
    assert(fm_broadcast_get_status(&status) && !status.seeking && status.frequency == 1046);

    fail_write_count = 3;
    assert(!fm_broadcast_mute(true));
    before = writes;
    assert(fm_broadcast_mute(true));
    assert(writes == before + 1);
    fm_broadcast_stop();
    assert(!amplifier && !fm_broadcast_is_on());

    fail_write_reg = 0x05;
    fail_write_count = 3;
    assert(!fm_broadcast_start(901));
    assert(!amplifier && !fm_broadcast_is_on());
    puts("FM communication tests passed");
    return 0;
}

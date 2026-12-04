#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../../src/services/extra_options.c"

static uint8_t flash[16];
static bool fail_read, fail_write, corrupt_write;

bool flash_read(uint32_t address, uint8_t *data, uint32_t length)
{
    assert(address == ADDRESS && length == sizeof(flash));
    if (fail_read) return false;
    memcpy(data, flash, length);
    return true;
}

bool flash_write(uint32_t address, const uint8_t *data, uint32_t length)
{
    assert(address == ADDRESS && length == sizeof(flash));
    if (fail_write) return false;
    memcpy(flash, data, length);
    if (corrupt_write) flash[4] ^= 1;
    return true;
}

int main(void)
{
    memset(flash, 0xFF, sizeof(flash));
    extra_options_load();
    extra_options_set_theme(7);
    extra_options_set_aprs_dmr_gateway(123456);
    extra_option_set(EXTRA_OPTION_HIDE_CALLER_PLACE, true);
    extra_options_block_t before, after;
    extra_options_get_block(&before);
    uint8_t original_flash[sizeof(flash)];
    memcpy(original_flash, flash, sizeof(flash));
    for (uint8_t speed = 0; speed <= 3; speed++) {
        assert(extra_options_set_p25_scan_speed_checked(speed));
        assert(extra_options_p25_scan_speed() == speed);
        extra_options_get_block(&after);
        assert((after.bits & ~EXTRA_OPTION_P25_SCAN_SPEED_MASK) == (before.bits & ~EXTRA_OPTION_P25_SCAN_SPEED_MASK));
        assert(after.theme == before.theme);
        assert(memcmp(after.aprs_gateway, before.aprs_gateway, sizeof(after.aprs_gateway)) == 0);
        for (size_t i = 0; i < sizeof(flash); i++) {
            if (i != 7) assert(flash[i] == original_flash[i]);
        }
        assert((flash[7] & ~0x06) == (original_flash[7] & ~0x06));
    }
    assert(!extra_options_set_p25_scan_speed_checked(4));
    assert(extra_options_p25_scan_speed() == 3);
    fail_write = true;
    assert(!extra_options_set_p25_scan_speed_checked(1));
    assert(extra_options_p25_scan_speed() == 3);
    fail_write = false;
    fail_read = true;
    assert(!extra_options_set_p25_scan_speed_checked(1));
    uint8_t sector[FLASH_SECTOR_SIZE] = {0};
    assert(!extra_options_keep_block(0x6000, sector));
    fail_read = false;
    corrupt_write = true;
    assert(!extra_options_set_p25_scan_speed_checked(2));
    corrupt_write = false;
    assert(extra_options_set_p25_scan_speed_checked(2));
    assert(extra_options_keep_block(0x6000, sector));
    assert(memcmp(&sector[ADDRESS - 0x6000], flash, sizeof(flash)) == 0);
    puts("P25 extra options persistence tests passed");
    return 0;
}

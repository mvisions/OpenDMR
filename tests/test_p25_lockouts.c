#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "custom_data.h"
#include "p25_lockouts.h"

static uint8_t flash[4 + 2 * P25_LOCKOUT_MAX];
static bool present;
static bool fail_write;
static bool fail_read;
static uint32_t length;
static int logged;

uint32_t custom_data_find(uint32_t type, uint32_t *out_length)
{
    assert(type == CUSTOM_DATA_TYPE_P25_LOCKOUTS);
    if (!present) {
        return 0;
    }
    *out_length = length;
    return 1;
}

bool custom_data_read(uint32_t type, uint8_t *data, uint32_t size)
{
    assert(type == CUSTOM_DATA_TYPE_P25_LOCKOUTS);
    if (fail_read || size != length) {
        return false;
    }
    memcpy(data, flash, size);
    return true;
}

bool custom_data_write(uint32_t type, const uint8_t *data, uint32_t size)
{
    assert(type == CUSTOM_DATA_TYPE_P25_LOCKOUTS);
    assert(size == sizeof(flash));
    if (fail_write) {
        return false;
    }
    memcpy(flash, data, size);
    length = size;
    present = true;
    return true;
}

void debug_log_line(const char *file, int line, const char *format, ...)
{
    (void)file;
    (void)line;
    (void)format;
    logged++;
}

int main(void)
{
    p25_lockouts_load();
    assert(!p25_lockouts_add(0, false));
    assert(p25_lockouts_add(267, false));
    assert(p25_lockouts_add(267, false));
    assert(p25_lockouts_count(false) == 1);
    assert(p25_lockouts_has(267));

    fail_write = true;
    assert(!p25_lockouts_add(267, true));
    assert(p25_lockouts_count(false) == 1 && p25_lockouts_count(true) == 0);
    fail_write = false;
    assert(p25_lockouts_add(267, true));
    assert(p25_lockouts_count(false) == 0 && p25_lockouts_count(true) == 1);
    assert(p25_lockouts_add(527, false));
    p25_lockouts_load();
    assert(p25_lockouts_has(267) && !p25_lockouts_has(527));
    assert(p25_lockouts_get(true, 0) == 267);

    fail_write = true;
    assert(!p25_lockouts_add(267, false));
    assert(p25_lockouts_count(true) == 1 && p25_lockouts_count(false) == 0);
    assert(!p25_lockouts_remove(true, 0));
    assert(p25_lockouts_has(267));
    assert(!p25_lockouts_clear());
    fail_write = false;
    assert(p25_lockouts_add(267, false));
    assert(p25_lockouts_count(true) == 0 && p25_lockouts_count(false) == 1);
    p25_lockouts_load();
    assert(!p25_lockouts_has(267));
    assert(p25_lockouts_add(267, true));
    assert(p25_lockouts_remove(true, 0));
    assert(!p25_lockouts_has(267));
    for (int i = 1; i <= P25_LOCKOUT_MAX; i++) {
        assert(p25_lockouts_add((uint16_t)i, false));
    }
    assert(!p25_lockouts_add(100, false));
    assert(p25_lockouts_clear());
    assert(p25_lockouts_count(false) == 0);

    length--;
    p25_lockouts_load();
    assert(logged == 1);
    assert(!p25_lockouts_add(267, true));
    assert(p25_lockouts_add(267, false));
    puts("P25 lockout tests passed");
    return 0;
}

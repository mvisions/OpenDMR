/*
 * cc -std=c11 -Wall -Wextra -Werror -Isrc/services \
 *   tools/extra_options/test_cable_frame.c src/services/cable_frame.c -o /tmp/test_cable_frame && /tmp/test_cable_frame
 */
#include <assert.h>
#include <stdio.h>
#include "cable_frame.h"
#include "cable_link.h"

static void check_complete(const uint8_t *frame, unsigned length)
{
    for (unsigned n = 1; n < length; n++) {
        assert(cable_frame_state(frame, n, true, false) == CABLE_FRAME_WAIT);
        assert(cable_frame_state(frame, n, true, true) == CABLE_FRAME_INCOMPLETE);
    }
    assert(cable_frame_state(frame, length, false, false) == CABLE_FRAME_READY);
}

int main(void)
{
    const uint8_t update[] = {'D', 'U', 'U', 'P', 'D', '!'};
    const uint8_t speed[] = {'D', 'S', 0, 4};
    const uint8_t crc[] = {'D', 'K', 0, 0, 0, 0};
    const uint8_t p25[] = {'D', 'J', 'P', '2', '5', '!', 0xff, 1, 2, 3, 4, 5, 6, 7, 8};
    const uint8_t prep[] = {'X', 1, 0, 0, 1};
    const uint8_t data[] = {'X', 2, 0, 0, 0, 0, 0, 3, 'a', 'b', 'c'};
    const uint8_t date[] = {'C', 6, 7, 1, 2, 3, 4};
    const uint8_t oversized[] = {'D', 't', 0xff, 0xff};
    const uint8_t packed_read[] = {'D', 'Z', 0, 0, 0, 0, 16, 0};
    const uint8_t bad_data[] = {'X', 2, 0, 0, 0, 0, 0xff, 0xff};
    const uint8_t eeprom[] = {'X', 4, 0, 0, 0, 0, 0, 1, 42};
    const uint8_t cli_state[] = {'D', 't', 0, 5, 's', 't', 'a', 't', 'e'};
    const uint8_t legacy_fake_write[] = {'W', 2};
    const uint8_t unknown[] = {'D', '?'};

    assert(cable_frame_state(update, 0, true, true) == CABLE_FRAME_WAIT);
    check_complete(update, sizeof(update));
    check_complete(speed, sizeof(speed));
    check_complete(crc, sizeof(crc));
    check_complete(p25, sizeof(p25));
    check_complete(prep, sizeof(prep));
    check_complete(data, sizeof(data));
    check_complete(date, sizeof(date));
    check_complete(packed_read, sizeof(packed_read));
    assert(cable_frame_state(oversized, sizeof(oversized), false, false) == CABLE_FRAME_INVALID);
    // The existing X handler rejects an oversized payload once it has its header.
    assert(cable_frame_state(bad_data, sizeof(bad_data), false, false) == CABLE_FRAME_READY);
    check_complete(eeprom, sizeof(eeprom));
    check_complete(cli_state, sizeof(cli_state));
    assert(cable_frame_state(legacy_fake_write, sizeof(legacy_fake_write), true, false) == CABLE_FRAME_READY);
    assert(cable_frame_state(unknown, sizeof(unknown), false, false) == CABLE_FRAME_WAIT);
    assert(cable_frame_state(unknown, sizeof(unknown), true, false) == CABLE_FRAME_READY);
    puts("Cable frame tests passed");
    return 0;
}

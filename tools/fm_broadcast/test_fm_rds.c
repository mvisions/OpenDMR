/*
 * cc -std=c11 -Wall -Wextra -Werror -Isrc/services \
 *   tools/fm_broadcast/test_fm_rds.c src/services/fm_rds.c -o /tmp/test_fm_rds && /tmp/test_fm_rds
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "fm_rds.h"

int main(void)
{
    uint16_t block[4] = {0};
    const uint16_t name[] = {0x5445, 0x5354, 0x4e41, 0x4d45};

    fm_rds_clear();
    for (int turn = 0; turn < 2; turn++) {
        for (int segment = 0; segment < 4; segment++) {
            block[1] = segment;
            block[3] = name[segment];
            assert(fm_rds_decode(block) == (turn == 1 && segment == 3));
        }
    }
    assert(strcmp(fm_rds_name(), "TESTNAME") == 0);

    block[1] = 0x2000;
    block[2] = 0x4142;
    block[3] = 0x4344;
    assert(fm_rds_decode(block));
    assert(strcmp(fm_rds_text(), "ABCD") == 0);
    block[2] = 0x4546;
    assert(!fm_rds_decode(block));
    assert(strcmp(fm_rds_text(), "ABCD") == 0);
    assert(fm_rds_decode(block));
    assert(strcmp(fm_rds_text(), "EFCD") == 0);
    block[1] = 0x2010;
    block[2] = 0x4748;
    assert(fm_rds_decode(block));
    assert(strcmp(fm_rds_text(), "GHCD") == 0);
    fm_rds_clear();
    assert(fm_rds_name()[0] == '\0' && fm_rds_text()[0] == '\0');
    puts("FM RDS decoder tests passed");
    return 0;
}

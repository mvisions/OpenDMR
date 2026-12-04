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

#include <string.h>
#include "fm_broadcast.h"
#include "fm_rds.h"

#define RDS_GROUP_PS        0
#define RDS_GROUP_TEXT      2
#define RDS_VERSION_B       0x0800
#define RDS_CARRIAGE_RETURN 0x0D
#define RDS_NAME_SEGMENTS   4
#define RDS_NAME_ALL        ((1U << RDS_NAME_SEGMENTS) - 1)

// Show a station name only after two complete, identical turns of its four segments.
static char rds_name[FM_BROADCAST_RDS_NAME + 1];
static char rds_name_heard[FM_BROADCAST_RDS_NAME];
static uint8_t rds_name_got;
static bool rds_name_same;
static int rds_name_last_segment = RDS_NAME_SEGMENTS - 1;
static char rds_text[FM_BROADCAST_RDS_TEXT + 1];
static char rds_text_candidate[FM_BROADCAST_RDS_TEXT];
static int rds_text_ab = -1;

void fm_rds_clear(void)
{
    memset(rds_name, 0, sizeof(rds_name));
    memset(rds_name_heard, 0, sizeof(rds_name_heard));
    rds_name_got = 0;
    rds_name_same = false;
    rds_name_last_segment = RDS_NAME_SEGMENTS - 1;
    memset(rds_text, 0, sizeof(rds_text));
    memset(rds_text_candidate, 0, sizeof(rds_text_candidate));
    rds_text_ab = -1;
}

static uint8_t rds_char(uint8_t c)
{
    return ((c < 0x20) || (c > 0x7E)) ? ' ' : c;
}

static bool rds_name_segment(int segment, uint8_t c1, uint8_t c2)
{
    char *heard = &rds_name_heard[segment * 2];
    char c[2] = {(char)rds_char(c1), (char)rds_char(c2)};
    bool turn_done;

    if (segment <= rds_name_last_segment) {
        rds_name_got = 0;
        rds_name_same = true;
    }
    if (segment != (rds_name_last_segment + 1) % RDS_NAME_SEGMENTS) {
        rds_name_same = false;
    }
    rds_name_last_segment = segment;
    if (memcmp(heard, c, 2) != 0) {
        rds_name_same = false;
        memcpy(heard, c, 2);
    }
    rds_name_got |= (uint8_t)(1U << segment);

    turn_done = (segment == (RDS_NAME_SEGMENTS - 1));
    if (!turn_done || !rds_name_same || (rds_name_got != RDS_NAME_ALL) ||
        (memcmp(rds_name, rds_name_heard, FM_BROADCAST_RDS_NAME) == 0)) {
        return false;
    }
    memcpy(rds_name, rds_name_heard, FM_BROADCAST_RDS_NAME);
    return true;
}

static bool rds_put(char *shown, char *candidate, int at, uint8_t c)
{
    if (c == RDS_CARRIAGE_RETURN) {
        bool changed = (shown[at] != 0);

        shown[at] = 0;
        return changed;
    }
    c = rds_char(c);
    if ((shown[at] == 0) || ((candidate[at] == c) && (shown[at] != c))) {
        bool changed = (shown[at] != c);

        shown[at] = (char)c;
        candidate[at] = (char)c;
        return changed;
    }
    candidate[at] = (char)c;
    return false;
}

bool fm_rds_decode(const uint16_t block[4])
{
    uint8_t group = block[1] >> 12;
    bool changed = false;

    if (group == RDS_GROUP_PS) {
        changed |= rds_name_segment(block[1] & 0x03, block[3] >> 8, block[3] & 0xFF);
    } else if (group == RDS_GROUP_TEXT) {
        int ab = (block[1] >> 4) & 1;
        int segment = block[1] & 0x0F;

        if (ab != rds_text_ab) {
            changed = (rds_text[0] != 0);
            memset(rds_text, 0, sizeof(rds_text));
            memset(rds_text_candidate, 0, sizeof(rds_text_candidate));
            rds_text_ab = ab;
        }
        if (block[1] & RDS_VERSION_B) {
            changed |= rds_put(rds_text, rds_text_candidate, segment * 2, block[3] >> 8);
            changed |= rds_put(rds_text, rds_text_candidate, (segment * 2) + 1, block[3] & 0xFF);
        } else {
            changed |= rds_put(rds_text, rds_text_candidate, segment * 4, block[2] >> 8);
            changed |= rds_put(rds_text, rds_text_candidate, (segment * 4) + 1, block[2] & 0xFF);
            changed |= rds_put(rds_text, rds_text_candidate, (segment * 4) + 2, block[3] >> 8);
            changed |= rds_put(rds_text, rds_text_candidate, (segment * 4) + 3, block[3] & 0xFF);
        }
    }
    return changed;
}

const char *fm_rds_name(void)
{
    return rds_name;
}

const char *fm_rds_text(void)
{
    return rds_text;
}

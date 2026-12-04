/*
 * Copyright (C) 2026 Junqiang Shi, VA3BPF / BG8AM
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
 *    disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
 *    following disclaimer in the documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote
 *    products derived from this software without specific prior written permission.
 *
 * 4. Use of this source code or binary releases for commercial purposes is strictly forbidden without the written
 *    permission of the copyright holder. This includes, without limitation, incorporation in a commercial product or
 *    incorporation into a product or project which allows commercial use.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "cable_frame.h"
#include "cable_link.h"

static uint32_t expected_length(const volatile uint8_t *request, uint32_t received)
{
    if (request[0] == 'R') {
        return 8;
    }
    if ((request[0] == 'X') || (request[0] == 'W')) {
        if (received < 2) {
            return 2;
        }
        if ((request[1] == CPS_WRITE_DATA) || (request[1] == CPS_WRITE_EEPROM)) {
            if (received < 8) {
                return ((request[0] == 'X') && (request[1] == CPS_WRITE_DATA)) ? 8 : 0;
            }
            uint32_t length = 8 + ((request[6] << 8) | request[7]);

            return (length > CABLE_LINK_BUFFER_SIZE) ? 8 : length;
        }
        if ((request[0] == 'X') && (request[1] == 1)) {
            return 5;
        }
        return 2;
    }
    if (request[0] == 'C') {
        if (received < 2) {
            return 2;
        }
        if (request[1] == 6) {
            return (received < 3 || request[2] != 7) ? 3 : 7;
        }
        return 2;
    }
    if (request[0] == 'D') {
        if (received < 2) {
            return 2;
        }
        switch (request[1]) {
            case 'k': return 5;
            case 'q': return 2;
            case 'a': return 6;
            case 'd': return 5;
            case 'p': return 2;
            case 's': return (received < 7) ? 7 : (7 + request[6]);
            case 'f': return 3;
            case 'n': return 9;
            case 'J': return 15;
            case 'U': return 6;
            case 'S': return 4;
            case 'K': return 6;
            case 'g': return 5;
            case 'w': return 3;
            case 'Z': return 8;
            case 'r': return 3;
            case 'Y': return 2;
            case 'm': return 8;
            case 'v': return 7;
            case 'V': return 11;
            case 'b': return 15;
            case 'x': return 22;
            case 'F': return 4;
            case 'W':
            case 'P': {
                if (received < 8) {
                    return 8;
                }
                return 8 + ((request[6] << 8) | request[7]);
            }
            default: break;
        }
    }
    return 0;
}

cable_frame_state_t cable_frame_state(const volatile uint8_t *request, uint32_t received,
                                      bool idle, bool timed_out)
{
    if (received == 0) {
        return CABLE_FRAME_WAIT;
    }
    uint32_t expected = expected_length(request, received);

    if (expected > CABLE_LINK_BUFFER_SIZE) {
        return CABLE_FRAME_INVALID;
    }
    if (expected != 0) {
        if (received >= expected) {
            return CABLE_FRAME_READY;
        }
        return timed_out ? CABLE_FRAME_INCOMPLETE : CABLE_FRAME_WAIT;
    }
    return (idle || ((request[0] == 'D') && timed_out)) ? CABLE_FRAME_READY : CABLE_FRAME_WAIT;
}

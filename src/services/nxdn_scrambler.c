#include "nxdn_scrambler.h"

void nxdn_scrambler_reset(nxdn_scrambler_t *scrambler, uint16_t key)
{
    scrambler->state = key & 0x7FFFu;
}

uint8_t nxdn_scrambler_next(nxdn_scrambler_t *scrambler)
{
    uint8_t output = (uint8_t)(scrambler->state & 1u);
    uint16_t feedback = (uint16_t)((scrambler->state ^ (scrambler->state >> 1)) & 1u);

    scrambler->state = (uint16_t)((scrambler->state >> 1) | (feedback << 14));
    return output;
}

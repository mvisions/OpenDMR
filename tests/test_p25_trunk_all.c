#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#include "../src/services/p25_radio.c"
#include "../src/app/radio_options.c"

static uint32_t options = EXTRA_OPTION_P25_TRUNK_FOLLOW;

bool extra_option(uint32_t bit)
{
    return (options & bit) != 0;
}

void extra_option_set(uint32_t bit, bool on)
{
    options = on ? (options | bit) : (options & ~bit);
}

int main(void)
{
    p25_group_grant grant = {.group_id = 42};

    tx_tgid = 42;
    assert(grant_matches_target(&grant));
    grant.group_id = 43;
    assert(!grant_matches_target(&grant));

    p25_trunk_all_change(1, 0);
    assert(extra_option(EXTRA_OPTION_P25_TRUNK_FOLLOW));
    assert(grant_matches_target(&grant));
    grant.group_id = UINT16_MAX;
    assert(grant_matches_target(&grant));
    grant.group_id = 0;
    assert(!grant_matches_target(&grant));

    p25_trunk_all_change(-1, 0);
    assert(extra_option(EXTRA_OPTION_P25_TRUNK_FOLLOW));
    assert(!grant_matches_target(&grant));
    grant.group_id = 42;
    assert(grant_matches_target(&grant));
    puts("P25 trunk talkgroup filtering passed");
    return 0;
}

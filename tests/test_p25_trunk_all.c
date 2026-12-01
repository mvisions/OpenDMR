#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "../src/services/p25_radio.c"
#include "../src/app/radio_options.c"
#include "custom_data.h"

static uint32_t options = EXTRA_OPTION_P25_TRUNK_FOLLOW;
static bool group_list_enabled;
static bool flash_present;
static uint8_t flash[4 + 2 * P25_LOCKOUT_MAX];

bool extra_option(uint32_t bit)
{
    return (options & bit) != 0;
}

void extra_option_set(uint32_t bit, bool on)
{
    options = on ? (options | bit) : (options & ~bit);
}

bool radio_get_channel(codeplug_channel_t *channel)
{
    memset(channel, 0, sizeof(*channel));
    channel->rx_group_list = group_list_enabled ? 1 : 0;
    return true;
}

bool codeplug_get_rx_group(int number, codeplug_rx_group_t *group)
{
    assert(number == 1);
    memset(group, 0, sizeof(*group));
    group->contacts[0] = 7;
    group->contacts[1] = 8;
    group->contact_count = 2;
    return true;
}

bool codeplug_get_contact(int index, codeplug_contact_t *contact)
{
    memset(contact, 0, sizeof(*contact));
    contact->id = index == 7 ? 43 : 44;
    contact->call_type = index == 7 ? CODEPLUG_CALL_GROUP : CODEPLUG_CALL_PRIVATE;
    return true;
}

uint32_t custom_data_find(uint32_t type, uint32_t *length)
{
    assert(type == CUSTOM_DATA_TYPE_P25_LOCKOUTS);
    *length = sizeof(flash);
    return flash_present ? 1 : 0;
}

bool custom_data_read(uint32_t type, uint8_t *data, uint32_t length)
{
    assert(type == CUSTOM_DATA_TYPE_P25_LOCKOUTS && length == sizeof(flash));
    memcpy(data, flash, length);
    return true;
}

bool custom_data_write(uint32_t type, const uint8_t *data, uint32_t length)
{
    assert(type == CUSTOM_DATA_TYPE_P25_LOCKOUTS && length == sizeof(flash));
    memcpy(flash, data, length);
    flash_present = true;
    return true;
}

void debug_log_line(const char *file, int line, const char *format, ...)
{
    (void)file;
    (void)line;
    (void)format;
    assert(false);
}

int main(void)
{
    p25_group_grant grant = {.group_id = 42};

    p25_lockouts_load();
    tx_tgid = 42;
    // The filter is off by default: every group is followed, with or without an RX group list
    assert(!extra_option(EXTRA_OPTION_P25_TRUNK_TG_FILTER));
    grant.group_id = 43;
    assert(grant_matches_target(&grant));
    group_list_enabled = true;
    grant.group_id = 44;
    assert(grant_matches_target(&grant));
    group_list_enabled = false;

    p25_trunk_filter_change(1, 0);
    assert(extra_option(EXTRA_OPTION_P25_TRUNK_TG_FILTER));
    grant.group_id = 42;
    assert(grant_matches_target(&grant));
    grant.group_id = 43;
    assert(!grant_matches_target(&grant));

    group_list_enabled = true;
    assert(grant_matches_target(&grant));
    grant.group_id = 42;
    assert(!grant_matches_target(&grant));
    grant.group_id = 44;
    assert(!grant_matches_target(&grant));

    p25_trunk_filter_change(-1, 0);
    assert(!extra_option(EXTRA_OPTION_P25_TRUNK_TG_FILTER));
    assert(extra_option(EXTRA_OPTION_P25_TRUNK_FOLLOW));
    assert(grant_matches_target(&grant));
    grant.group_id = UINT16_MAX;
    assert(grant_matches_target(&grant));
    grant.group_id = 0;
    assert(!grant_matches_target(&grant));

    grant.group_id = 43;
    assert(p25_lockouts_add(43, false));
    assert(!grant_matches_target(&grant));
    grant.group_id = 42;
    assert(p25_lockouts_add(42, true));
    assert(!grant_matches_target(&grant));
    p25_lockouts_load();
    assert(!grant_matches_target(&grant));
    grant.group_id = 43;
    assert(grant_matches_target(&grant));

    p25_trunk_filter_change(1, 0);
    assert(grant_matches_target(&grant));
    grant.group_id = 42;
    assert(!grant_matches_target(&grant));
    group_list_enabled = false;
    assert(grant_matches_target(&grant) == false);
    assert(p25_lockouts_remove(true, 0));
    assert(grant_matches_target(&grant));
    puts("P25 trunk talkgroup and lockout integration passed");
    return 0;
}

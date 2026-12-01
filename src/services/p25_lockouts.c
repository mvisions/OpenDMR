#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "custom_data.h"
#include "debug_log.h"
#include "p25_lockouts.h"

typedef struct {
    uint32_t count;
    uint16_t tgid[P25_LOCKOUT_MAX];
} lockout_list_t;

static lockout_list_t temporary;
static lockout_list_t saved;
static bool saved_valid;

static bool contains(const lockout_list_t *list, uint16_t tgid)
{
    for (uint32_t i = 0; i < list->count; i++) {
        if (list->tgid[i] == tgid) {
            return true;
        }
    }
    return false;
}

void p25_lockouts_load(void)
{
    uint32_t length = 0;
    uint32_t address = custom_data_find(CUSTOM_DATA_TYPE_P25_LOCKOUTS, &length);

    memset(&temporary, 0, sizeof(temporary));
    memset(&saved, 0, sizeof(saved));
    saved_valid = true;
    if (address && ((length != sizeof(saved)) ||
                    !custom_data_read(CUSTOM_DATA_TYPE_P25_LOCKOUTS, (uint8_t *)&saved, sizeof(saved)) ||
                    (saved.count > P25_LOCKOUT_MAX))) {
        memset(&saved, 0, sizeof(saved));
        saved_valid = false;
        debug_log("P25 lockouts: invalid or unreadable saved list");
    }
}

bool p25_lockouts_has(uint16_t tgid)
{
    bool result;

    taskENTER_CRITICAL();
    result = tgid && (contains(&temporary, tgid) || contains(&saved, tgid));
    taskEXIT_CRITICAL();
    return result;
}

bool p25_lockouts_add(uint16_t tgid, bool permanent)
{
    lockout_list_t next;
    lockout_list_t *list = permanent ? &saved : &temporary;

    if (!tgid || (permanent && !saved_valid)) {
        return false;
    }
    taskENTER_CRITICAL();
    next = *list;
    taskEXIT_CRITICAL();
    if (!permanent && contains(&saved, tgid)) {
        lockout_list_t saved_next = saved;
        if (!contains(&next, tgid)) {
            if (next.count >= P25_LOCKOUT_MAX) {
                return false;
            }
            next.tgid[next.count++] = tgid;
        }
        for (uint32_t i = 0; i < saved_next.count; i++) {
            if (saved_next.tgid[i] == tgid) {
                for (uint32_t j = i + 1; j < saved_next.count; j++) {
                    saved_next.tgid[j - 1] = saved_next.tgid[j];
                }
                saved_next.tgid[--saved_next.count] = 0;
                break;
            }
        }
        if (!custom_data_write(CUSTOM_DATA_TYPE_P25_LOCKOUTS, (const uint8_t *)&saved_next, sizeof(saved_next))) {
            return false;
        }
        taskENTER_CRITICAL();
        saved = saved_next;
        temporary = next;
        taskEXIT_CRITICAL();
        return true;
    }
    if (contains(&next, tgid)) {
        return true;
    }
    if (next.count >= P25_LOCKOUT_MAX) {
        return false;
    }
    next.tgid[next.count++] = tgid;
    if (permanent && !custom_data_write(CUSTOM_DATA_TYPE_P25_LOCKOUTS, (const uint8_t *)&next, sizeof(next))) {
        return false;
    }
    taskENTER_CRITICAL();
    *list = next;
    if (permanent) {
        for (uint32_t i = 0; i < temporary.count; i++) {
            if (temporary.tgid[i] == tgid) {
                for (uint32_t j = i + 1; j < temporary.count; j++) {
                    temporary.tgid[j - 1] = temporary.tgid[j];
                }
                temporary.tgid[--temporary.count] = 0;
                break;
            }
        }
    }
    taskEXIT_CRITICAL();
    return true;
}

int p25_lockouts_count(bool permanent)
{
    return (int)(permanent ? saved.count : temporary.count);
}

uint16_t p25_lockouts_get(bool permanent, int index)
{
    lockout_list_t *list = permanent ? &saved : &temporary;

    return (index >= 0 && (uint32_t)index < list->count) ? list->tgid[index] : 0;
}

bool p25_lockouts_remove(bool permanent, int index)
{
    lockout_list_t next;
    lockout_list_t *list = permanent ? &saved : &temporary;

    taskENTER_CRITICAL();
    next = *list;
    taskEXIT_CRITICAL();
    if ((index < 0) || ((uint32_t)index >= next.count) || (permanent && !saved_valid)) {
        return false;
    }
    for (uint32_t i = (uint32_t)index + 1; i < next.count; i++) {
        next.tgid[i - 1] = next.tgid[i];
    }
    next.tgid[--next.count] = 0;
    if (permanent && !custom_data_write(CUSTOM_DATA_TYPE_P25_LOCKOUTS, (const uint8_t *)&next, sizeof(next))) {
        return false;
    }
    taskENTER_CRITICAL();
    *list = next;
    taskEXIT_CRITICAL();
    return true;
}

bool p25_lockouts_clear(void)
{
    lockout_list_t empty = {0};

    if (!saved_valid || (saved.count &&
        !custom_data_write(CUSTOM_DATA_TYPE_P25_LOCKOUTS, (const uint8_t *)&empty, sizeof(empty)))) {
        return false;
    }
    taskENTER_CRITICAL();
    temporary = empty;
    saved = empty;
    taskEXIT_CRITICAL();
    return true;
}

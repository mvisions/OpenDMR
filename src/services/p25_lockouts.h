#ifndef P25_LOCKOUTS_H
#define P25_LOCKOUTS_H

#include <stdbool.h>
#include <stdint.h>

#define P25_LOCKOUT_MAX 32

void p25_lockouts_load(void);
bool p25_lockouts_has(uint16_t tgid);
bool p25_lockouts_add(uint16_t tgid, bool permanent);
int p25_lockouts_count(bool permanent);
uint16_t p25_lockouts_get(bool permanent, int index);
bool p25_lockouts_remove(bool permanent, int index);
bool p25_lockouts_clear(void);

#endif

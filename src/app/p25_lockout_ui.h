#ifndef P25_LOCKOUT_UI_H
#define P25_LOCKOUT_UI_H

#include <stdbool.h>
#include "ui.h"

bool p25_lockout_ui_event(const ui_event_t *ev);
bool p25_lockout_ui_pauses_scan(void);

#endif

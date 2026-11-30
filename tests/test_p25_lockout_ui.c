#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "channel_screen.h"
#include "dual_watch.h"
#include "framebuffer.h"
#include "lock_screen.h"
#include "p25_lockout_ui.h"
#include "p25_lockouts.h"
#include "p25_radio.h"
#include "radio.h"
#include "security.h"
#include "sound.h"
#include "theme.h"
#include "vfo_screen.h"
#include "widgets.h"

const ui_screen_t channel_screen = {0};
const ui_screen_t vfo_screen = {0};
const ui_screen_t dual_watch_screen = {0};
const int16_t SOUND_ACK[] = {0};
const int16_t SOUND_ERROR[] = {0};

static const ui_screen_t *screen = &dual_watch_screen;
static bool scanning = true;
static bool following;
static bool current_call = true;
static bool locked;
static bool secured;
static p25_call_t call = {.active = true, .tgid = 267};
static uint16_t added, skipped;
static bool permanent, fail_add;
static int skipped_paths;
static int replayed;
static ui_event_type_t replay_types[4];
static void (*overlay)(void);
static int errors;

const ui_screen_t *ui_top_screen(void) { return screen; }
bool radio_is_scanning(void) { return scanning; }
bool p25_radio_following_call(void) { return following; }
bool p25_radio_call_is_current(void) { return current_call; }
bool lock_screen_is_keypad_locked(void) { return locked; }
bool security_secured(void) { return secured; }
bool p25_radio_call(p25_call_t *out) { *out = call; return call.active; }
void p25_radio_skip_tgid(uint16_t tgid) { skipped = tgid; }
bool p25_lockouts_add(uint16_t tgid, bool saved)
{
    if (fail_add) {
        return false;
    }
    added = tgid;
    permanent = saved;
    return true;
}
void channel_screen_skip_current(void) { skipped_paths++; }
void vfo_screen_skip_current(void) { skipped_paths++; }
void dual_watch_skip_p25(void) { skipped_paths++; }
void ui_set_overlay(void (*draw)(void)) { overlay = draw; }
void ui_redraw(void) {}
void ui_handle_current(const ui_event_t *ev) { replay_types[replayed++] = ev->type; }
void sound_play(const int16_t *melody) { (void)melody; }
bool ui_notify(text_id_t a, text_id_t b, ui_notice_kind_t kind, uint32_t ms)
{
    (void)a; (void)b; (void)kind; (void)ms;
    errors++;
    return true;
}
void fb_clear(uint16_t colour) { (void)colour; }
uint16_t theme_colour(theme_colour_t colour) { return (uint16_t)colour; }
const char *text(text_id_t id)
{
    if (id == TEXT_LOCKOUT_TEMP) return "Temp";
    if (id == TEXT_LOCKOUT_SAVED) return "Permanent";
    return "Label";
}
void list_view_draw_title(const char *title, const char *position)
{
    (void)title;
    assert(strcmp(position, "TG 267") == 0);
}
void list_view_draw_row(int32_t row, const list_view_row_t *data)
{
    assert(row == 0 || row == 1);
    assert(strcmp(data->name, row == 0 ? "Temp" : "Permanent") == 0);
    assert(data->selected == (row == 1));
}
void bottom_bar_draw_soft_keys(const char *left, const char *right) { (void)left; (void)right; }

static bool key(ui_event_type_t type, uint8_t which)
{
    ui_event_t event = {.type = type, .key = which};
    return p25_lockout_ui_event(&event);
}

int main(void)
{
    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_STAR));
    assert(p25_lockout_ui_pauses_scan());
    assert(key(UI_EVENT_KEY_LONG, UI_KEY_STAR));
    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_HASH));
    assert(overlay);
    call.tgid = 527;
    assert(key(UI_EVENT_KEY_RELEASE, UI_KEY_STAR));
    assert(key(UI_EVENT_KEY_RELEASE, UI_KEY_HASH));
    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_DOWN));
    overlay();
    fail_add = true;
    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_GREEN));
    assert(errors == 1 && overlay && !added);
    fail_add = false;
    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_GREEN));
    assert(added == 267 && permanent && skipped == 267 && skipped_paths == 3);
    assert(!overlay && !p25_lockout_ui_pauses_scan());
    assert(key(UI_EVENT_KEY_RELEASE, UI_KEY_GREEN));

    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_STAR));
    assert(key(UI_EVENT_KEY_LONG, UI_KEY_STAR));
    assert(!key(UI_EVENT_KEY_RELEASE, UI_KEY_STAR));
    assert(replayed == 2 && replay_types[0] == UI_EVENT_KEY_PRESS && replay_types[1] == UI_EVENT_KEY_LONG);

    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_STAR));
    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_HASH));
    assert(key(UI_EVENT_KEY_RELEASE, UI_KEY_STAR));
    assert(key(UI_EVENT_KEY_RELEASE, UI_KEY_HASH));
    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_RED));
    assert(!overlay && added == 267);
    assert(key(UI_EVENT_KEY_RELEASE, UI_KEY_RED));

    scanning = false;
    following = true;
    current_call = false;
    assert(!key(UI_EVENT_KEY_PRESS, UI_KEY_STAR));
    current_call = true;
    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_STAR));
    assert(key(UI_EVENT_KEY_PRESS, UI_KEY_HASH));
    assert(key(UI_EVENT_KEY_RELEASE, UI_KEY_STAR));
    assert(key(UI_EVENT_KEY_RELEASE, UI_KEY_HASH));
    locked = true;
    ui_event_t timer = {.type = UI_EVENT_TIMER};
    assert(!p25_lockout_ui_event(&timer));
    assert(!overlay && !p25_lockout_ui_pauses_scan());
    puts("P25 lockout UI tests passed");
    return 0;
}

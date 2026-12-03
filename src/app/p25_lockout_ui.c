#include <stdio.h>

#include "channel_screen.h"
#include "framebuffer.h"
#include "lock_screen.h"
#include "p25_lockout_ui.h"
#include "p25_lockouts.h"
#include "p25_radio.h"
#include "radio.h"
#include "security.h"
#include "sound.h"
#include "text.h"
#include "theme.h"
#include "vfo_screen.h"
#include "widgets.h"

static bool pending_star;
static bool star_long;
static bool choosing;
static bool swallow_star;
static bool swallow_hash;
static int swallow_key = -1;
static uint16_t selected_tgid;
static int choice;
static ui_event_t star_press;

bool p25_lockout_ui_pauses_scan(void)
{
    return pending_star || choosing;
}

static void draw(void)
{
    char group[16];
    list_view_row_t row = {.icon = ICONS_COUNT};

    fb_clear(theme_colour(THEME_COLOUR_BACKGROUND));
    snprintf(group, sizeof(group), "TG %u", (unsigned)selected_tgid);
    list_view_draw_title(text(TEXT_SCAN_LOCKOUTS), group);
    row.name = text(TEXT_LOCKOUT_TEMP);
    row.selected = (choice == 0);
    list_view_draw_row(0, &row);
    row.name = text(TEXT_LOCKOUT_SAVED);
    row.selected = (choice == 1);
    list_view_draw_row(1, &row);
    bottom_bar_draw_soft_keys(text(TEXT_UI_OK), text(TEXT_UI_CANCEL));
}

static void replay_star(void)
{
    pending_star = false;
    ui_handle_current(&star_press);
    if (star_long) {
        ui_event_t ev = star_press;
        ev.type = UI_EVENT_KEY_LONG;
        ev.long_press = true;
        ui_handle_current(&ev);
    }
}

static bool home_screen(void)
{
    const ui_screen_t *top = ui_top_screen();
    return (top == &channel_screen) || (top == &vfo_screen);
}

bool p25_lockout_ui_event(const ui_event_t *ev)
{
    bool key = ev->type <= UI_EVENT_KEY_RELEASE;

    if ((pending_star || choosing) &&
        (security_secured() || lock_screen_is_keypad_locked() || !home_screen())) {
        swallow_star |= pending_star;
        pending_star = false;
                    choosing = false;
        ui_set_overlay(NULL);
    }
    if (key && ev->key == swallow_key) {
        if (ev->type == UI_EVENT_KEY_RELEASE) {
            swallow_key = -1;
        }
        return true;
    }
    if (key && ((ev->key == UI_KEY_STAR && swallow_star) || (ev->key == UI_KEY_HASH && swallow_hash))) {
        if (ev->type == UI_EVENT_KEY_RELEASE) {
            if (ev->key == UI_KEY_STAR) {
                swallow_star = false;
            } else {
                swallow_hash = false;
            }
        }
        return true;
    }
    if (choosing) {
        if (key && ev->type == UI_EVENT_KEY_PRESS) {
            if (ev->key == UI_KEY_UP || ev->key == UI_KEY_DOWN) {
                choice = 1 - choice;
                ui_redraw();
            } else if (ev->key == UI_KEY_RED) {
                choosing = false;
                swallow_key = UI_KEY_RED;
                ui_set_overlay(NULL);
            } else if (ev->key == UI_KEY_GREEN) {
                if (!p25_lockouts_add(selected_tgid, choice != 0)) {
                    ui_notify(TEXT_ERROR, TEXT_SCAN_LOCKOUTS, UI_NOTICE_ERROR, 2000);
                    sound_play(SOUND_ERROR);
                } else {
                    p25_radio_skip_tgid(selected_tgid);
                    if (!p25_radio_following_call()) {
                        channel_screen_skip_current();
                        vfo_screen_skip_current();
                    }
                                    choosing = false;
                    swallow_key = UI_KEY_GREEN;
                    ui_set_overlay(NULL);
                    sound_play(SOUND_ACK);
                }
            } else if (ev->key == UI_KEY_PTT) {
                choosing = false;
                ui_set_overlay(NULL);
                return false;
            }
        }
        return key || ev->type == UI_EVENT_ROTARY;
    }
    if (pending_star && key) {
        if (ev->key == UI_KEY_STAR) {
            if (ev->type == UI_EVENT_KEY_LONG) {
                star_long = true;
                return true;
            }
            if (ev->type == UI_EVENT_KEY_REPEAT) {
                return true;
            }
            if (ev->type == UI_EVENT_KEY_RELEASE) {
                replay_star();
                return false;
            }
        } else if (ev->key == UI_KEY_HASH && ev->type == UI_EVENT_KEY_PRESS) {
            pending_star = false;
            choosing = true;
            swallow_star = swallow_hash = true;
            choice = 0;
            ui_set_overlay(draw);
            return true;
        } else if (ev->type == UI_EVENT_KEY_PRESS) {
            replay_star();
        }
    }
    if (key && ev->key == UI_KEY_STAR && ev->type == UI_EVENT_KEY_PRESS && !ev->modifiers &&
        home_screen() && !security_secured() && !lock_screen_is_keypad_locked() &&
        (radio_is_scanning() || p25_radio_following_call())) {
        p25_call_t call;
        if (p25_radio_call_is_current() && p25_radio_call(&call) && call.active && call.tgid &&
            call.lco != P25_LCO_UNIT) {
            selected_tgid = call.tgid;
            pending_star = true;
            star_long = false;
            star_press = *ev;
            return true;
        }
    }
    return false;
}

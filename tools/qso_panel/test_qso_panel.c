#include <assert.h>
#include <stdio.h>
#include "../../src/app/qso_panel.c"

const font_t font_roboto17 = {.line_height = 17, .ascent = 14};
const font_t font_roboto17_bold = {.line_height = 17, .ascent = 14};
const font_t font_roboto20 = {.line_height = 20, .ascent = 16};
const font_t font_roboto22 = {.line_height = 22, .ascent = 18};
const font_t font_roboto24_bold = {.line_height = 24, .ascent = 19};
const font_t font_roboto32_bold = {.line_height = 32, .ascent = 25};
const font_t font_roboto44_bold = {.line_height = 44, .ascent = 35};

static bool caller_known;
static const char *group_name_fixture;
static const char *unknown_text = "Unknown";
static char main_line[128], detail_line[128], header_id[24];

int last_heard_count(void) { return caller_known ? 1 : 0; }
bool last_heard_get(int position, last_heard_entry_t *entry)
{
    (void)position;
    memset(entry, 0, sizeof(*entry));
    entry->id = 123;
    snprintf(entry->text, sizeof(entry->text), "CALLER John");
    return true;
}
bool dmr_ids_talker_alias_first(void) { return false; }
bool dmr_ids_info(uint32_t id, dmr_ids_info_t *value) { (void)id; (void)value; return false; }
bool dmr_ids_country(uint32_t id, char *out, size_t size) { (void)id; if (size) out[0] = '\0'; return false; }
bool extra_option(uint32_t bit) { (void)bit; return false; }
uint32_t codeplug_get_dmr_id(void) { return 1; }
int codeplug_contact_find(uint32_t id, int type, int timeslot)
{
    (void)id; (void)type; (void)timeslot;
    return group_name_fixture && group_name_fixture[0] ? 1 : 0;
}
bool codeplug_get_contact(int index, codeplug_contact_t *contact)
{
    (void)index;
    snprintf(contact->name, sizeof(contact->name), "%s", group_name_fixture);
    return true;
}
void codeplug_text_name(const char *name, int length, char *out, size_t size)
{
    snprintf(out, size, "%.*s", length, name);
}
int frame_signal_dbm(void) { return -80; }
uint32_t frame_call_seconds(void) { return 0; }
const freq_style_t FREQ_STYLE_DUAL_WATCH = {.large = &font_roboto17};
bool fb_strip_hits(int32_t y0, int32_t y1) { (void)y0; (void)y1; return true; }
bool radio_get_channel(codeplug_channel_t *ch) { (void)ch; return false; }
bool vfo_screen_is_home(void) { return false; }
void separator_draw(int32_t x, int32_t y, int32_t w) { (void)x; (void)y; (void)w; }
int32_t freq_text_draw(int32_t x, int32_t y, const char *s, const freq_style_t *style, theme_colour_t colour)
{
    (void)y; (void)s; (void)style; (void)colour;
    return x;
}
void card_draw(int32_t y0, int32_t y1, int32_t radius, bool edge, uint16_t colour)
{
    (void)y0; (void)y1; (void)radius; (void)edge; (void)colour;
}
void header_line_draw(int32_t y, const char *left, const char *right)
{
    (void)y; (void)left;
    snprintf(header_id, sizeof(header_id), "%s", right ? right : "");
}
int32_t chip_width(icons_id_t icon, const char *s, const font_t *font)
{
    (void)icon;
    return font_text_width(font, s);
}
int32_t chip_draw_icon(int32_t x, int32_t y, icons_id_t icon, const char *s, const font_t *font,
                       theme_colour_t colour, bool strong)
{
    (void)y; (void)colour; (void)strong;
    return x + chip_width(icon, s, font);
}
const char *text(text_id_t id) { return id == TEXT_UI_UNKNOWN_CALLER ? unknown_text : "TG"; }
bool font_has_text(const font_t *font, const char *s) { (void)font; (void)s; return true; }
int32_t font_text_width(const font_t *font, const char *s) { return (int32_t)strlen(s) * font->line_height / 2; }
void bars_draw_status(const bars_status_t *value) { (void)value; }
void bars_draw_mode(const bars_mode_t *value) { (void)value; }
void s_meter_set_signal(s_meter_data_t *value, int dbm) { (void)value; (void)dbm; }
int8_t s_meter_bars(const s_meter_data_t *value) { (void)value; return 3; }
void s_meter_draw(int32_t y, const s_meter_data_t *value) { (void)y; (void)value; }
int32_t icons_draw(int32_t x, int32_t y, icons_id_t icon, theme_colour_t colour)
{
    (void)x; (void)y; (void)icon; (void)colour;
    return 16;
}
void draw_hline(int32_t x, int32_t y, int32_t width, theme_colour_t colour)
{
    (void)x; (void)y; (void)width; (void)colour;
}
static void capture_text(int32_t y, const char *s)
{
    if (y >= CALLSIGN_Y && y < DETAIL_Y[DETAIL_NAME]) {
        snprintf(main_line, sizeof(main_line), "%s", s);
    } else if (y == DETAIL_Y[DETAIL_NAME]) {
        snprintf(detail_line, sizeof(detail_line), "%s", s);
    }
}
void draw_text(int32_t x, int32_t y, const char *s, const font_t *font, font_align_t align, theme_colour_t colour)
{
    (void)x; (void)font; (void)align; (void)colour;
    capture_text(y, s);
}
void draw_text_fitted(int32_t x, int32_t y, const char *s, const font_t *font, int32_t width, theme_colour_t colour)
{
    (void)x; (void)font; (void)width; (void)colour;
    capture_text(y, s);
}
void position_format(char *out, size_t size, int32_t lat, int32_t lon)
{
    (void)lat; (void)lon;
    if (size) out[0] = '\0';
}
void position_format_short(char *out, size_t size, int32_t lat, int32_t lon)
{
    position_format(out, size, lat, lon);
}

static void check(const char *mode, uint32_t source, uint32_t destination, const char *main, const char *detail,
                  const char *id)
{
    dmr_call_t call = {.source = source, .tg_or_pc = destination};
    main_line[0] = detail_line[0] = '\0';
    draw(&call, mode, NULL, NULL, "CHANNEL", "5W", NULL);
    assert(strcmp(main_line, main) == 0);
    assert(strcmp(detail_line, detail) == 0);
    assert(strcmp(header_id, id) == 0);
}

int main(void)
{
    group_name_fixture = "DPS 6-OSB";
    check("P25", 0, 538, "DPS 6-OSB", "Unknown", "");
    check("P25", ALL_CALL, 538, "DPS 6-OSB", "Unknown", "");
    unknown_text = "Desconocido";
    check("P25", 123, 538, "DPS 6-OSB", "Desconocido", "123");
    group_name_fixture = NULL;
    check("P25", 123, 538, "TG 538", "Desconocido", "123");
    caller_known = true;
    group_name_fixture = "DPS 6-OSB";
    check("P25", 123, 538, "DPS 6-OSB", "CALLER", "123");
    check("DMR", 123, 538, "CALLER", "John", "123");
    check("P25", 123, (LAST_HEARD_PC_FLAG << 24) | 456, "CALLER", "John", "123");
    puts("P25 caller layout tests passed");
    return 0;
}

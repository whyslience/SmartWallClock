/*
 * ui.c - Smart Wall Clock Main UI
 * Layout: 800x480, Dark Theme
 * Architecture: Self-contained, uses lv_timer to update periodically.
 * All data is set via ui_set_xxx() functions from other tasks/components.
 */

#include "ui.h"
#include "lvgl.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"

// ---- Roboto fonts with Vietnamese support (uncompressed, LVGL 8.4 compatible) ----
LV_FONT_DECLARE(font_roboto_16);
LV_FONT_DECLARE(font_roboto_28);
LV_FONT_DECLARE(font_roboto_36);
LV_FONT_DECLARE(font_roboto_bold_48);
LV_FONT_DECLARE(font_roboto_bold_62);
LV_FONT_DECLARE(font_weather_48);
LV_FONT_DECLARE(font_clock_58);
LV_FONT_DECLARE(font_temp_62);
#define FONT_SMALL   (&font_roboto_16)
#define FONT_MEDIUM  (&font_roboto_28)
#define FONT_LARGE   (&font_roboto_bold_48)
#define FONT_WEATHER (&font_weather_48)
#define FONT_CLOCK   (&font_clock_58)
#define FONT_TEMP    (&font_temp_62)
#define FONT_DAY     (&font_roboto_bold_62)
#define FONT_DATE    (&font_roboto_36)


static const char *TAG = "UI";

// --- Internal state data (written from other tasks, read by lv_timer) ---
static char g_time_str[16]   = "00:00:00";
static char g_day_str[32]    = "---";
static char g_date_str[64]   = "--/--/----";
static char g_wifi_str[80]   = "Đang kết nối...";
static bool g_wifi_connected = false;
static int  g_sync_status    = 0;   // 0=syncing, 1=synced, 2=failed
static int  g_blink_counter  = 0;
static char g_weather_str[32]  = "-- °C";
static char g_weather_icon[8]  = "\xEF\x83\x82";
static char g_weather_detail[96] = "---\nHà Nội";
static char g_lunar_year_str[64] = "---";
static char g_lunar_date_str[32] = "-- / --";
static char g_lunar_detail_str[64] = "---";

// --- LVGL object handles ---
static lv_obj_t *label_time;
static lv_obj_t *label_day;
static lv_obj_t *label_date;
static lv_obj_t *label_wifi_icon;
static lv_obj_t *label_wifi;
static lv_obj_t *label_weather_icon;
static lv_obj_t *label_weather_temp;
static lv_obj_t *label_weather_detail;
static lv_obj_t *label_lunar_year;
static lv_obj_t *label_lunar_date;
static lv_obj_t *label_lunar_detail;

// --- Forward declarations ---
static void ui_build_layout(void);
static void ui_refresh_timer_cb(lv_timer_t *timer);


// ============================================================
// PUBLIC API - Thread-safe setters (called from other tasks)
// ============================================================

void ui_set_time(const char *time_str) {
    if (time_str) strncpy(g_time_str, time_str, sizeof(g_time_str) - 1);
}

void ui_set_date(const char *day_str, const char *date_str) {
    if (day_str)  strncpy(g_day_str,  day_str,  sizeof(g_day_str) - 1);
    if (date_str) strncpy(g_date_str, date_str, sizeof(g_date_str) - 1);
}

void ui_set_wifi_status(const char *status_str) {
    if (status_str) strncpy(g_wifi_str, status_str, sizeof(g_wifi_str) - 1);
}

void ui_set_wifi_connected(bool connected) {
    g_wifi_connected = connected;
}

void ui_set_sync_status(int status) {
    g_sync_status = status;
}

void ui_set_weather(const char *temp_str) {
    if (temp_str) strncpy(g_weather_str, temp_str, sizeof(g_weather_str) - 1);
}

void ui_set_weather_icon(const char *icon_str) {
    if (icon_str) strncpy(g_weather_icon, icon_str, sizeof(g_weather_icon) - 1);
}

void ui_set_weather_detail(const char *detail_str) {
    if (detail_str) strncpy(g_weather_detail, detail_str, sizeof(g_weather_detail) - 1);
}

void ui_set_lunar(const char *year_str, const char *date_str, const char *detail_str) {
    if (year_str)   strncpy(g_lunar_year_str, year_str, sizeof(g_lunar_year_str) - 1);
    if (date_str)   strncpy(g_lunar_date_str, date_str, sizeof(g_lunar_date_str) - 1);
    if (detail_str) strncpy(g_lunar_detail_str, detail_str, sizeof(g_lunar_detail_str) - 1);
}


// ============================================================
// INIT - Called once from app_main after LVGL is initialized
// ============================================================

void ui_init(void) {
    ESP_LOGI(TAG, "Building UI layout...");

    if (lvgl_port_lock(0)) {
        ui_build_layout();
        // Create a 1-second recurring timer to refresh text labels from global state
        lv_timer_create(ui_refresh_timer_cb, 1000, NULL);
        lvgl_port_unlock();
    }

    ESP_LOGI(TAG, "UI initialized.");
}


// ============================================================
// TIMER CALLBACK - Runs inside LVGL task, safe to call lv_xxx
// ============================================================

// Macro to update text only if changed, avoiding unnecessary screen redraws
#define UPDATE_TEXT_IF_CHANGED(lbl, new_text) do { \
    if (lbl && strcmp(lv_label_get_text(lbl), new_text) != 0) { \
        lv_label_set_text(lbl, new_text); \
    } \
} while(0)

static void ui_refresh_timer_cb(lv_timer_t *timer) {
    (void)timer;
    UPDATE_TEXT_IF_CHANGED(label_time,         g_time_str);
    UPDATE_TEXT_IF_CHANGED(label_day,          g_day_str);
    UPDATE_TEXT_IF_CHANGED(label_date,         g_date_str);
    UPDATE_TEXT_IF_CHANGED(label_wifi,         g_wifi_str);

    // WiFi + Sync icon logic
    if (label_wifi_icon) {
        g_blink_counter++;
        const char *new_icon = LV_SYMBOL_WIFI;
        uint32_t new_color = 0xFFFFFF;

        if (!g_wifi_connected) {
            // WiFi disconnected: red icon + "!"
            new_color = 0xFF5252;
            new_icon = LV_SYMBOL_WIFI " !";
        } else if (g_sync_status == 0) {
            // Syncing: yellow blinking
            new_color = (g_blink_counter % 2 == 0) ? 0xFFD700 : 0x555500;
        } else if (g_sync_status == 1) {
            // Synced: green steady
            new_color = 0x4CAF50;
            new_icon = LV_SYMBOL_OK;
        } else {
            // Failed: red
            new_color = 0xFF5252;
            new_icon = LV_SYMBOL_WIFI " !";
        }

        static uint32_t last_color = 0;
        if (new_color != last_color) {
            lv_obj_set_style_text_color(label_wifi_icon, lv_color_hex(new_color), LV_PART_MAIN);
            last_color = new_color;
        }

        if (strcmp(lv_label_get_text(label_wifi_icon), new_icon) != 0) {
            lv_label_set_text(label_wifi_icon, new_icon);
            // Re-align wifi text after icon change
            if (label_wifi) {
                lv_obj_align_to(label_wifi, label_wifi_icon, LV_ALIGN_OUT_RIGHT_MID, 8, 0);
            }
        }
    }

    UPDATE_TEXT_IF_CHANGED(label_weather_icon,   g_weather_icon);
    UPDATE_TEXT_IF_CHANGED(label_weather_temp,   g_weather_str);
    UPDATE_TEXT_IF_CHANGED(label_weather_detail, g_weather_detail);
    UPDATE_TEXT_IF_CHANGED(label_lunar_year,     g_lunar_year_str);
    UPDATE_TEXT_IF_CHANGED(label_lunar_date,     g_lunar_date_str);
    UPDATE_TEXT_IF_CHANGED(label_lunar_detail,   g_lunar_detail_str);
}


// ============================================================
// LAYOUT BUILDER
// ============================================================

static void ui_build_layout(void) {
    lv_obj_t *scr = lv_scr_act();
    
    // --- Screen background: solid dark (no gradient to avoid color confusion) ---
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0A0A0A), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_NONE, LV_PART_MAIN);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ---- A. TOP STATUS BAR (800 x 40) ----
    lv_obj_t *status_bar = lv_obj_create(scr);
    lv_obj_set_size(status_bar, 800, 40);
    lv_obj_align(status_bar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(status_bar, lv_color_hex(0x0D0D1A), LV_PART_MAIN);
    lv_obj_set_style_border_width(status_bar, 0, LV_PART_MAIN);
    lv_obj_set_style_border_side(status_bar, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(status_bar, lv_color_hex(0x333355), LV_PART_MAIN);
    lv_obj_set_style_border_width(status_bar, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(status_bar, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(status_bar, 0, LV_PART_MAIN);
    lv_obj_clear_flag(status_bar, LV_OBJ_FLAG_SCROLLABLE);

    // WiFi icon (uses built-in Montserrat which has symbol glyphs)
    label_wifi_icon = lv_label_create(status_bar);
    lv_label_set_text(label_wifi_icon, LV_SYMBOL_WIFI " !");
    lv_obj_set_style_text_color(label_wifi_icon, lv_color_hex(0xFF5252), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_wifi_icon, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(label_wifi_icon, LV_ALIGN_LEFT_MID, 8, 0);

    // WiFi status text (next to icon)
    label_wifi = lv_label_create(status_bar);
    lv_label_set_text(label_wifi, g_wifi_str);
    lv_obj_set_style_text_color(label_wifi, lv_color_hex(0xAAAAAA), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_wifi, FONT_SMALL, LV_PART_MAIN);
    lv_obj_align_to(label_wifi, label_wifi_icon, LV_ALIGN_OUT_RIGHT_MID, 8, 0);

    // ---- B. LEFT PANEL (480 x 440) ----
    lv_obj_t *left_panel = lv_obj_create(scr);
    lv_obj_set_size(left_panel, 480, 440);
    lv_obj_align(left_panel, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_bg_opa(left_panel, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(left_panel, 0, LV_PART_MAIN);
    lv_obj_set_style_outline_width(left_panel, 0, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(left_panel, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(left_panel, 0, LV_PART_MAIN);
    lv_obj_clear_flag(left_panel, LV_OBJ_FLAG_SCROLLABLE);

    // Clock (big) - 62px clock font, aligned with weather box center
    label_time = lv_label_create(left_panel);
    lv_label_set_text(label_time, g_time_str);
    lv_obj_set_style_text_color(label_time, lv_color_hex(0x00E5FF), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_time, FONT_CLOCK, LV_PART_MAIN);
    lv_obj_set_style_text_align(label_time, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(label_time, LV_ALIGN_TOP_MID, -20, 80);

    // Day name (e.g. "Thứ Hai") - aligned with lunar box center
    label_day = lv_label_create(left_panel);
    lv_label_set_text(label_day, g_day_str);
    lv_obj_set_style_text_color(label_day, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_day, FONT_DAY, LV_PART_MAIN);
    lv_obj_set_style_text_align(label_day, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(label_day, LV_ALIGN_TOP_MID, -20, 275);

    // Date (e.g. "23 Tháng 02, 2026") - below day
    label_date = lv_label_create(left_panel);
    lv_label_set_text(label_date, g_date_str);
    lv_obj_set_style_text_color(label_date, lv_color_hex(0xB0B0B0), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_date, FONT_DATE, LV_PART_MAIN);
    lv_obj_set_style_text_align(label_date, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(label_date, LV_ALIGN_TOP_MID, -20, 345);

    // ---- C. RIGHT PANEL (320 x 440) ----
    lv_obj_t *right_panel = lv_obj_create(scr);
    lv_obj_set_size(right_panel, 320, 440);
    lv_obj_align(right_panel, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_bg_opa(right_panel, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(right_panel, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(right_panel, 0, LV_PART_MAIN);
    lv_obj_clear_flag(right_panel, LV_OBJ_FLAG_SCROLLABLE);



    // -- C1. WEATHER BOX (top of right) --
    lv_obj_t *weather_box = lv_obj_create(right_panel);
    lv_obj_set_size(weather_box, 290, 200);
    lv_obj_align(weather_box, LV_ALIGN_TOP_MID, 0, 10);
    lv_obj_set_style_bg_color(weather_box, lv_color_hex(0x0D1B2A), LV_PART_MAIN);
    lv_obj_set_style_border_color(weather_box, lv_color_hex(0x1F4E79), LV_PART_MAIN);
    lv_obj_set_style_border_width(weather_box, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(weather_box, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_all(weather_box, 8, LV_PART_MAIN);
    lv_obj_clear_flag(weather_box, LV_OBJ_FLAG_SCROLLABLE);

    // Top-left: weather icon (Font Awesome)
    label_weather_icon = lv_label_create(weather_box);
    lv_label_set_text(label_weather_icon, g_weather_icon);
    lv_obj_set_style_text_color(label_weather_icon, lv_color_hex(0x55BBFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_weather_icon, FONT_WEATHER, LV_PART_MAIN);
    lv_obj_align(label_weather_icon, LV_ALIGN_TOP_LEFT, 5, 2);

    // Top-right: description + city (next to icon)
    label_weather_detail = lv_label_create(weather_box);
    lv_label_set_text(label_weather_detail, g_weather_detail);
    lv_obj_set_style_text_color(label_weather_detail, lv_color_hex(0x88AACC), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_weather_detail, FONT_SMALL, LV_PART_MAIN);
    lv_obj_set_width(label_weather_detail, 200);
    lv_obj_align(label_weather_detail, LV_ALIGN_TOP_RIGHT, 0, 5);

    // Center: temperature large (FONT_TEMP has °C glyphs)
    label_weather_temp = lv_label_create(weather_box);
    lv_label_set_text(label_weather_temp, g_weather_str);
    lv_obj_set_style_text_color(label_weather_temp, lv_color_hex(0xFF6B35), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_weather_temp, FONT_TEMP, LV_PART_MAIN);
    lv_obj_set_style_text_align(label_weather_temp, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_width(label_weather_temp, 270);
    lv_obj_align(label_weather_temp, LV_ALIGN_CENTER, 0, 15);

    // -- C2. LUNAR BOX (bottom of right) --
    lv_obj_t *lunar_box = lv_obj_create(right_panel);
    lv_obj_set_size(lunar_box, 290, 200);
    lv_obj_align(lunar_box, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_bg_color(lunar_box, lv_color_hex(0x1A1400), LV_PART_MAIN);
    lv_obj_set_style_border_width(lunar_box, 0, LV_PART_MAIN); // User request: No border line
    lv_obj_set_style_radius(lunar_box, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_all(lunar_box, 8, LV_PART_MAIN);
    lv_obj_clear_flag(lunar_box, LV_OBJ_FLAG_SCROLLABLE);

    // Top: Year (e.g. Bính Ngọ  •  2026)
    label_lunar_year = lv_label_create(lunar_box);
    lv_label_set_text(label_lunar_year, g_lunar_year_str);
    lv_obj_set_style_text_color(label_lunar_year, lv_color_hex(0xAA8800), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_lunar_year, FONT_MEDIUM, LV_PART_MAIN);
    lv_obj_set_style_text_align(label_lunar_year, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_width(label_lunar_year, 270);
    lv_obj_align(label_lunar_year, LV_ALIGN_TOP_MID, 0, 10);

    // Center: Date (e.g. 07 / 01)
    label_lunar_date = lv_label_create(lunar_box);
    lv_label_set_text(label_lunar_date, g_lunar_date_str);
    lv_obj_set_style_text_align(label_lunar_date, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(label_lunar_date, lv_color_hex(0xFFD700), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_lunar_date, FONT_LARGE, LV_PART_MAIN);
    lv_obj_set_width(label_lunar_date, 270);
    lv_obj_align(label_lunar_date, LV_ALIGN_CENTER, 0, 5);

    // Bottom left: Day & Month details
    label_lunar_detail = lv_label_create(lunar_box);
    lv_label_set_text(label_lunar_detail, g_lunar_detail_str);
    lv_obj_set_style_text_color(label_lunar_detail, lv_color_hex(0xDDDDDD), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_lunar_detail, FONT_SMALL, LV_PART_MAIN);
    lv_obj_set_style_text_align(label_lunar_detail, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN);
    lv_obj_align(label_lunar_detail, LV_ALIGN_BOTTOM_LEFT, 20, -10);
}

#ifndef UI_H
#define UI_H

#include <string.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize and build the LVGL UI. Call ONCE after lvgl_port_init().
void ui_init(void);

// Thread-safe setters - can be called from any FreeRTOS task.
// Data is buffered internally and applied on the next lv_timer tick.
void ui_set_time(const char *time_str);
void ui_set_date(const char *day_str, const char *date_str);
void ui_set_wifi_status(const char *status_str);
void ui_set_wifi_connected(bool connected);
void ui_set_sync_status(int status); // 0=syncing, 1=synced, 2=failed
void ui_set_weather(const char *temp_str);
void ui_set_weather_icon(const char *icon_str);
void ui_set_weather_detail(const char *detail_str);
void ui_set_lunar(const char *year_str, const char *date_str, const char *detail_str);

#ifdef __cplusplus
}
#endif

#endif // UI_H

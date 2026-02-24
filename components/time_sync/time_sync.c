/*
 * time_sync.c - WiFi connection and SNTP time synchronization.
 * Updates the UI via ui_set_xxx() thread-safe setters.
 * DOES NOT call lvgl directly; no lvgl dependency needed.
 */

#include "time_sync.h"
#include "ui.h"
#include "lunar.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_sntp.h"
#include <time.h>
#include <sys/time.h>
#include <string.h>
#include <stdio.h>

/* --- WIFI CONFIGURATION --- */
#define WIFI_SSID      "FPTShop"
#define WIFI_PASS      "@abc13579@"
#define MAXIMUM_RETRY  5

static const char *TAG = "TimeSync";

static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static int s_retry_num = 0;
static esp_netif_t *sta_netif = NULL;

// ============================================================
// WiFi event handler
// ============================================================

static void event_handler(void *arg, esp_event_base_t event_base,
                           int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ui_set_wifi_connected(false);
        if (s_retry_num < MAXIMUM_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ui_set_wifi_status("Đang thử lại...");
            ESP_LOGI(TAG, "Retrying WiFi (%d/%d)", s_retry_num, MAXIMUM_RETRY);
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;

        char status[80];
        snprintf(status, sizeof(status), WIFI_SSID " | " IPSTR,
                 IP2STR(&event->ip_info.ip));
        ui_set_wifi_status(status);
        ui_set_wifi_connected(true);

        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        ESP_LOGI(TAG, "Connected: %s", status);
    }
}

// ============================================================
// WiFi init
// ============================================================

static void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    sta_netif = esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t inst_any, inst_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, &inst_any));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, &inst_ip));

    wifi_config_t wifi_config = {};
    strncpy((char *)wifi_config.sta.ssid,     WIFI_SSID, sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char *)wifi_config.sta.password, WIFI_PASS, sizeof(wifi_config.sta.password) - 1);
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

// ============================================================
// SNTP init
// ============================================================

static void initialize_sntp(void)
{
    ESP_LOGI(TAG, "Initializing SNTP from pool.ntp.org");
    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, "vn.pool.ntp.org");       // Vietnam NTP pool (fastest)
    esp_sntp_setservername(1, "asia.pool.ntp.org");     // Asia fallback
    esp_sntp_setservername(2, "time.cloudflare.com");   // Global fallback
    esp_sntp_init();
    setenv("TZ", "ICT-7", 1);
    tzset();
}

static bool wait_for_sntp(void)
{
    int retry = 0;
    const int retry_max = 15;
    while (sntp_get_sync_status() == SNTP_SYNC_STATUS_RESET && ++retry < retry_max) {
        char buf[64];
        snprintf(buf, sizeof(buf), "Đồng bộ giờ... (%d/%d)", retry, retry_max);
        ui_set_wifi_status(buf);
        ESP_LOGI(TAG, "Waiting SNTP... (%d/%d)", retry, retry_max);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    bool ok = (retry < retry_max);
    if (ok) {
        ESP_LOGI(TAG, "Time sync OK!");
    } else {
        ESP_LOGW(TAG, "SNTP timeout.");
    }
    return ok;
}

// ============================================================
// Main time_sync task
// ============================================================

static void time_sync_task(void *pvParameters)
{
    // Step 1: Connect to WiFi
    ui_set_wifi_status("Đang kết nối...");
    wifi_init_sta();

    EventBits_t bits = xEventGroupWaitBits(
        s_wifi_event_group,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
        pdFALSE, pdFALSE,
        pdMS_TO_TICKS(30000)); // wait up to 30s

    if (bits & WIFI_CONNECTED_BIT) {
        // Step 2: Sync time via SNTP
        ui_set_sync_status(0); // syncing
        ui_set_wifi_status("Đang đồng bộ...");
        initialize_sntp();
        bool synced = wait_for_sntp();

        if (synced) {
            ui_set_sync_status(1); // synced OK
            ui_set_wifi_status("Đã đồng bộ");
            ESP_LOGI(TAG, "Time sync complete!");
        } else {
            ui_set_sync_status(2); // failed
            ui_set_wifi_status("Đồng bộ thất bại");
            ESP_LOGW(TAG, "SNTP sync failed.");
        }
    } else {
        ui_set_wifi_status("Kết nối thất bại");
        ui_set_sync_status(2);
        ESP_LOGW(TAG, "WiFi connection failed.");
    }

    // Step 3: Main clock loop (updates every 1 second)
    while (1) {
        time_t now = 0;
        struct tm ti = {0};
        time(&now);
        localtime_r(&now, &ti);

        // Only update if year is plausible (SNTP synced)
        if (ti.tm_year > (2020 - 1900)) {
            char t_str[16], day_str[32], date_str[64];
            char lunar_year[64], lunar_date[32], lunar_detail[64];

            // Vietnamese day names
            static const char *vn_days[] = {
                "Chủ Nhật", "Thứ Hai", "Thứ Ba", "Thứ Tư",
                "Thứ Năm", "Thứ Sáu", "Thứ Bảy"
            };

            // Time: HH:MM:SS
            strftime(t_str,    sizeof(t_str),    "%H:%M:%S",       &ti);
            // Day name in Vietnamese
            snprintf(day_str, sizeof(day_str), "%s", vn_days[ti.tm_wday]);
            // Date: dd Tháng mm, yyyy
            snprintf(date_str, sizeof(date_str), "%02d Tháng %02d, %d",
                     ti.tm_mday, ti.tm_mon + 1, ti.tm_year + 1900);

            // Lunar
            lunar_get_strings(ti.tm_mday, ti.tm_mon + 1, ti.tm_year + 1900,
                              lunar_year, sizeof(lunar_year),
                              lunar_date, sizeof(lunar_date),
                              lunar_detail, sizeof(lunar_detail));

            ui_set_time(t_str);
            ui_set_date(day_str, date_str);
            ui_set_lunar(lunar_year, lunar_date, lunar_detail);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

// ============================================================
// PUBLIC - called from app_main
// ============================================================

void time_sync_init(void)
{
    ESP_LOGI(TAG, "Starting time_sync_task");
    xTaskCreate(time_sync_task, "time_sync_task", 4096 * 2, NULL, 5, NULL);
}

/*
 * weather.c - Fetch weather data from Open-Meteo API (free, no API key)
 * Location: auto-detected from IP using ip-api.com
 * Updates UI every 30 minutes.
 */

#include "weather.h"
#include "ui.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "cJSON.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "Weather";

// Location (auto-detected or fallback to Hanoi)
static char g_city[32] = "---";
static char g_lat[16]  = "21.0285";
static char g_lon[16]  = "105.8542";

// HTTP response buffer
#define MAX_RESPONSE_SIZE 2048
static char response_buf[MAX_RESPONSE_SIZE];
static int response_len = 0;

// WMO Weather Code -> Vietnamese description
static const char* wmo_to_viet(int code) {
    if (code == 0)                    return "Trời quang";
    if (code == 1)                    return "Ít mây";
    if (code == 2)                    return "Có mây";
    if (code == 3)                    return "Nhiều mây";
    if (code == 45 || code == 48)     return "Sương mù";
    if (code >= 51 && code <= 57)     return "Mưa phùn";
    if (code >= 61 && code <= 65)     return "Mưa";
    if (code == 66 || code == 67)     return "Mưa lạnh";
    if (code >= 71 && code <= 77)     return "Tuyết";
    if (code >= 80 && code <= 82)     return "Mưa rào";
    if (code >= 85 && code <= 86)     return "Mưa tuyết";
    if (code >= 95 && code <= 99)     return "Giông bão";
    return "---";
}

// Font Awesome icon codepoints (UTF-8 encoded)
#define FA_SUN        "\xEF\x86\x85"   /* 0xF185 */
#define FA_CLOUD      "\xEF\x83\x82"   /* 0xF0C2 */
#define FA_CLOUD_RAIN "\xEF\x9C\xBD"   /* 0xF73D */
#define FA_CLOUD_SUN  "\xEF\x9D\x80"   /* 0xF740 */
#define FA_SMOG       "\xEF\x9D\xAC"   /* 0xF76C */
#define FA_SNOWFLAKE  "\xEF\x8B\x9C"   /* 0xF2DC */
#define FA_BOLT       "\xEF\x83\xA7"   /* 0xF0E7 */

static const char* wmo_to_icon(int code) {
    if (code == 0)                    return FA_SUN;
    if (code >= 1 && code <= 2)       return FA_CLOUD_SUN;
    if (code == 3)                    return FA_CLOUD;
    if (code == 45 || code == 48)     return FA_SMOG;
    if (code >= 51 && code <= 67)     return FA_CLOUD_RAIN;
    if (code >= 71 && code <= 86)     return FA_SNOWFLAKE;
    if (code >= 95)                   return FA_BOLT;
    return FA_CLOUD;
}

// HTTP event handler
static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
    case HTTP_EVENT_ON_DATA:
        if (response_len + evt->data_len < MAX_RESPONSE_SIZE - 1) {
            memcpy(response_buf + response_len, evt->data, evt->data_len);
            response_len += evt->data_len;
            response_buf[response_len] = '\0';
        }
        break;
    default:
        break;
    }
    return ESP_OK;
}

// ============================================================
// Detect location from IP (ip-api.com)
// ============================================================
static void detect_location(void)
{
    response_len = 0;
    memset(response_buf, 0, sizeof(response_buf));

    esp_http_client_config_t config = {
        .url = "http://ip-api.com/json/?fields=city,lat,lon",
        .event_handler = http_event_handler,
        .timeout_ms = 10000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) return;

    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    if (err != ESP_OK || status != 200 || response_len == 0) {
        ESP_LOGW(TAG, "IP location failed, using default (Hanoi)");
        strncpy(g_city, "Hà Nội", sizeof(g_city) - 1);
        return;
    }

    cJSON *root = cJSON_Parse(response_buf);
    if (!root) {
        strncpy(g_city, "Hà Nội", sizeof(g_city) - 1);
        return;
    }

    cJSON *j;
    j = cJSON_GetObjectItem(root, "city");
    if (j && cJSON_IsString(j)) {
        strncpy(g_city, j->valuestring, sizeof(g_city) - 1);
    }
    j = cJSON_GetObjectItem(root, "lat");
    if (j && cJSON_IsNumber(j)) {
        snprintf(g_lat, sizeof(g_lat), "%.4f", j->valuedouble);
    }
    j = cJSON_GetObjectItem(root, "lon");
    if (j && cJSON_IsNumber(j)) {
        snprintf(g_lon, sizeof(g_lon), "%.4f", j->valuedouble);
    }

    cJSON_Delete(root);
    ESP_LOGI(TAG, "Location: %s (%.4s, %.4s)", g_city, g_lat, g_lon);
}

// ============================================================
// Fetch weather from Open-Meteo
// ============================================================
static void fetch_weather(void)
{
    response_len = 0;
    memset(response_buf, 0, sizeof(response_buf));

    // Build URL with detected coordinates
    char url[256];
    snprintf(url, sizeof(url),
        "http://api.open-meteo.com/v1/forecast?latitude=%s&longitude=%s"
        "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m",
        g_lat, g_lon);

    esp_http_client_config_t config = {
        .url = url,
        .event_handler = http_event_handler,
        .timeout_ms = 10000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        ESP_LOGE(TAG, "Failed to init HTTP client");
        return;
    }

    esp_err_t err = esp_http_client_perform(client);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "HTTP request failed: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return;
    }

    int status = esp_http_client_get_status_code(client);
    ESP_LOGI(TAG, "HTTP status=%d, len=%d", status, response_len);
    esp_http_client_cleanup(client);

    if (status != 200 || response_len == 0) {
        ESP_LOGW(TAG, "Bad response (status=%d)", status);
        return;
    }

    // Parse JSON
    cJSON *root = cJSON_Parse(response_buf);
    if (!root) { ESP_LOGE(TAG, "JSON parse failed"); return; }

    cJSON *current = cJSON_GetObjectItem(root, "current");
    if (!current) { cJSON_Delete(root); return; }

    double temp = 0;
    int humidity = 0, weather_code = 0;
    double wind = 0;

    cJSON *j;
    j = cJSON_GetObjectItem(current, "temperature_2m");
    if (j && cJSON_IsNumber(j)) temp = j->valuedouble;
    j = cJSON_GetObjectItem(current, "relative_humidity_2m");
    if (j && cJSON_IsNumber(j)) humidity = j->valueint;
    j = cJSON_GetObjectItem(current, "weather_code");
    if (j && cJSON_IsNumber(j)) weather_code = j->valueint;
    j = cJSON_GetObjectItem(current, "wind_speed_10m");
    if (j && cJSON_IsNumber(j)) wind = j->valuedouble;

    cJSON_Delete(root);

    ESP_LOGI(TAG, "%s: %.1f°C, Ẩm %d%%, Gió %.1fkm/h, WMO=%d (%s)",
             g_city, temp, humidity, wind, weather_code, wmo_to_viet(weather_code));

    // Update UI
    char temp_str[32];
    snprintf(temp_str, sizeof(temp_str), "%.0f°C", temp);
    ui_set_weather(temp_str);
    ui_set_weather_icon(wmo_to_icon(weather_code));

    char detail_str[96];
    snprintf(detail_str, sizeof(detail_str), "%s  (%s)\nẨm: %d%%  |  Gió: %.0fkm/h",
             wmo_to_viet(weather_code), g_city, humidity, wind);
    ui_set_weather_detail(detail_str);
}

static void weather_task(void *pvParam)
{
    // Wait for WiFi/SNTP to settle
    vTaskDelay(pdMS_TO_TICKS(10000));

    // Auto-detect location from IP
    ESP_LOGI(TAG, "Detecting location from IP...");
    detect_location();
    ESP_LOGI(TAG, "City: %s, Lat: %s, Lon: %s", g_city, g_lat, g_lon);

    while (1) {
        ESP_LOGI(TAG, "Fetching weather for %s...", g_city);
        fetch_weather();
        vTaskDelay(pdMS_TO_TICKS(30 * 60 * 1000)); // 30 min
    }
}

void weather_init(void)
{
    ESP_LOGI(TAG, "Starting weather task (auto-location)");
    xTaskCreate(weather_task, "weather_task", 8192, NULL, 4, NULL);
}

/*
 * Smart Wall Clock - Main Entry Point
 * Designed for ESP32-S3-N16R8 (Sunton 7-inch)
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lvgl_port.h"

// Component headers
#include "ui.h"
#include "weather.h"
#include "lunar.h"
#include "time_sync.h"

static const char *TAG = "Main";

// --- LCD Display Pinout Configuration ---
// These pins are specifically for the ESP32-S3 8048S070 (Sunton 7-inch) board.
// IMPORTANT: Do NOT change these unless you are using a different hardware board.
#define LCD_PIN_NUM_HSYNC      39
#define LCD_PIN_NUM_VSYNC      40
#define LCD_PIN_NUM_DE         41
#define LCD_PIN_NUM_PCLK       42
#define LCD_PIN_NUM_DATA0      14 // R0
#define LCD_PIN_NUM_DATA1      21 // R1
#define LCD_PIN_NUM_DATA2      47 // R2
#define LCD_PIN_NUM_DATA3      48 // R3
#define LCD_PIN_NUM_DATA4      45 // R4
#define LCD_PIN_NUM_DATA5      9  // G0
#define LCD_PIN_NUM_DATA6      46 // G1
#define LCD_PIN_NUM_DATA7      3  // G2
#define LCD_PIN_NUM_DATA8      8  // G3
#define LCD_PIN_NUM_DATA9      16 // G4
#define LCD_PIN_NUM_DATA10     1  // G5
#define LCD_PIN_NUM_DATA11     15 // B0
#define LCD_PIN_NUM_DATA12     7  // B1
#define LCD_PIN_NUM_DATA13     6  // B2
#define LCD_PIN_NUM_DATA14     5  // B3
#define LCD_PIN_NUM_DATA15     4  // B4
#define LCD_PIN_NUM_DISP_EN    -1 // Not used directly
#define LCD_PIN_NUM_BK_LIGHT   2

// Display Resolution
#define LCD_H_RES              800
#define LCD_V_RES              480

// --- Function Prototypes ---
static void init_lcd_panel(void);

extern "C" void app_main(void)
{
    // 1. Initialize NVS (Required for WiFi)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "Smart Wall Clock Started...");

    // 2. Initialize LCD & LVGL
    init_lcd_panel();

    // 3. Initialize Custom Components
    ui_init();          // Setup LVGL UI Screens (with lv_timer auto-refresh)
    lunar_init();       // Setup Lunar Calendar logic
    time_sync_init();   // Setup WiFi, Time Sync, and Lunar updates
    weather_init();     // Fetch weather for Hà Nội (starts after 10s delay)
    
    // Main loop
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        // The ESP-LVGL port handles the UI task automatically.
        // Network and background tasks will be managed by their respective components.
    }
}

static void init_lcd_panel(void)
{
    ESP_LOGI(TAG, "Turn on LCD backlight");
    // Turn on backlight
    gpio_config_t bk_gpio_config = {
        .pin_bit_mask = 1ULL << LCD_PIN_NUM_BK_LIGHT,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));
    gpio_set_level((gpio_num_t)LCD_PIN_NUM_BK_LIGHT, 1);

    ESP_LOGI(TAG, "Install RGB LCD panel driver");
    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_rgb_panel_config_t panel_config = {};
    panel_config.data_width = 16; 
    // psram_trans_align is deprecated in ESP-IDF v5.x
    panel_config.num_fbs = 2; // Double Buffer in PSRAM for smooth rendering (Requires 8MB PSRAM)
    panel_config.bounce_buffer_size_px = 10 * LCD_H_RES; // Helps with PSRAM bandwidth issues
    panel_config.clk_src = LCD_CLK_SRC_DEFAULT;
    panel_config.disp_gpio_num = LCD_PIN_NUM_DISP_EN;
    panel_config.pclk_gpio_num = LCD_PIN_NUM_PCLK;
    panel_config.vsync_gpio_num = LCD_PIN_NUM_VSYNC;
    panel_config.hsync_gpio_num = LCD_PIN_NUM_HSYNC;
    panel_config.de_gpio_num = LCD_PIN_NUM_DE;
    // Swapped B and R pins here because Sunton 8048S070 uses BGR order natively
    panel_config.data_gpio_nums[0] = LCD_PIN_NUM_DATA11; // B0 -> R0
    panel_config.data_gpio_nums[1] = LCD_PIN_NUM_DATA12; // B1 -> R1
    panel_config.data_gpio_nums[2] = LCD_PIN_NUM_DATA13; // B2 -> R2
    panel_config.data_gpio_nums[3] = LCD_PIN_NUM_DATA14; // B3 -> R3
    panel_config.data_gpio_nums[4] = LCD_PIN_NUM_DATA15; // B4 -> R4
    panel_config.data_gpio_nums[5] = LCD_PIN_NUM_DATA5;
    panel_config.data_gpio_nums[6] = LCD_PIN_NUM_DATA6;
    panel_config.data_gpio_nums[7] = LCD_PIN_NUM_DATA7;
    panel_config.data_gpio_nums[8] = LCD_PIN_NUM_DATA8;
    panel_config.data_gpio_nums[9] = LCD_PIN_NUM_DATA9;
    panel_config.data_gpio_nums[10] = LCD_PIN_NUM_DATA10;
    panel_config.data_gpio_nums[11] = LCD_PIN_NUM_DATA0; // R0 -> B0
    panel_config.data_gpio_nums[12] = LCD_PIN_NUM_DATA1; // R1 -> B1
    panel_config.data_gpio_nums[13] = LCD_PIN_NUM_DATA2; // R2 -> B2
    panel_config.data_gpio_nums[14] = LCD_PIN_NUM_DATA3; // R3 -> B3
    panel_config.data_gpio_nums[15] = LCD_PIN_NUM_DATA4; // R4 -> B4
    
    // Core Timings for the 8048S070
    panel_config.timings.pclk_hz = 16 * 1000 * 1000; // 16MHz is usually safe for this panel with PSRAM
    panel_config.timings.h_res = LCD_H_RES;
    panel_config.timings.v_res = LCD_V_RES;
    panel_config.timings.hsync_back_porch = 40;
    panel_config.timings.hsync_front_porch = 20;
    panel_config.timings.hsync_pulse_width = 4;
    panel_config.timings.vsync_back_porch = 8;
    panel_config.timings.vsync_front_porch = 4;
    panel_config.timings.vsync_pulse_width = 4;
    
    panel_config.flags.fb_in_psram = true; // IMPORTANT: Must use PSRAM for RGB
    panel_config.timings.flags.pclk_active_neg = 1; // Change to 1 (true) to fix washed-out/glaring colors

    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&panel_config, &panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));

    ESP_LOGI(TAG, "Initialize LVGL");
    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_cfg));

    // Add display to LVGL
    lvgl_port_display_cfg_t disp_cfg = {};
    disp_cfg.io_handle = NULL;
    disp_cfg.panel_handle = panel_handle;
    disp_cfg.buffer_size = LCD_H_RES * 100; // Larger bounce buffer to reduce flicker
    disp_cfg.double_buffer = true;
    disp_cfg.hres = LCD_H_RES;
    disp_cfg.vres = LCD_V_RES;
    disp_cfg.monochrome = false;
    disp_cfg.rotation.swap_xy = false;
    disp_cfg.rotation.mirror_x = false;
    disp_cfg.rotation.mirror_y = false;
    disp_cfg.flags.buff_dma = false;
    disp_cfg.flags.buff_spiram = true; // Place draw buffer in PSRAM
#if LVGL_VERSION_MAJOR == 8
    // Try to disable direct mode for stability
    disp_cfg.flags.direct_mode = false; 
#endif
    // Add display pointer
    lvgl_port_display_rgb_cfg_t rgb_cfg = {};
    rgb_cfg.flags.bb_mode = true;
    
    lv_disp_t * disp = lvgl_port_add_disp_rgb(&disp_cfg, &rgb_cfg);
    if(disp == NULL) {
        ESP_LOGE(TAG, "Failed to add display to LVGL");
    } else {
        ESP_LOGI(TAG, "LCD and LVGL Initialized Successfully!");
    }
}

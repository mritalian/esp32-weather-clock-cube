//
// Created by tim on 24.09.25.
//

#ifndef CONFIG_H
#define CONFIG_H

// Display geometry: Freenove ESP32-S3 Display 4.0" (FNK0104S, ST7796, 320x480)
#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 480

// Capacitive touchscreen on Freenove FNK0104S (FT6336U over I2C)
#define TOUCH_SDA 16
#define TOUCH_SCL 15
#define TOUCH_RST 18
#define TOUCH_INT 17
#define TOUCH_LONG_PRESS_MS 500
#define TOUCH_SWIPE_THRESHOLD_PX 40

// Audio: ES8311 codec + on-board MEMS microphone (Freenove FNK0104S)
#define AUDIO_I2S_MCK 4
#define AUDIO_I2S_BCK 5
#define AUDIO_I2S_DIN 6
#define AUDIO_I2S_WS 7
#define AUDIO_I2S_DOUT 8
#define AUDIO_AMP_ENABLE 1

// Backlight configuration (Freenove FNK0104S backlight is active HIGH on GPIO45)
#define TFT_BL 45
#define TFT_BL_PWM_CHANNEL 0

// AP WiFi mode (password is generated randomly at boot and shown on screen)
#define DEFAULT_SSID "ESP32_AP"
#define AP_PASSWORD_LENGTH 12

// SNTP
#define SNTP_SERVER "pool.ntp.org"

// Timeouts
#define KEEPALIVE_TIMEOUT (5 * 60 * 1000) /* 5 minutes */



#endif //CONFIG_H

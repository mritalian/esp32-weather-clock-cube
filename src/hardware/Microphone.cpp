#include "Microphone.h"

#include <Arduino.h>
#include <driver/i2s.h>
#include <cmath>
#include <cstdlib>

#include "Config.h"
#include "es8311.h"
#include "utils/Macros.h"

std::atomic<int> Microphone::s_rms{0};
std::atomic<int> Microphone::s_peak{0};
std::atomic<bool> Microphone::s_available{false};

bool Microphone::begin() {
    pinMode(AUDIO_AMP_ENABLE, OUTPUT);
    digitalWrite(AUDIO_AMP_ENABLE, LOW);

#ifndef QEMU_EMULATION
    i2s_config_t i2s_config = {};
    i2s_config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX);
    i2s_config.sample_rate = 16000;
    i2s_config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    i2s_config.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
    i2s_config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    i2s_config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
    i2s_config.dma_buf_count = 4;
    i2s_config.dma_buf_len = 256;
    i2s_config.use_apll = false;
    i2s_config.tx_desc_auto_clear = false;
    i2s_config.fixed_mclk = 0;
    i2s_config.mclk_multiple = I2S_MCLK_MULTIPLE_256;
    i2s_config.bits_per_chan = I2S_BITS_PER_CHAN_DEFAULT;

    esp_err_t err = i2s_driver_install(I2S_NUM_0, &i2s_config, 0, nullptr);
    if (err != ESP_OK) {
        LOG_ERROR("I2S install failed: %s", esp_err_to_name(err));
        return false;
    }

    i2s_pin_config_t pins = {};
    pins.mck_io_num = AUDIO_I2S_MCK;
    pins.bck_io_num = AUDIO_I2S_BCK;
    pins.ws_io_num = AUDIO_I2S_WS;
    pins.data_out_num = AUDIO_I2S_DOUT;
    pins.data_in_num = AUDIO_I2S_DIN;
    err = i2s_set_pin(I2S_NUM_0, &pins);
    if (err != ESP_OK) {
        LOG_ERROR("I2S set pins failed: %s", esp_err_to_name(err));
        i2s_driver_uninstall(I2S_NUM_0);
        return false;
    }
    i2s_zero_dma_buffer(I2S_NUM_0);

    // Give I2S clocks a moment to stabilize before configuring the codec.
    delay(10);
    err = es8311_codec_init();
    if (err != ESP_OK) {
        LOG_ERROR("ES8311 codec init failed: %s", esp_err_to_name(err));
        i2s_driver_uninstall(I2S_NUM_0);
        return false;
    }
    es8311_set_mic_gain(ES8311_MIC_GAIN_24DB);
#endif

    s_available.store(true);
    if (xTaskCreate(samplerTask, "microphone", 3072, nullptr, 1, nullptr) != pdTRUE) {
        LOG_ERROR("Failed to create microphone task");
        s_available.store(false);
        return false;
    }
    LOG_INFO("Microphone initialized");
    return true;
}

int Microphone::rms() {
    return s_rms.load();
}

int Microphone::peak() {
    return s_peak.load();
}

bool Microphone::available() {
    return s_available.load();
}

void Microphone::samplerTask(void *param) {
    constexpr size_t kSamples = 512; // 32 ms at 16 kHz
    constexpr size_t kWindowSamples = 1600; // 100 ms: at least one full 50 Hz mains cycle
    static int16_t buffer[kSamples];

    float smoothed = 0.0f;
    float windowSum = 0.0f;
    size_t windowCount = 0;

    for (;;) {
        size_t bytesRead = 0;
        const esp_err_t err = i2s_read(I2S_NUM_0, buffer, sizeof(buffer), &bytesRead, pdMS_TO_TICKS(200));
        if (err != ESP_OK || bytesRead < sizeof(int16_t)) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        const size_t n = bytesRead / sizeof(int16_t);
        int64_t sum = 0;
        int peakAbs = 0;
        for (size_t i = 0; i < n; ++i) {
            sum += buffer[i];
        }
        const int mean = static_cast<int>(sum / static_cast<int64_t>(n));

        uint64_t sumSquares = 0;
        for (size_t i = 0; i < n; ++i) {
            const int v = static_cast<int>(buffer[i]) - mean;
            sumSquares += static_cast<uint64_t>(v * v);
            const int a = std::abs(v);
            if (a > peakAbs) {
                peakAbs = a;
            }
        }
        const float rms = static_cast<float>(std::sqrt(static_cast<double>(sumSquares) / static_cast<double>(n)));

        if (rms > smoothed) {
            smoothed = rms;
        } else {
            smoothed = smoothed * 0.92f + rms * 0.08f;
        }
        s_peak.store(peakAbs);

        windowSum += smoothed;
        if (++windowCount >= kWindowSamples / n) {
            s_rms.store(static_cast<int>(windowSum / static_cast<float>(windowCount)));
            windowSum = 0.0f;
            windowCount = 0;
        }
    }
}

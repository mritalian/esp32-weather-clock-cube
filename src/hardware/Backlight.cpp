#include "Backlight.h"

#include <atomic>

#include "../utils/Power.h"
#include "Settings.h"

#ifndef QEMU_EMULATION
#include <esp32-hal-ledc.h>
#include "Config.h"
#endif

namespace {
std::atomic<int> s_currentBrightness{0};
}

Backlight::Backlight() {
#ifndef QEMU_EMULATION
    ledcSetup(TFT_BL_PWM_CHANNEL, 5000, 8);
    ledcAttachPin(TFT_BL, TFT_BL_PWM_CHANNEL);
#endif
    setBrightness(0);
}

void Backlight::setBrightness(int brt) const {
    if (Power::isSleeping()) {
        brt = 0;
    }
    brt = constrain(brt, 0, 255);
    s_currentBrightness.store(brt);
#ifndef QEMU_EMULATION
    // Freenove FNK0104S backlight is active HIGH on TFT_BL (GPIO45).
    ledcWrite(TFT_BL_PWM_CHANNEL, brt);
#else
    LOG_DEBUG("Backlight set to %d", brt);
#endif
}

int Backlight::getBrightness() {
    return s_currentBrightness.load();
}
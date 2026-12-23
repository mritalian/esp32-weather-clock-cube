#include "DisplayService.h"

#include <WString.h>
#include <ArduinoJson.h>
#include <esp_debug_helpers.h>
#include <HTTPClient.h>
#include <lvgl.h>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <memory>
#include <SPIFFS.h>

#include "Config.h"
#include "Settings.h"
#include "event/EventBus.h"
#include "event/Events.h"
#include "lvgl/LvglDisplayAdapter.h"
#include "services/NetworkService.h"
#include "screens/ApModeScreen.h"
#include "screens/ClockScreen.h"
#include "screens/ErrorScreen.h"
#include "screens/ImageScreen.h"
#include "screens/Screen.h"
#include "screens/LoadingScreen.h"
#include "utils/AlbumStore.h"
#include "utils/Diagnostics.h"
#include "utils/Environment.h"

#ifdef QEMU_EMULATION
#include "hardware/QEMUFramebuffer.h"
typedef QEMUFramebuffer DisplayImpl;
#else
#include "hardware/TFT.h"
typedef TFT DisplayImpl;
#endif

DisplayService::DisplayService() : display(new DisplayImpl) {}

DisplayService::~DisplayService() { delete display; }

[[noreturn]] void DisplayService::panic(const char *msg, const char *func, const int line, const char *file) {
    LOG_ERROR("'%s' at %s+%d in %s", msg, func, line, file);

    // If the caller is not the LVGL task, we must kill it to prevent further LVGL operations
    // which could interfere with our panic display.
    if (pcTaskGetName(nullptr) == taskName()) {
        lvglAdapter.panic();
    }

    power.wake();
    backlight.setBrightness(1);

    const auto footer = (line > 0 ? String(func) + "+" + String(line) : String(func)) + "\nin " + String(file);
    display->panic(msg, footer.c_str());

    Diagnostics::printBacktrace();
    Diagnostics::printHeapUsageSafely();
    Diagnostics::printTasks();

    while (true) {
        vTaskDelay(portMAX_DELAY);
    }
}

void DisplayService::changeScreen(std::unique_ptr<Screen> newScreen, const unsigned long timeoutSec,
                                  const lv_screen_load_anim_t anim, const uint32_t animTimeMs) {
    // Old Screen object is implicitly deleted here
    currentScreen = std::move(newScreen);
    lv_obj_t* scr = currentScreen->root();
    lv_obj_set_flag(scr, LV_OBJ_FLAG_SCROLLABLE, false);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_screen_load_anim(scr, anim, anim == LV_SCR_LOAD_ANIM_NONE ? 0 : animTimeMs, 0, true);

    screenTimeout = timeoutSec == 0 ? 0 : timeoutSec * 1000UL;
    screenSince = millis();
}

void DisplayService::showOverlay(const String& message, const unsigned long duration) {
    lv_obj_t* label = lv_label_create(lv_layer_top());
    lv_obj_set_style_pad_all(label, 8, LV_STATE_DEFAULT);
    lv_obj_set_size(label, lv_pct(100), LV_SIZE_CONTENT);
    lv_label_set_text(label, message.c_str());
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(label, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0xFFFFFF), LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(label, lv_color_hex(0x444444), LV_STATE_DEFAULT);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_delete_delayed(label, duration);
}

void DisplayService::refreshAlbumPages() {
    std::vector<String> pages = AlbumStore::listFiles();
    bool changed = pages.size() != albumPages.size();
    if (!changed) {
        for (size_t i = 0; i < pages.size(); ++i) {
            if (pages[i] != albumPages[i]) {
                changed = true;
                break;
            }
        }
    }
    if (!changed) {
        return;
    }
    albumPages = std::move(pages);
    rebuildPageDots();
}

void DisplayService::rebuildPageDots() {
    if (!dotsContainer) {
        return;
    }
    for (lv_obj_t* dot : pageDots) {
        if (dot) {
            lv_obj_delete(dot);
        }
    }
    pageDots.clear();

    const size_t totalPages = 1 + albumPages.size();
    for (size_t i = 0; i < totalPages; ++i) {
        lv_obj_t* dot = lv_obj_create(dotsContainer);
        lv_obj_set_size(dot, 6, 6);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(dot, 0, 0);
        lv_obj_set_style_radius(dot, 3, 0);
        lv_obj_set_style_pad_all(dot, 0, 0);
        lv_obj_set_flag(dot, LV_OBJ_FLAG_SCROLLABLE, false);
        pageDots.push_back(dot);
    }
    updatePageDots();
}

void DisplayService::updatePageDots() {
    if (!dotsContainer) {
        return;
    }
    if (!pageMode || albumPages.empty() || pageDots.size() != 1 + albumPages.size()) {
        lv_obj_add_flag(dotsContainer, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_obj_remove_flag(dotsContainer, LV_OBJ_FLAG_HIDDEN);
    int32_t x = 8;
    for (size_t i = 0; i < pageDots.size(); ++i) {
        lv_obj_t* dot = pageDots[i];
        const bool active = i == currentPage;
        const int32_t width = active ? 16 : 6;
        lv_obj_set_size(dot, width, 6);
        lv_obj_set_pos(dot, x, 5);
        lv_obj_set_style_bg_color(dot, active ? lv_color_hex(0xFFB300) : lv_color_hex(0x5B6472), 0);
        x += width + 6;
    }

    lv_obj_set_size(dotsContainer, (x - 6) + 16, 16);
    lv_obj_align(dotsContainer, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_obj_move_foreground(dotsContainer);
}

void DisplayService::showClockPage(const lv_screen_load_anim_t anim) {
    currentPage = 0;
    pageMode = true;
    changeScreen(std::unique_ptr<Screen>(new ClockScreen()), 0, anim, 220);
    pageSince = millis();
    updatePageDots();
}

void DisplayService::showAlbumPage(const size_t page, const lv_screen_load_anim_t anim) {
    if (page < 1 || page > albumPages.size()) {
        showClockPage(anim);
        return;
    }
    currentPage = page;
    pageMode = true;
    const String path = AlbumStore::pathFor(albumPages[page - 1]);
    changeScreen(std::unique_ptr<Screen>(new ImageScreen(path, false)), 0, anim, 220);
    pageSince = millis();
    updatePageDots();
}

void DisplayService::showPage(const size_t page, const bool forward, const bool animate) {
    const size_t totalPages = 1 + albumPages.size();
    if (totalPages <= 1) {
        showClockPage();
        return;
    }
    const size_t wrapped = page % totalPages;
    const lv_screen_load_anim_t anim = animate
        ? (forward ? LV_SCR_LOAD_ANIM_MOVE_LEFT : LV_SCR_LOAD_ANIM_MOVE_RIGHT)
        : LV_SCR_LOAD_ANIM_NONE;
    if (wrapped == 0) {
        showClockPage(anim);
    } else {
        showAlbumPage(wrapped, anim);
    }
}

void DisplayService::advancePage() {
    if (!pageMode || albumPages.empty()) {
        return;
    }
    showPage((currentPage + 1) % (1 + albumPages.size()), true, true);
}

int DisplayService::micThresholdForSensitivity(const int sensitivity) {
    const int clamped = std::clamp(sensitivity, 0, 100);
    // Higher sensitivity -> lower raw RMS threshold. Quiet room is typically
    // tens of RMS units while speech/claps are several hundred to thousands.
    const float t = static_cast<float>(clamped) / 100.0f;
    const float threshold = 2000.0f * std::pow(40.0f / 2000.0f, t);
    return static_cast<int>(threshold);
}

void DisplayService::updateBrightness() {
    const unsigned long now = millis();
    if (lastBrightnessTick == 0 || now < lastBrightnessTick) {
        lastBrightnessTick = now;
    }
    float dt = static_cast<float>(now - lastBrightnessTick) / 1000.0f;
    if (dt > 0.2f) {
        dt = 0.2f;
    }
    lastBrightnessTick = now;

    int target = 0;
    if (!Power::isSleeping()) {
        auto &settings = Settings::instance();
        const int dayBrightness = std::clamp(settings.brightness.load(), 0, 255);
        int base = dayBrightness;

        if (settings.nightEnabled.load() != 0) {
            const time_t nowSec = time(nullptr);
            if (nowSec > 1000000000) {
                const tm *tmInfo = localtime(&nowSec);
                if (tmInfo != nullptr) {
                    const int start = std::clamp(settings.nightStart.load(), 0, 23);
                    const int end = std::clamp(settings.nightEnd.load(), 0, 23);
                    const int hour = tmInfo->tm_hour;
                    bool isNight = false;
                    if (start != end) {
                        isNight = start < end ? (hour >= start && hour < end)
                                              : (hour >= start || hour < end);
                    }
                    if (isNight) {
                        base = std::clamp(settings.nightBright.load(), 0, 255);
                    }
                }
            }
        }
        target = base;

        if (settings.soundEnabled.load() != 0 && microphoneReady) {
            const int threshold = micThresholdForSensitivity(settings.micSens.load());
            if (Microphone::rms() >= threshold) {
                lastSoundTime = now;
            }
            constexpr unsigned long SOUND_HOLD_MS = 4000;
            if (lastSoundTime > 0 && now - lastSoundTime <= SOUND_HOLD_MS) {
                const int soundBrightness = std::clamp(settings.soundBright.load(), 0, 255);
                if (soundBrightness > target) {
                    target = soundBrightness;
                }
            }
        }
    }

    const float fadeSeconds = target > brightnessCurrent ? 0.30f : 1.20f;
    const float step = (255.0f / fadeSeconds) * dt;
    if (brightnessCurrent < static_cast<float>(target)) {
        brightnessCurrent = std::min(static_cast<float>(target), brightnessCurrent + step);
    } else if (brightnessCurrent > static_cast<float>(target)) {
        brightnessCurrent = std::max(static_cast<float>(target), brightnessCurrent - step);
    }

    const int brt = static_cast<int>(std::lround(brightnessCurrent));
    if (brt != appliedBrightness) {
        appliedBrightness = brt;
        backlight.setBrightness(brt);
    }
}

[[noreturn]] void DisplayService::run() {
    button.begin();
    microphoneReady = microphone.begin();
    button.attachClick([this] {
        power.toggleManualSleep();
        lastKeepaliveTime = 0;
        if (!power.isSleeping()) {
            pageSince = millis();
            lastBrightnessTick = millis();
        }
    });
    button.attachSwipeLeft([this] {
        if (!power.isSleeping() && pageMode && !albumPages.empty()) {
            showPage(currentPage + 1, true, true);
        }
    });
    button.attachSwipeRight([this] {
        if (!power.isSleeping() && pageMode && !albumPages.empty()) {
            showPage(currentPage == 0 ? albumPages.size() : currentPage - 1, false, true);
        }
    });

    lvglAdapter.init(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    lvglAdapter.setOnFlushCallback(std::bind(&IDisplay::push, display, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5));

    brightnessCurrent = 0.0f;
    appliedBrightness = -1;
    lastBrightnessTick = millis();
    power.setOnSleepStateChanged(std::bind(&DisplayService::onSleepStateChanged, this, std::placeholders::_1));

    dotsContainer = lv_obj_create(lv_layer_top());
    lv_obj_set_style_bg_color(dotsContainer, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(dotsContainer, 160, 0);
    lv_obj_set_style_border_width(dotsContainer, 0, 0);
    lv_obj_set_style_radius(dotsContainer, 8, 0);
    lv_obj_set_style_pad_all(dotsContainer, 0, 0);
    lv_obj_set_flag(dotsContainer, LV_OBJ_FLAG_SCROLLABLE, false);
    lv_obj_add_flag(dotsContainer, LV_OBJ_FLAG_HIDDEN);

    const QueueHandle_t displayEventQueue = xQueueCreate(32, sizeof(EventPtr*));
    EventBus &eventBus = EventBus::instance();
    eventBus.subscribe(EventId::NET_StaConnected, displayEventQueue);
    eventBus.subscribe(EventId::NET_ApCreated, displayEventQueue);
    eventBus.subscribe(EventId::API_KeepAlive, displayEventQueue);
    eventBus.subscribe(EventId::API_ShowImage, displayEventQueue);
    eventBus.subscribe(EventId::API_ShowImageFromUrl, displayEventQueue);
    eventBus.subscribe(EventId::API_ShowMessage, displayEventQueue);
    eventBus.subscribe(EventId::WEB_ShowLocalImage, displayEventQueue);
    eventBus.subscribe(EventId::WEB_AlbumUpdated, displayEventQueue);
    eventBus.subscribe(EventId::CFG_Updated, displayEventQueue);
    eventBus.subscribe(EventId::CFG_BrightnessUpdated, displayEventQueue);

    refreshAlbumPages();

    // changeScreen(std::unique_ptr<Screen>(new DebugScreen()), 0);

    // Check the current network state instead of relying solely on events, because the
    // network task may already have entered AP mode before we subscribed to the event bus.
    if (NetworkService::isInApMode()) {
        pageMode = false;
        changeScreen(std::unique_ptr<Screen>(new ApModeScreen()), 0);
    } else if (!NetworkService::isConnected()) {
        pageMode = false;
        const String savedSsid = Settings::instance().ssid.load();
        if (savedSsid.length() > 0) {
            changeScreen(std::unique_ptr<Screen>(new LoadingScreen("Connecting to\n" + savedSsid + "...")), 0);
        } else {
            changeScreen(std::unique_ptr<Screen>(new LoadingScreen("Starting WiFi setup...")), 0);
        }
    } else {
        showClockPage();
    }
    updatePageDots();

    for (;;) {
        if (EventPtr event = EventBus::tryReceive(displayEventQueue); event != nullptr) {
            switch (event->id()) {
                case EventId::NET_ApCreated:
                    // Keep the setup screen visible for as long as the AP is active
                    pageMode = false;
                    changeScreen(std::unique_ptr<Screen>(new ApModeScreen()), 0);
                    updatePageDots();
                    break;
                case EventId::NET_StaConnected:
                    // Wait for SNTP time sync if not done yet
                    if (!Environment::isTimeSynchronized()) {
                        isWaitingForTimeSync = true;
                        pageMode = false;
                        changeScreen(std::unique_ptr<Screen>(new LoadingScreen("Syncing time...")), 60);
                        updatePageDots();
                    } else {
                        showClockPage();
                    }
                    showOverlay("IP: " + String(NetworkService::getStaIpString()), 3000);
                    break;
                case EventId::API_KeepAlive:
                    if (!power.isSleepingByPowerButton()) {
                        power.wake();
                    }
                    lastKeepaliveTime = millis();
                    break;
                case EventId::API_ShowImage: {
                    if (!power.isSleeping())
                        break;

                    const auto filename = event->to<API_ShowImageEvent>()->filename();
                    pageMode = false;
                    changeScreen(std::unique_ptr<Screen>(new ImageScreen(filename, true)), Settings::instance().displayDuration);
                    updatePageDots();
                    break;
                }
                case EventId::API_ShowImageFromUrl:
                    if (!power.isSleeping())
                        break;

                    pageMode = false;
                    updatePageDots();
                    displayImageFromAPI(event->to<API_ShowImageFromUrlEvent>()->url());
                    break;
                case EventId::API_ShowMessage: {
                    const auto args = event->to<API_ShowMessageEvent>();
                    showOverlay(args->message(), args->duration());
                    break;
                }
                case EventId::WEB_AlbumUpdated:
                    refreshAlbumPages();
                    if (!pageMode) {
                        break;
                    }
                    if (albumPages.empty()) {
                        if (currentPage != 0) {
                            showClockPage();
                        } else {
                            updatePageDots();
                        }
                    } else if (currentPage > albumPages.size()) {
                        showClockPage();
                    } else if (currentPage == 0) {
                        updatePageDots();
                    } else {
                        showAlbumPage(currentPage);
                    }
                    break;
                case EventId::CFG_Updated:
                    showOverlay("Data updated", 10000);
                    break;
                case EventId::CFG_BrightnessUpdated:
                    // Brightness is recomputed continuously in updateBrightness()
                    break;
                default:
                    break;
            }
        }

        if (isWaitingForTimeSync && Environment::isTimeSynchronized()) {
            isWaitingForTimeSync = false;
            showClockPage();
        }

        if (currentScreen) {
            if (screenTimeout > 0 && millis() - screenSince > screenTimeout) {
                showClockPage();
                screenTimeout = 0;
            }
        }

        if (currentScreen && !power.isSleeping()) {
            currentScreen->update();
        }

        if (pageMode && !power.isSleeping() && !albumPages.empty()) {
            int durationSec = Settings::instance().displayDuration.load();
            if (durationSec < 3) {
                durationSec = 3;
            }
            if (millis() - pageSince >= static_cast<unsigned long>(durationSec) * 1000UL) {
                advancePage();
            }
        }

        if (lastKeepaliveTime > 0 && millis() - lastKeepaliveTime > KEEPALIVE_TIMEOUT) {
            power.sleep();
            lastKeepaliveTime = 0;
        }

        updateBrightness();
        lvglAdapter.tick();
        button.tick();
        vTaskDelay((Power::isSleeping() ? 25 : 5) / portTICK_PERIOD_MS);
    }
}

void DisplayService::onSleepStateChanged(const bool sleeping) {
    if (sleeping) {
        brightnessCurrent = 0.0f;
        appliedBrightness = 0;
        backlight.setBrightness(0);
        lv_timer_enable(false);
        lvglAdapter.suspend();
        display->clear();
        LOG_DEBUG("LVGL suspended")
    } else {
        brightnessCurrent = 0.0f;
        appliedBrightness = 0;
        lastBrightnessTick = millis();
        lvglAdapter.resume();
        lv_timer_enable(true);
        LOG_DEBUG("LVGL resumed")
    }
}

void DisplayService::displayImageFromAPI(const String &url) {
    constexpr int maxTries = 3;
    int tries = 0;
    bool success = false;
    String lastErrorReason = "";
    constexpr size_t MAX_FILE_SIZE = 70 * 1024;
    const String filename = "/events/default.jpg";

    if (SPIFFS.exists(filename)) {
        SPIFFS.remove(filename);
    }

    while (tries < maxTries && !success) {
        HTTPClient http;
        http.begin(url);
        // TODO: Not ideal, blocking display task
        if (const int httpCode = http.GET(); httpCode == 200) {
            const uint32_t len = http.getSize();
            if (len > MAX_FILE_SIZE) {
                changeScreen(std::unique_ptr<Screen>(new ErrorScreen("Image too large")), 5);
                http.end();
                return;
            }

            fs::File file = SPIFFS.open(filename, FILE_WRITE);
            if (file) {
                const size_t written = http.writeToStream(&file);
                file.close();
                if (written == len) {
                    success = true;
                    changeScreen(std::unique_ptr<Screen>(new ImageScreen(filename)), Settings::instance().displayDuration);
                }
            }
            http.end();
        } else {
            lastErrorReason = HTTPClient::errorToString(httpCode) + ": " + http.getString();
            http.end();
            tries++;
            vTaskDelay(500);
        }
    }

    if (!success) {
        changeScreen(std::unique_ptr<Screen>(new ErrorScreen("Loading failed:\n" + lastErrorReason)), 5);
    }
}

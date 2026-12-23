#ifndef DISPLAYSERVICE_H
#define DISPLAYSERVICE_H

#include <lvgl.h>
#include <memory>
#include <vector>
#include <WString.h>

#include "Task.h"
#include "hardware/Backlight.h"
#include "hardware/Button.h"
#include "hardware/IDisplay.h"
#include "hardware/Microphone.h"
#include "lvgl/LvglDisplayAdapter.h"
#include "screens/Screen.h"
#include "utils/Macros.h"
#include "utils/Power.h"

#define DISP_PANIC(msg) DisplayService::instance().panic(msg, __func__, __LINE__, __FILE__);

class DisplayService final : public Task<12288, Priority::Normal> {
    TASK(DisplayService)
public:
    ~DisplayService() override;
    [[noreturn]] void panic(const char* msg, const char* func, int line, const char* file);
    void changeScreen(std::unique_ptr<Screen> newScreen, unsigned long timeoutSec = 0,
                      lv_screen_load_anim_t anim = LV_SCR_LOAD_ANIM_NONE, uint32_t animTimeMs = 0);
    void showOverlay(const String& message, unsigned long duration);

protected:
    [[noreturn]] void run() override;

private:
    void onSleepStateChanged(bool sleeping);
    void displayImageFromAPI(const String &url);
    void updateBrightness();
    static int micThresholdForSensitivity(int sensitivity);

    void refreshAlbumPages();
    void rebuildPageDots();
    void updatePageDots();
    void showClockPage(lv_screen_load_anim_t anim = LV_SCR_LOAD_ANIM_NONE);
    void showAlbumPage(size_t page, lv_screen_load_anim_t anim = LV_SCR_LOAD_ANIM_NONE);
    void showPage(size_t page, bool forward = true, bool animate = true);
    void advancePage();

    Power power;
    Button button;
    Backlight backlight;
    IDisplay* display;
    Microphone microphone;
    bool microphoneReady = false;

    LvglDisplayAdapter lvglAdapter;

    std::unique_ptr<Screen> currentScreen;

    bool isWaitingForTimeSync = false;
    unsigned long lastKeepaliveTime = 0;
    unsigned long screenTimeout = 0;
    unsigned long screenSince = 0;

    std::vector<String> albumPages;
    size_t currentPage = 0; // 0 = clock, 1..N = album page
    bool pageMode = false;
    unsigned long pageSince = 0;
    lv_obj_t* dotsContainer = nullptr;
    std::vector<lv_obj_t*> pageDots;

    float brightnessCurrent = 0.0f;
    int appliedBrightness = -1;
    unsigned long lastBrightnessTick = 0;
    unsigned long lastSoundTime = 0;
};

#endif //DISPLAYSERVICE_H

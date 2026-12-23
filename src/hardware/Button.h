#ifndef BUTTON_H
#define BUTTON_H

class FT6336U;

#include <functional>
#include <stdint.h>

#include "Config.h"

typedef std::function<void()> OnClickEventHandler;

class Button {
public:
    Button();
    ~Button();

    void begin();
    void tick();

    void attachClick(const OnClickEventHandler &newFunction);
    void attachLongPressStart(const OnClickEventHandler &newFunction);
    void attachSwipeLeft(const OnClickEventHandler &newFunction);
    void attachSwipeRight(const OnClickEventHandler &newFunction);

private:
    enum class GestureState {
        Idle,
        Touching,
        Swiped,
        LongPressed,
    };

    FT6336U* touch;
    OnClickEventHandler onClick = nullptr;
    OnClickEventHandler onLongPress = nullptr;
    OnClickEventHandler onSwipeLeft = nullptr;
    OnClickEventHandler onSwipeRight = nullptr;

    GestureState gesture = GestureState::Idle;
    uint32_t touchStartMs = 0;
    int16_t startX = 0;
    int16_t startY = 0;
    int16_t lastX = 0;
    int16_t lastY = 0;
};

#endif // BUTTON_H

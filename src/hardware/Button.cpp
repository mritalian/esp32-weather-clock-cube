#include "Button.h"

#include <Arduino.h>
#include <stdlib.h>

#include "FT6336U.h"

Button::Button() : touch(new FT6336U(TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_INT)) {
    onClick = [] {};
    onLongPress = [] {};
    onSwipeLeft = [] {};
    onSwipeRight = [] {};
}

Button::~Button() {
    delete touch;
}

void Button::tick() {
    const auto tp = touch->scan();
    const bool down = tp.touch_count > 0;
    const uint32_t now = millis();

    if (down) {
        const int16_t x = static_cast<int16_t>(tp.tp[0].x);
        const int16_t y = static_cast<int16_t>(tp.tp[0].y);
        lastX = x;
        lastY = y;

        if (gesture == GestureState::Idle) {
            gesture = GestureState::Touching;
            touchStartMs = now;
            startX = x;
            startY = y;
            return;
        }

        if (gesture == GestureState::Touching) {
            const int dx = x - startX;
            const int dy = y - startY;
            const int absDx = abs(dx);
            const int absDy = abs(dy);

            if (absDx >= TOUCH_SWIPE_THRESHOLD_PX && absDx > absDy * 4 / 3) {
                gesture = GestureState::Swiped;
                if (dx < 0) {
                    if (onSwipeLeft) onSwipeLeft();
                } else {
                    if (onSwipeRight) onSwipeRight();
                }
            } else if (now - touchStartMs >= TOUCH_LONG_PRESS_MS) {
                gesture = GestureState::LongPressed;
                if (onLongPress) onLongPress();
            }
        }
    } else {
        if (gesture == GestureState::Touching) {
            const int absDx = abs(lastX - startX);
            const int absDy = abs(lastY - startY);
            if (absDx < TOUCH_SWIPE_THRESHOLD_PX && absDy < TOUCH_SWIPE_THRESHOLD_PX &&
                now - touchStartMs < TOUCH_LONG_PRESS_MS) {
                if (onClick) onClick();
            }
        }
        gesture = GestureState::Idle;
    }
}

void Button::attachClick(const OnClickEventHandler &newFunction) {
    onClick = newFunction;
}

void Button::attachLongPressStart(const OnClickEventHandler &newFunction) {
    onLongPress = newFunction;
}

void Button::attachSwipeLeft(const OnClickEventHandler &newFunction) {
    onSwipeLeft = newFunction;
}

void Button::attachSwipeRight(const OnClickEventHandler &newFunction) {
    onSwipeRight = newFunction;
}

void Button::begin() {
    touch->begin();
    gesture = GestureState::Idle;
}

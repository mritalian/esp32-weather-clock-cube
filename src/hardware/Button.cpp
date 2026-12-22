#include "Button.h"

#include <Arduino.h>
#define BUTTON2_HAS_STD_FUNCTION
#include <Button2.h>

#include "FT6336U.h"

Button::Button() : button2(new Button2()),
                   touch(new FT6336U(TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_INT)) {
    onClick = [] {};
    onLongPress = [] {};
}

Button::~Button() {
    delete button2;
    delete touch;
}

void Button::tick() {
    // Freenove FNK0104S has a capacitive touch panel (FT6336U) instead of an
    // ESP32 touch-sensor pad. Any touch acts as a virtual button press.
    const auto tp = touch->scan();
    buttonState = tp.touch_count > 0 ? LOW : HIGH;
    button2->loop();
}

// save function for click event
void Button::attachClick(const OnClickEventHandler &newFunction) {
    onClick = newFunction;
}

void Button::attachLongPressStart(const OnClickEventHandler &newFunction) {
    onLongPress = newFunction;
}

void Button::begin() {
    touch->begin();
    buttonState = HIGH;
    button2->setButtonStateFunction([this] { return buttonState; });
    button2->setClickHandler([this](Button2 &) { if (onClick != nullptr) onClick(); });
    button2->setLongClickTime(TOUCH_LONG_PRESS_MS);
    button2->setLongClickDetectedHandler([this](Button2 &) { if (onLongPress != nullptr) onLongPress(); });
    button2->begin(BTN_VIRTUAL_PIN);
}

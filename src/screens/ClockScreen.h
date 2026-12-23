#ifndef CLOCKSCREEN_H
#define CLOCKSCREEN_H

#include <WString.h>
#include <time.h>

#include "Screen.h"

class ClockScreen final : public Screen {
public:
    ClockScreen();
    void update() override;

private:
    lv_obj_t *city_label = nullptr;
    lv_obj_t *date_label = nullptr;
    lv_obj_t *hours_label = nullptr;
    lv_obj_t *minutes_label = nullptr;
    lv_obj_t *condition_pill = nullptr;
    lv_obj_t *condition_label = nullptr;
    lv_obj_t *weather_icon = nullptr;
    lv_obj_t *temp_label = nullptr;
    lv_obj_t *humidity_label = nullptr;
    lv_obj_t *feels_label = nullptr;
    lv_obj_t *wind_label = nullptr;
    lv_obj_t *temp_min_label = nullptr;
    lv_obj_t *temp_max_label = nullptr;
    lv_obj_t *pressure_label = nullptr;

    String lastDrawnWeatherIcon;
    time_t lastUpdateSecond = 0;
};

#endif //CLOCKSCREEN_H

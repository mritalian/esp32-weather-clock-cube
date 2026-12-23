#include "ClockScreen.h"

#include <gui.h>
#include <time.h>
#include <cmath>
#include <cstdio>

#include "Settings.h"

namespace {
const char *daysShort[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
const char *monthsShort[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

struct ConditionStyle {
    String text;
    uint32_t fg;
    uint32_t bg;
};

String capitalizeFirst(const String &input) {
    String out = input;
    if (out.length() > 0 && out[0] >= 'a' && out[0] <= 'z') {
        out[0] = static_cast<char>(out[0] - 'a' + 'A');
    }
    return out;
}

ConditionStyle conditionStyleFor(const String &icon, const String &description) {
    const String code = icon.substring(0, 2);
    ConditionStyle style{"Weather", 0xCBD5E1, 0x1B2430};

    if (code == "01") {
        style = {"Clear", 0xFFD166, 0x2A2100};
    } else if (code == "02") {
        style = {"Partly Cloudy", 0xBFDBFE, 0x16283D};
    } else if (code == "03") {
        style = {"Scattered Clouds", 0xCBD5E1, 0x1B2430};
    } else if (code == "04") {
        style = {"Overcast", 0xCBD5E1, 0x1B2430};
    } else if (code == "09") {
        style = {"Showers", 0x7DD3FC, 0x0C2A3E};
    } else if (code == "10") {
        style = {"Rain", 0x7DD3FC, 0x0C2A3E};
    } else if (code == "11") {
        style = {"Thunderstorm", 0xFDE047, 0x2C2100};
    } else if (code == "13") {
        style = {"Snow", 0xBAE6FD, 0x123244};
    } else if (code == "50") {
        style = {"Mist", 0xCBD5E1, 0x1F2937};
    }

    if (description.length() > 0) {
        style.text = capitalizeFirst(description);
    }
    return style;
}
}

ClockScreen::ClockScreen() {
    _screen = clock_screen_create();
    lv_obj_set_style_bg_color(_screen, lv_color_hex(0x000000), LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(_screen, LV_OPA_COVER, LV_STATE_DEFAULT);

    city_label = lv_obj_find_by_name(_screen, "city");
    date_label = lv_obj_find_by_name(_screen, "date");
    hours_label = lv_obj_find_by_name(_screen, "time_hours");
    minutes_label = lv_obj_find_by_name(_screen, "time_minutes");
    condition_pill = lv_obj_find_by_name(_screen, "condition_pill");
    condition_label = lv_obj_find_by_name(_screen, "condition");
    weather_icon = lv_obj_find_by_name(_screen, "weather_icon");
    temp_label = lv_obj_find_by_name(_screen, "temperature");
    humidity_label = lv_obj_find_by_name(_screen, "humidity");
    feels_label = lv_obj_find_by_name(_screen, "feels");
    wind_label = lv_obj_find_by_name(_screen, "wind");
    temp_min_label = lv_obj_find_by_name(_screen, "min_temperature");
    temp_max_label = lv_obj_find_by_name(_screen, "max_temperature");
    pressure_label = lv_obj_find_by_name(_screen, "pressure");

    update();
}

void ClockScreen::update() {
    const time_t now = time(nullptr);
    if (now == lastUpdateSecond) {
        return;
    }
    lastUpdateSecond = now;

    const tm *tm_info = localtime(&now);
    if (!tm_info) {
        return;
    }

    // Header: city + date
    lv_label_set_text(city_label, Settings::instance().weatherCity.load().c_str());

    char dateBuffer[24];
    snprintf(dateBuffer, sizeof(dateBuffer), "%s %d %s",
             daysShort[tm_info->tm_wday], tm_info->tm_mday, monthsShort[tm_info->tm_mon]);
    lv_label_set_text(date_label, dateBuffer);

    // Time
    char timeBuffer[8];
    strftime(timeBuffer, sizeof(timeBuffer), "%H", tm_info);
    lv_label_set_text(hours_label, timeBuffer);
    strftime(timeBuffer, sizeof(timeBuffer), ":%M", tm_info);
    lv_label_set_text(minutes_label, timeBuffer);

    auto &settings = Settings::instance();

    // Weather condition + hero icon
    const String icon = settings.weatherIcon.load();
    const String iconName = icon.isEmpty() ? String("04d") : icon;
    const String description = settings.weatherDesc.load();
    const ConditionStyle cond = conditionStyleFor(iconName, description);
    lv_label_set_text(condition_label, cond.text.c_str());
    lv_obj_set_style_bg_color(condition_pill, lv_color_hex(cond.bg), 0);
    lv_obj_set_style_text_color(condition_label, lv_color_hex(cond.fg), 0);

    if (iconName != lastDrawnWeatherIcon) {
        const String path = "S:/icons/" + iconName + ".jpg";
        lv_image_set_src(weather_icon, path.c_str());
        lastDrawnWeatherIcon = iconName;
    }

    const String tempValue = String(settings.weatherTempDay.load(), 1);
    lv_label_set_text_fmt(temp_label, "%s°", tempValue.c_str());

    const String humidityValue = String(static_cast<int>(settings.weatherHumidity.load()));
    lv_label_set_text_fmt(humidity_label, "%s%%", humidityValue.c_str());

    const String feelsValue = String(settings.weatherFeels.load(), 1);
    lv_label_set_text_fmt(feels_label, "%s°", feelsValue.c_str());

    const int wind = static_cast<int>(lroundf(settings.weatherWind.load()));
    lv_label_set_text_fmt(wind_label, "%d", wind);

    const String tempMinValue = String(settings.weatherTempMin.load(), 1);
    lv_label_set_text_fmt(temp_min_label, "%s°", tempMinValue.c_str());

    const String tempMaxValue = String(settings.weatherTempMax.load(), 1);
    lv_label_set_text_fmt(temp_max_label, "%s°", tempMaxValue.c_str());

    const int pressure = settings.weatherPress.load();
    lv_label_set_text_fmt(pressure_label, "%d", pressure);
}

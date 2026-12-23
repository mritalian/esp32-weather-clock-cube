/**
 * @file clock_screen_gen.c
 * @brief Clock + weather dashboard layout for Freenove FNK0104S 320x480 display.
 */

/*********************
 *      INCLUDES
 *********************/

#include "clock_screen_gen.h"
#include "gui.h"

/**********************
 *   STATIC PROTOTYPES
 **********************/

static lv_obj_t * make_label(lv_obj_t * parent, const char * name, int32_t x, int32_t y,
                             int32_t width, const lv_font_t * font, uint32_t color, const char * text);
static lv_obj_t * make_divider(lv_obj_t * parent, int32_t x, int32_t y);
static void make_stat_column(lv_obj_t * parent, int32_t center_x, int32_t label_y, int32_t value_y,
                             const char * label_name, const char * label_text,
                             const char * value_name, const char * value_text, uint32_t value_color);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * clock_screen_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");

    lv_obj_t * screen = lv_obj_create(NULL);
    lv_obj_set_width(screen, lv_pct(100));
    lv_obj_set_height(screen, lv_pct(100));
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(screen, 0, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_flag(screen, LV_OBJ_FLAG_SCROLLABLE, false);
    lv_obj_set_name(screen, "clock_screen");

    /* Header: city (left, amber) + date (right, muted) */
    lv_obj_t * city = lv_label_create(screen);
    lv_obj_set_name(city, "city");
    lv_obj_set_width(city, 150);
    lv_label_set_long_mode(city, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_text(city, "Montreal");
    lv_obj_set_style_text_font(city, montserrat_semibold_22_c_array, 0);
    lv_obj_set_style_text_color(city, lv_color_hex(0xFFB300), 0);
    lv_obj_set_pos(city, 18, 14);

    lv_obj_t * date = lv_label_create(screen);
    lv_obj_set_name(date, "date");
    lv_obj_set_width(date, 130);
    lv_label_set_text(date, "Mon 22 Dec");
    lv_obj_set_style_text_font(date, montserrat_semibold_20_c_array, 0);
    lv_obj_set_style_text_color(date, lv_color_hex(0xCBD5E1), 0);
    lv_obj_set_style_text_align(date, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_pos(date, 172, 15);

    /* Big split-colour clock (hours white, :minutes amber), centred as one label */
    lv_obj_t * time = lv_label_create(screen);
    lv_obj_set_name(time, "time");
    lv_obj_set_width(time, lv_pct(100));
    lv_obj_set_style_text_align(time, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(time, montserrat_bold_96_c_array, 0);
    lv_label_set_recolor(time, true);
    lv_label_set_text(time, "#FFFFFF 00##FFB300 :00#");
    lv_obj_set_pos(time, 0, 44);

    /* Condition pill + live seconds badge */
    lv_obj_t * condition_pill = lv_obj_create(screen);
    lv_obj_set_name(condition_pill, "condition_pill");
    lv_obj_set_size(condition_pill, 230, 34);
    lv_obj_set_pos(condition_pill, 18, 140);
    lv_obj_set_style_bg_color(condition_pill, lv_color_hex(0x1B2430), 0);
    lv_obj_set_style_bg_opa(condition_pill, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(condition_pill, 0, 0);
    lv_obj_set_style_radius(condition_pill, 17, 0);
    lv_obj_set_style_pad_all(condition_pill, 0, 0);
    lv_obj_set_flag(condition_pill, LV_OBJ_FLAG_SCROLLABLE, false);

    lv_obj_t * condition = lv_label_create(condition_pill);
    lv_obj_set_name(condition, "condition");
    lv_obj_set_width(condition, 210);
    lv_label_set_long_mode(condition, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_text(condition, "Weather");
    lv_obj_set_style_text_font(condition, montserrat_semibold_20_c_array, 0);
    lv_obj_set_style_text_color(condition, lv_color_hex(0xCBD5E1), 0);
    lv_obj_set_style_text_align(condition, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(condition, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t * seconds_pill = lv_obj_create(screen);
    lv_obj_set_name(seconds_pill, "seconds_pill");
    lv_obj_set_size(seconds_pill, 46, 34);
    lv_obj_set_pos(seconds_pill, 256, 140);
    lv_obj_set_style_bg_color(seconds_pill, lv_color_hex(0x12301E), 0);
    lv_obj_set_style_bg_opa(seconds_pill, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(seconds_pill, 0, 0);
    lv_obj_set_style_radius(seconds_pill, 17, 0);
    lv_obj_set_style_pad_all(seconds_pill, 0, 0);
    lv_obj_set_flag(seconds_pill, LV_OBJ_FLAG_SCROLLABLE, false);

    lv_obj_t * seconds = lv_label_create(seconds_pill);
    lv_obj_set_name(seconds, "seconds");
    lv_obj_set_width(seconds, 46);
    lv_label_set_text(seconds, "00");
    lv_obj_set_style_text_font(seconds, montserrat_bold_28_c_array, 0);
    lv_obj_set_style_text_color(seconds, lv_color_hex(0x86EFAC), 0);
    lv_obj_set_style_text_align(seconds, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(seconds, LV_ALIGN_CENTER, 0, 0);

    /* Hero: crisp weather icon on the left, big temperature right-aligned */
    lv_obj_t * weather_icon = lv_image_create(screen);
    lv_obj_set_name(weather_icon, "weather_icon");
    lv_obj_set_size(weather_icon, 128, 128);
    lv_image_set_inner_align(weather_icon, LV_IMAGE_ALIGN_CENTER);
    lv_image_set_src(weather_icon, "S:/icons/04d.jpg");
    lv_obj_set_pos(weather_icon, 20, 188);

    lv_obj_t * temperature = lv_label_create(screen);
    lv_obj_set_name(temperature, "temperature");
    lv_label_set_text(temperature, "0.0°");
    lv_obj_set_style_text_font(temperature, montserrat_bold_56_c_array, 0);
    lv_obj_set_style_text_color(temperature, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(temperature, LV_ALIGN_TOP_RIGHT, -20, 225);

    /* Stats row 1: humidity / feels-like / wind */
    make_stat_column(screen, 53, 332, 350, "humidity_label", "HUMIDITY", "humidity", "0%", 0x4FC3F7);
    make_stat_column(screen, 160, 332, 350, "feels_label", "FEELS LIKE", "feels", "0.0°", 0xFFFFFF);
    make_stat_column(screen, 267, 332, 350, "wind_label", "WIND KM/H", "wind", "0", 0xFFFFFF);
    make_divider(screen, 107, 336);
    make_divider(screen, 213, 336);

    /* Stats row 2: daily min / max / pressure */
    make_stat_column(screen, 53, 396, 414, "min_label", "MIN", "min_temperature", "0.0°", 0xFFFFFF);
    make_stat_column(screen, 160, 396, 414, "max_label", "MAX", "max_temperature", "0.0°", 0xFFFFFF);
    make_stat_column(screen, 267, 396, 414, "pressure_label", "PRESSURE", "pressure", "0", 0xFFFFFF);
    make_divider(screen, 107, 400);
    make_divider(screen, 213, 400);

    LV_TRACE_OBJ_CREATE("finished");

    return screen;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static lv_obj_t * make_label(lv_obj_t * parent, const char * name, const int32_t x, const int32_t y,
                             const int32_t width, const lv_font_t * font, const uint32_t color, const char * text)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_obj_set_name(label, name);
    lv_obj_set_width(label, width);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_label_set_text(label, text);
    lv_obj_set_pos(label, x, y);
    return label;
}

static lv_obj_t * make_divider(lv_obj_t * parent, const int32_t x, const int32_t y)
{
    lv_obj_t * divider = lv_obj_create(parent);
    lv_obj_set_pos(divider, x, y);
    lv_obj_set_size(divider, 1, 40);
    lv_obj_set_style_bg_color(divider, lv_color_hex(0x1F2937), 0);
    lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(divider, 0, 0);
    lv_obj_set_style_radius(divider, 0, 0);
    lv_obj_set_style_pad_all(divider, 0, 0);
    lv_obj_set_flag(divider, LV_OBJ_FLAG_SCROLLABLE, false);
    return divider;
}

static void make_stat_column(lv_obj_t * parent, const int32_t center_x, const int32_t label_y,
                             const int32_t value_y, const char * label_name, const char * label_text,
                             const char * value_name, const char * value_text, const uint32_t value_color)
{
    make_label(parent, label_name, center_x - 50, label_y, 100, montserrat_semibold_14_c_array, 0x8A94A6, label_text);
    make_label(parent, value_name, center_x - 50, value_y, 100, montserrat_bold_28_c_array, value_color, value_text);
}

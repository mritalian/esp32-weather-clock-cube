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
 *   STATIC HELPERS
 **********************/

static lv_obj_t * make_transparent_container(lv_obj_t * parent)
{
    lv_obj_t * obj = lv_obj_create(parent);
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_flag(obj, LV_OBJ_FLAG_SCROLLABLE, false);
    return obj;
}

static lv_obj_t * make_stat_label(lv_obj_t * parent, const char * name, const char * text)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_obj_set_name(label, name);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, montserrat_semibold_14_c_array, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x8A94A6), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    return label;
}

static lv_obj_t * make_stat_value(lv_obj_t * parent, const char * name, const char * text, uint32_t color)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_obj_set_name(label, name);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, montserrat_bold_28_c_array, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    return label;
}

static lv_obj_t * make_stat_cell(lv_obj_t * row, const char * label_name, const char * label_text,
                                 const char * value_name, const char * value_text, uint32_t value_color)
{
    lv_obj_t * cell = make_transparent_container(row);
    lv_obj_set_size(cell, 106, lv_pct(100));
    lv_obj_set_flex_flow(cell, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_flex_main_place(cell, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_flex_cross_place(cell, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_row(cell, 2, 0);
    make_stat_label(cell, label_name, label_text);
    make_stat_value(cell, value_name, value_text, value_color);
    return cell;
}

static lv_obj_t * make_stats_row(lv_obj_t * parent, int32_t y)
{
    lv_obj_t * row = make_transparent_container(parent);
    lv_obj_set_pos(row, 0, y);
    lv_obj_set_size(row, lv_pct(100), 50);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_flex_main_place(row, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_flex_cross_place(row, LV_FLEX_ALIGN_CENTER, 0);
    return row;
}

static lv_obj_t * make_stat_divider(lv_obj_t * parent, int32_t x, int32_t y)
{
    lv_obj_t * divider = lv_obj_create(parent);
    lv_obj_set_pos(divider, x, y);
    lv_obj_set_size(divider, 1, 38);
    lv_obj_set_style_bg_color(divider, lv_color_hex(0x1F2937), 0);
    lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(divider, 0, 0);
    lv_obj_set_style_radius(divider, 0, 0);
    lv_obj_set_style_pad_all(divider, 0, 0);
    lv_obj_set_flag(divider, LV_OBJ_FLAG_SCROLLABLE, false);
    return divider;
}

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
    lv_obj_align(city, LV_ALIGN_TOP_LEFT, 18, 14);

    lv_obj_t * date = lv_label_create(screen);
    lv_obj_set_name(date, "date");
    lv_obj_set_width(date, 130);
    lv_label_set_text(date, "Mon 22 Dec");
    lv_obj_set_style_text_font(date, montserrat_semibold_20_c_array, 0);
    lv_obj_set_style_text_color(date, lv_color_hex(0xCBD5E1), 0);
    lv_obj_set_style_text_align(date, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_align(date, LV_ALIGN_TOP_RIGHT, -18, 15);

    /* Big split-colour clock (HH white, :MM amber) */
    lv_obj_t * time_row = make_transparent_container(screen);
    lv_obj_set_name(time_row, "time_row");
    lv_obj_set_size(time_row, lv_pct(100), 72);
    lv_obj_align(time_row, LV_ALIGN_TOP_MID, 0, 44);
    lv_obj_set_flex_flow(time_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_flex_main_place(time_row, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_flex_cross_place(time_row, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_column(time_row, 0, 0);

    lv_obj_t * time_hours = lv_label_create(time_row);
    lv_obj_set_name(time_hours, "time_hours");
    lv_label_set_text(time_hours, "00");
    lv_obj_set_style_text_font(time_hours, montserrat_bold_96_c_array, 0);
    lv_obj_set_style_text_color(time_hours, lv_color_hex(0xFFFFFF), 0);

    lv_obj_t * time_minutes = lv_label_create(time_row);
    lv_obj_set_name(time_minutes, "time_minutes");
    lv_label_set_text(time_minutes, ":00");
    lv_obj_set_style_text_font(time_minutes, montserrat_bold_96_c_array, 0);
    lv_obj_set_style_text_color(time_minutes, lv_color_hex(0xFFB300), 0);

    /* Condition pill */
    lv_obj_t * condition_pill = lv_obj_create(screen);
    lv_obj_set_name(condition_pill, "condition_pill");
    lv_obj_set_size(condition_pill, 284, 34);
    lv_obj_align(condition_pill, LV_ALIGN_TOP_MID, 0, 140);
    lv_obj_set_style_bg_color(condition_pill, lv_color_hex(0x1B2430), 0);
    lv_obj_set_style_bg_opa(condition_pill, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(condition_pill, 0, 0);
    lv_obj_set_style_radius(condition_pill, 17, 0);
    lv_obj_set_style_pad_all(condition_pill, 0, 0);
    lv_obj_set_flag(condition_pill, LV_OBJ_FLAG_SCROLLABLE, false);

    lv_obj_t * condition = lv_label_create(condition_pill);
    lv_obj_set_name(condition, "condition");
    lv_obj_set_width(condition, 264);
    lv_label_set_long_mode(condition, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_text(condition, "Weather");
    lv_obj_set_style_text_font(condition, montserrat_semibold_20_c_array, 0);
    lv_obj_set_style_text_color(condition, lv_color_hex(0xCBD5E1), 0);
    lv_obj_set_style_text_align(condition, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(condition);

    /* Hero row: crisp weather icon + big current temperature */
    lv_obj_t * weather_row = make_transparent_container(screen);
    lv_obj_set_name(weather_row, "weather_row");
    lv_obj_set_size(weather_row, lv_pct(100), 136);
    lv_obj_align(weather_row, LV_ALIGN_TOP_MID, 0, 184);
    lv_obj_set_style_pad_left(weather_row, 20, 0);
    lv_obj_set_style_pad_right(weather_row, 20, 0);
    lv_obj_set_flex_flow(weather_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_flex_main_place(weather_row, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
    lv_obj_set_style_flex_cross_place(weather_row, LV_FLEX_ALIGN_CENTER, 0);

    lv_obj_t * weather_icon = lv_image_create(weather_row);
    lv_obj_set_name(weather_icon, "weather_icon");
    lv_obj_set_size(weather_icon, 128, 128);
    lv_image_set_inner_align(weather_icon, LV_IMAGE_ALIGN_CENTER);
    lv_image_set_src(weather_icon, "S:/icons/04d.jpg");

    lv_obj_t * temperature = lv_label_create(weather_row);
    lv_obj_set_name(temperature, "temperature");
    lv_label_set_text(temperature, "0.0°");
    lv_obj_set_style_text_font(temperature, montserrat_bold_56_c_array, 0);
    lv_obj_set_style_text_color(temperature, lv_color_hex(0xFFFFFF), 0);

    /* Stats row 1: humidity / feels-like / wind */
    lv_obj_t * stats1 = make_stats_row(screen, 330);
    lv_obj_set_name(stats1, "stats_row_1");
    make_stat_cell(stats1, "humidity_label", "HUMIDITY", "humidity", "0%", 0x4FC3F7);
    make_stat_cell(stats1, "feels_label", "FEELS LIKE", "feels", "0.0°", 0xFFFFFF);
    make_stat_cell(stats1, "wind_label", "WIND KM/H", "wind", "0", 0xFFFFFF);
    make_stat_divider(screen, 107, 336);
    make_stat_divider(screen, 213, 336);

    /* Stats row 2: daily min / max / pressure */
    lv_obj_t * stats2 = make_stats_row(screen, 394);
    lv_obj_set_name(stats2, "stats_row_2");
    make_stat_cell(stats2, "min_label", "MIN", "min_temperature", "0.0°", 0xFFFFFF);
    make_stat_cell(stats2, "max_label", "MAX", "max_temperature", "0.0°", 0xFFFFFF);
    make_stat_cell(stats2, "pressure_label", "PRESSURE", "pressure", "0", 0xFFFFFF);
    make_stat_divider(screen, 107, 400);
    make_stat_divider(screen, 213, 400);

    LV_TRACE_OBJ_CREATE("finished");

    return screen;
}

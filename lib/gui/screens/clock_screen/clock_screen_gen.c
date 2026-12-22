/**
 * @file clock_screen_gen.c
 * @brief Clock + weather screen layout for Freenove FNK0104S 320x480 display.
 */

/*********************
 *      INCLUDES
 *********************/

#include "clock_screen_gen.h"
#include "gui.h"

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * clock_screen_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t root;
    static lv_style_t label_weather;
    static bool style_inited = false;

    if (!style_inited) {
        lv_style_init(&root);
        lv_style_set_pad_all(&root, 0);
        lv_style_set_border_width(&root, 0);
        lv_style_set_layout(&root, LV_LAYOUT_FLEX);
        lv_style_set_flex_flow(&root, LV_FLEX_FLOW_COLUMN);
        lv_style_set_pad_row(&root, 0);

        lv_style_init(&label_weather);
        lv_style_set_text_color(&label_weather, lv_color_hex(0xFFFFFF));
        lv_style_set_text_font(&label_weather, montserrat_48_c_array);
        lv_style_set_text_align(&label_weather, LV_TEXT_ALIGN_CENTER);

        style_inited = true;
    }

    lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
    lv_obj_set_width(lv_obj_0, lv_pct(100));
    lv_obj_set_height(lv_obj_0, lv_pct(100));
    lv_obj_set_style_bg_color(lv_obj_0, lv_color_hex(0x000000), 0);
    lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
    lv_obj_add_style(lv_obj_0, &root, 0);

    lv_obj_t * column_0 = column_create(lv_obj_0);
    lv_obj_set_width(column_0, lv_pct(100));
    lv_obj_set_height(column_0, lv_pct(100));
    lv_obj_set_style_pad_all(column_0, 16, 0);
    lv_obj_set_style_pad_row(column_0, 20, 0);
    lv_obj_set_flex_flow(column_0, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_flex_main_place(column_0, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_flex_cross_place(column_0, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_flag(column_0, LV_OBJ_FLAG_SCROLLABLE, false);

    lv_obj_t * date = lv_label_create(column_0);
    lv_obj_set_name(date, "date");
    lv_obj_set_width(date, lv_pct(100));
    lv_label_set_text(date, "Mon 1 Jan.");
    lv_obj_set_style_text_font(date, montserrat_32_c_array, 0);
    lv_obj_add_style(date, &label_white_center, 0);

    lv_obj_t * time = lv_label_create(column_0);
    lv_obj_set_name(time, "time");
    lv_obj_set_width(time, lv_pct(100));
    lv_label_set_text(time, "00:00:00");
    lv_obj_set_style_text_font(time, montserrat_60_c_array, 0);
    lv_obj_add_style(time, &label_white_center, 0);

    lv_obj_t * row_0 = row_create(column_0);
    lv_obj_set_width(row_0, lv_pct(100));
    lv_obj_set_flex_flow(row_0, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_flex_main_place(row_0, LV_FLEX_ALIGN_SPACE_EVENLY, 0);
    lv_obj_set_style_flex_cross_place(row_0, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_flag(row_0, LV_OBJ_FLAG_SCROLLABLE, false);

    lv_obj_t * temperature = lv_label_create(row_0);
    lv_obj_set_name(temperature, "temperature");
    lv_label_set_text(temperature, "21.5°C");
    lv_obj_add_style(temperature, &label_weather, 0);

    lv_obj_t * humidity = lv_label_create(row_0);
    lv_obj_set_name(humidity, "humidity");
    lv_label_set_text(humidity, "55%");
    lv_obj_add_style(humidity, &label_weather, 0);

    lv_obj_t * weather_icon = lv_image_create(column_0);
    lv_obj_set_name(weather_icon, "weather_icon");
    lv_obj_set_width(weather_icon, 140);
    lv_obj_set_height(weather_icon, 140);
    lv_image_set_inner_align(weather_icon, LV_IMAGE_ALIGN_CENTER);
    lv_image_set_src(weather_icon, img_weather_placeholder);

    lv_obj_t * row_1 = row_create(column_0);
    lv_obj_set_width(row_1, lv_pct(100));
    lv_obj_set_flex_flow(row_1, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_flex_main_place(row_1, LV_FLEX_ALIGN_SPACE_EVENLY, 0);
    lv_obj_set_style_flex_cross_place(row_1, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_column(row_1, 0, 0);
    lv_obj_set_flag(row_1, LV_OBJ_FLAG_SCROLLABLE, false);

    lv_obj_t * min_temperature = lv_label_create(row_1);
    lv_obj_set_name(min_temperature, "min_temperature");
    lv_label_set_text(min_temperature, "Min: -8.8°C");
    lv_obj_set_style_text_font(min_temperature, montserrat_24_c_array, 0);
    lv_obj_set_style_text_color(min_temperature, lv_color_hex(0xFFFFFF), 0);

    lv_obj_t * max_temperature = lv_label_create(row_1);
    lv_obj_set_name(max_temperature, "max_temperature");
    lv_label_set_text(max_temperature, "Max: 24.8°C");
    lv_obj_set_style_text_font(max_temperature, montserrat_24_c_array, 0);
    lv_obj_set_style_text_color(max_temperature, lv_color_hex(0xFFFFFF), 0);

    LV_TRACE_OBJ_CREATE("finished");

    lv_obj_set_name(lv_obj_0, "clock_screen");

    return lv_obj_0;
}

#include "ApModeScreen.h"

#include "Config.h"
#include "services/NetworkService.h"
#include "utils/Macros.h"

namespace {
constexpr int QR_BOX_SIZE = 216;
constexpr int QR_SIZE = 180;
}

ApModeScreen::ApModeScreen() {
    _screen = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(_screen, lv_color_hex(0x000000), LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(_screen, LV_OPA_COVER, LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(_screen, 0, LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(_screen, 0, LV_STATE_DEFAULT);

    lv_obj_t* title_label = lv_label_create(_screen);
    lv_label_set_text(title_label, "WiFi Setup");
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_28, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(title_label, lv_color_hex(0xFFFFFF), LV_STATE_DEFAULT);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 18);

    lv_obj_t* subtitle_label = lv_label_create(_screen);
    lv_label_set_text(subtitle_label, "Scan QR to connect");
    lv_obj_set_style_text_font(subtitle_label, &lv_font_montserrat_20, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(subtitle_label, lv_color_hex(0xBBBBBB), LV_STATE_DEFAULT);
    lv_obj_align(subtitle_label, LV_ALIGN_TOP_MID, 0, 54);

    const char* ssid = NetworkService::getApSsid();
    const String& password = NetworkService::getApPassword();
    const String qrPayload = String("WIFI:T:WPA;S:") + ssid + ";P:" + password + ";;";

    // White frame guarantees a scannable quiet zone around the QR code
    lv_obj_t* qr_container = lv_obj_create(_screen);
    lv_obj_set_size(qr_container, QR_BOX_SIZE, QR_BOX_SIZE);
    lv_obj_set_style_bg_color(qr_container, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(qr_container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(qr_container, 0, 0);
    lv_obj_set_style_radius(qr_container, 0, 0);
    lv_obj_set_style_pad_all(qr_container, 0, 0);
    lv_obj_set_flag(qr_container, LV_OBJ_FLAG_SCROLLABLE, false);
    lv_obj_align(qr_container, LV_ALIGN_TOP_MID, 0, 82);

    lv_obj_t* qr_code = lv_qrcode_create(qr_container);
    lv_qrcode_set_size(qr_code, QR_SIZE);
    lv_qrcode_set_dark_color(qr_code, lv_color_hex(0x000000));
    lv_qrcode_set_light_color(qr_code, lv_color_hex(0xFFFFFF));
    lv_qrcode_set_quiet_zone(qr_code, true);
    if (lv_qrcode_update(qr_code, qrPayload.c_str(), qrPayload.length()) != LV_RESULT_OK) {
        LOG_ERROR("Failed to generate WiFi setup QR code");
    }
    lv_obj_set_style_border_width(qr_code, 0, 0);
    lv_obj_set_style_pad_all(qr_code, 0, 0);
    lv_obj_center(qr_code);

    lv_obj_t* ssid_label = lv_label_create(_screen);
    lv_label_set_text_fmt(ssid_label, "WiFi: %s", ssid);
    lv_obj_set_style_text_font(ssid_label, &lv_font_montserrat_24, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ssid_label, lv_color_hex(0xFFFFFF), LV_STATE_DEFAULT);
    lv_obj_align(ssid_label, LV_ALIGN_TOP_MID, 0, 306);

    lv_obj_t* password_title_label = lv_label_create(_screen);
    lv_label_set_text(password_title_label, "Password:");
    lv_obj_set_style_text_font(password_title_label, &lv_font_montserrat_20, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(password_title_label, lv_color_hex(0xBBBBBB), LV_STATE_DEFAULT);
    lv_obj_align(password_title_label, LV_ALIGN_TOP_MID, 0, 340);

    lv_obj_t* password_label = lv_label_create(_screen);
    lv_label_set_text(password_label, password.c_str());
    lv_obj_set_style_text_font(password_label, &lv_font_montserrat_28, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(password_label, lv_color_hex(0xFFFFFF), LV_STATE_DEFAULT);
    lv_obj_align(password_label, LV_ALIGN_TOP_MID, 0, 364);

    String apIp = NetworkService::getApIpString();
    if (apIp.isEmpty() || apIp == "0.0.0.0") {
        apIp = "192.168.4.1";
    }

    lv_obj_t* ip_label = lv_label_create(_screen);
    lv_label_set_text_fmt(ip_label, "Then open http://%s", apIp.c_str());
    lv_obj_set_style_text_font(ip_label, &lv_font_montserrat_20, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ip_label, lv_color_hex(0xFFFFFF), LV_STATE_DEFAULT);
    lv_obj_align(ip_label, LV_ALIGN_TOP_MID, 0, 410);
}

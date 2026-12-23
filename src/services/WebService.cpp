//
// Created by tim on 24.09.25.
//

// ReSharper disable CppMemberFunctionMayBeStatic
#include "WebService.h"

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <SPIFFS.h>
#include <Update.h>

#include <algorithm>

#include "Config.h"
#include "Timezones.h"
#include "hardware/Backlight.h"
#include "hardware/Microphone.h"
#include "services/NetworkService.h"
#include "Settings.h"
#include "event/EventBus.h"
#include "event/Events.h"
#include "utils/AlbumStore.h"
#include "utils/Diagnostics.h"
#include "utils/Environment.h"
#include "utils/Macros.h"

using namespace ArduinoJson;

WebService::WebService() : Task(), server(new AsyncWebServer(80)) {
    server->serveStatic("/styles.css", SPIFFS, "/styles.css");
    server->serveStatic("/scripts.js", SPIFFS, "/scripts.js");
    server->serveStatic("/events", SPIFFS, "/events");
    server->serveStatic("/icons", SPIFFS, "/icons");

#define BIND_CB(method) std::bind(&WebService::method, this, std::placeholders::_1)
#define BIND_UPLOAD_CB(method) std::bind(&WebService::method, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6)
    server->on("/", HTTP_GET, BIND_CB(onRootRequest));
    server->on("/save", HTTP_POST, BIND_CB(onSaveRequest));
    server->on("/update", HTTP_GET, BIND_CB(onUpdateRequest));
    server->on("/update", HTTP_POST, BIND_CB(onUpdatePostRequest), BIND_UPLOAD_CB(onUpdatePostUpload));
    server->on("/delete_all", HTTP_GET, BIND_CB(onDeleteAllRequest));
    server->on("/show_image", HTTP_GET, BIND_CB(onShowImageRequest));
    server->on("/show_image", HTTP_POST, BIND_CB(onShowImagePostRequest), BIND_UPLOAD_CB(onShowImagePostUpload));
    server->on("/show_message", HTTP_GET, BIND_CB(onShowMessageRequest));
    server->on("/reboot", HTTP_GET, BIND_CB(onRebootRequest));
    server->on("/keepalive", HTTP_GET, BIND_CB(onKeepAliveRequest));
    server->on("/diag", HTTP_GET, BIND_CB(onDiagRequest));
    server->on("/album/list", HTTP_GET, BIND_CB(onAlbumListRequest));
    server->on("/album/get", HTTP_GET, BIND_CB(onAlbumGetRequest));
    server->on("/album/delete", HTTP_GET, BIND_CB(onAlbumDeleteRequest));
    server->on("/album/upload", HTTP_POST, BIND_CB(onAlbumUploadDone), BIND_UPLOAD_CB(onAlbumUploadFile));
    server->onNotFound(BIND_CB(onNotFoundRequest));
#undef BIND_UPLOAD_CB
#undef BIND_CB

    server->begin();
}

WebService::~WebService() {
    delete server;
}

[[noreturn]] void WebService::run()
{
    constexpr uint32_t uploadTimeout = 5000; // Discard ongoing uploads with no activity for 5 seconds

    for (;;) {
        // Clean up any abandoned uploads (e.g. client disconnected)
        for (auto it = uploadStates.begin(); it != uploadStates.end(); ) {
            if (millis() - it->second.lastActivityTime < uploadTimeout) {
                ++it;
                continue;
            }

            LOG_DEBUG("Abandoned upload for %s, cleaning up", it->first.c_str());
            if (it->second.buffer) {
                heap_caps_free(it->second.buffer);
            }
            it = uploadStates.erase(it);
        }
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}

void WebService::onRootRequest(AsyncWebServerRequest *request) {
    const auto config = &Settings::instance();

    File file = SPIFFS.open("/index.html", "r");
    if (!file) {
        request->send(500, "text/plain", "Could not open index.html\n");
        return;
    }
    String html = file.readString();
    file.close();

    // Fill HTML placeholders
    html.replace("{{ssid}}", htmlEscape(config->ssid.load()));
    html.replace("{{pwd}}", htmlEscape(config->pwd.load()));
    html.replace("{{sec}}", String(config->displayDuration));
    html.replace("{{weatherApiKeyPlaceholder}}", config->weatherApiKey.load() != "" ? "Saved (leave blank to keep)" : "Enter API key");
    html.replace("{{weatherCity}}", htmlEscape(config->weatherCity.load()));
    html.replace("{{timezoneOptions}}", buildTimezoneOptions(config->timezone.load()));
    html.replace("{{brightness}}", String(config->brightness));
    html.replace("{{nightEnabledChecked}}", config->nightEnabled.load() != 0 ? "checked" : "");
    html.replace("{{nightStartOptions}}", buildHourOptions(config->nightStart.load()));
    html.replace("{{nightEndOptions}}", buildHourOptions(config->nightEnd.load()));
    html.replace("{{nightBright}}", String(config->nightBright.load()));
    html.replace("{{soundEnabledChecked}}", config->soundEnabled.load() != 0 ? "checked" : "");
    html.replace("{{soundBright}}", String(config->soundBright.load()));
    html.replace("{{micSens}}", String(config->micSens.load()));
    html.replace("{{totalBytes}}", String(SPIFFS.totalBytes() / 1024));
    html.replace("{{usedBytes}}", String(SPIFFS.usedBytes() / 1024));
    html.replace("{{freeBytes}}", String((SPIFFS.totalBytes() - SPIFFS.usedBytes()) / 1024));
    html.replace("{{imagesList}}", getImagesList());

    AsyncWebServerResponse *response = request->beginResponse(200, "text/html", html);
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Expires", "-1");
    request->send(response);
}

void WebService::onNotFoundRequest(AsyncWebServerRequest *request) const {
    // Captive portal: while the setup AP is active, redirect any unknown HTTP request
    // (including OS connectivity probes whose DNS was hijacked to the AP IP) to the web UI.
    if (NetworkService::isInApMode() && request->method() == HTTP_GET) {
        String apIp = NetworkService::getApIpString();
        if (apIp.isEmpty() || apIp == "0.0.0.0") {
            apIp = "192.168.4.1";
        }
        AsyncWebServerResponse *response = request->beginResponse(302);
        response->addHeader("Location", "http://" + apIp + "/");
        response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
        response->addHeader("Pragma", "no-cache");
        response->addHeader("Expires", "-1");
        request->send(response);
        return;
    }
    request->send(404, "text/plain", "Not found\n");
}

void WebService::onSaveRequest(AsyncWebServerRequest *request) const {
    // Safe integer fetch helper
    // Enforces min/max ranges and uses default if out of range or not present
    auto getIntParam = [](const AsyncWebServerRequest *req, const char *name,
                          const int def, const int min = INT32_MIN, const int max = INT32_MAX) -> int {
        if (req->getParam(name, true)) {
            const String v = req->getParam(name, true)->value();
            if (v.length() > 0) {
                const int value = v.toInt();
                if (value >= min && value <= max)
                    return value;
            }
        }
        return def;
    };

    auto *settings = &Settings::instance();

    if (request->hasParam("ssid", true)) {
        settings->ssid = request->getParam("ssid", true)->value();
    }
    // The password field always contains the real saved password (masked in the
    // browser until "Show WiFi password" is checked), so save it verbatim.
    if (request->hasParam("pwd", true)) {
        settings->pwd = request->getParam("pwd", true)->value();
    }

    settings->displayDuration = getIntParam(request, "sec", 30, 1);

    // Weather API key is never echoed back to the browser; leave blank to keep it.
    if (request->hasParam("weatherApiKey", true)) {
        const String newApiKey = request->getParam("weatherApiKey", true)->value();
        if (!newApiKey.isEmpty()) {
            settings->weatherApiKey = newApiKey;
        }
    }

    if (request->hasParam("weatherCity", true)) {
        settings->weatherCity = request->getParam("weatherCity", true)->value();
    }

    auto oldTimezone = settings->timezone.load();
    auto oldBrightness = settings->brightness.load();
    if (request->hasParam("timezoneName", true)) {
        settings->timezone = request->getParam("timezoneName", true)->value();
    }
    settings->brightness = getIntParam(request, "brightness", 0, 0, 255);

    // Night brightness + microphone sound boost
    settings->nightEnabled = request->hasParam("nightEnabled", true) ? 1 : 0;
    settings->nightStart = getIntParam(request, "nightStart", settings->nightStart.load(), 0, 23);
    settings->nightEnd = getIntParam(request, "nightEnd", settings->nightEnd.load(), 0, 23);
    settings->nightBright = getIntParam(request, "nightBright", settings->nightBright.load(), 0, 255);
    settings->soundEnabled = request->hasParam("soundEnabled", true) ? 1 : 0;
    settings->soundBright = getIntParam(request, "soundBright", settings->soundBright.load(), 0, 255);
    settings->micSens = getIntParam(request, "micSens", settings->micSens.load(), 0, 100);

    if (oldTimezone != settings->timezone.load()) {
        // Timezone changed, update system timezone
        Environment::setTimezone(settings->timezone);
    }

    if (oldBrightness != settings->brightness.load()) {
        EventBus::instance().publish<CFG_BrightnessUpdatedEvent>(settings->brightness.load());
    }

    LOG_DEBUG("Settings saved");
    Settings::instance().save();

    String cacheBuster = "/?v=" + String(millis());
    request->redirect(cacheBuster);
}

void WebService::onUpdateRequest(AsyncWebServerRequest *request) {
    File file = SPIFFS.open("/update.html", "r");
    if (!file) {
        request->send(500, "text/plain", "Could not open update.html\n");
        return;
    }
    const String html = file.readString();
    file.close();
    request->send(200, "text/html", html);
}

void WebService::onUpdatePostRequest(AsyncWebServerRequest *request) {
    const bool ok = !Update.hasError();
    request->send(200, "text/plain", ok ? "Update completed. Restarting...\n" : "Update failed!\n");
    if (ok) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        ESP.restart();
    }
}

void WebService::onUpdatePostUpload(AsyncWebServerRequest *request, const String &filename, const size_t index,
                                uint8_t *data,
                                const size_t len, const bool final) {
    if (index == 0U) {
        Update.begin();
    }
    if (!Update.hasError()) {
        Update.write(data, len);
    }
    if (final) {
        Update.end(true);
    }
}

void WebService::onDeleteAllRequest(AsyncWebServerRequest *request) {
    int deleted = 0;
    File root = SPIFFS.open("/events");
    if (!root || !root.isDirectory()) {
        request->send(500, "text/plain", "Could not open /events\n");
        return;
    }
    File file = root.openNextFile();
    while (file) {
        String fname = file.name();
        if (fname.endsWith(".jpg")) {
            if (!fname.startsWith("/")) {
                fname = "/events/" + fname;
            }
            if (SPIFFS.exists(fname) && SPIFFS.remove(fname)) {
                deleted++;
            }
        }
        file = root.openNextFile();
    }
    root.close();
    request->send(200, "text/plain", "Deleted: " + String(deleted) + " images\n");
    request->redirect("/?v=" + String(millis())); // Cache buster
}

void WebService::onShowImageRequest(AsyncWebServerRequest *request) {
    if (request->hasParam("url")) {
        const String url = request->getParam("url")->value();
        EventBus::instance().publish<API_ShowImageFromUrlEvent>(url);
        request->send(200, "text/plain", "Image will be shown on display!\n");
    } else {
        request->send(400, "text/plain", "Missing url parameter\n");
    }
}

void WebService::onShowImagePostRequest(AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "Uploaded\n");
}

String findFreeFileSlot() {
    for (int i = 1; i <= 3; i++) {
        String path = "/events/uploaded_" + String(i) + ".jpg";
        if (!SPIFFS.exists(path)) {
            return path;
        }
    }

    LOG_WARN("No free upload slots, overwriting uploaded_1.jpg");
    SPIFFS.remove("/events/uploaded_1.jpg");
    return "/events/uploaded_1.jpg";
}

void WebService::printImageUploadStates() {
    LOG_DEBUG("Current upload states:");
    for (const auto &[filename, state] : uploadStates) {
        LOG_DEBUG(" - %s: %u bytes, offset %u, last activity %llu ms ago", filename.c_str(), state.size, state.offset,
                  millis() - state.lastActivityTime);
    }
}

void WebService::onShowImagePostUpload(AsyncWebServerRequest *request, const String &filename, const size_t index,
                                   uint8_t *data, const size_t len, const bool final) {

    constexpr size_t maxUploadSize = 2 * 1024 * 1024; // 2MB max per image
    constexpr size_t preallocSize = 20 * 1024; // 20KB preallocation

    LOG_DEBUG("Upload chunk for %s: index=%u, len=%u, final=%d", filename.c_str(), index, len, final);

    if (index == 0U) {
        // Start of upload: preallocate 20KB or len, whichever is larger
        size_t allocSize = len > preallocSize ? len : preallocSize;
        uploadStates[filename] = {
            .buffer = static_cast<uint8_t *>(heap_caps_malloc(allocSize, MALLOC_CAP_SPIRAM)),
            .size = allocSize,
            .offset = 0,
            .lastActivityTime = millis()
        };

        if (!uploadStates[filename].buffer) {
            request->send(500, "text/plain", "PSRAM allocation failed\n");
            LOG_ERROR("PSRAM allocation failed for upload of %s", filename.c_str());
            uploadStates.erase(filename);
            return;
        }
    }
    else if (uploadStates.find(filename) == uploadStates.end()) {
        // No state found for this ongoing upload. Likely expired
        request->send(408, "text/plain", "Session expired\n");
        LOG_ERROR("No upload state found for %s", filename.c_str());
        return;
    }

    auto &state = uploadStates[filename];
    state.lastActivityTime = millis();

    // Calculate new required size
    const size_t newTotal = state.offset + len;
    if (newTotal > maxUploadSize) {
        // Buffer overflow
        heap_caps_free(state.buffer);
        uploadStates.erase(filename);
        request->send(413, "text/plain", "Upload too large (max " + String(maxUploadSize) + " bytes)\n");
        return;
    }
    if (newTotal > state.size) {
        // Expand buffer in 20KB increments (or just enough to fit new data)
        size_t newAlloc = state.size;
        while (newAlloc < newTotal) {
            newAlloc += preallocSize;
        }
        if (newAlloc > maxUploadSize) newAlloc = maxUploadSize;
        const auto newBuffer = static_cast<uint8_t *>(heap_caps_realloc(state.buffer, newAlloc, MALLOC_CAP_SPIRAM));
        if (!newBuffer) {
            heap_caps_free(state.buffer);
            uploadStates.erase(filename);
            request->send(500, "text/plain", "PSRAM reallocation failed\n");
            return;
        }
        state.buffer = newBuffer;
        state.size = newAlloc;
    }
    memcpy(state.buffer + state.offset, data, len);
    state.offset += len;
    if (final) {
        // Save buffer to SPIFFS as image file
        String savePath = findFreeFileSlot();
        File imgFile = SPIFFS.open(savePath, "w");
        if (!imgFile) {
            request->send(500, "text/plain", "Failed to open file for writing: " + savePath + "\n");
            heap_caps_free(state.buffer);
            uploadStates.erase(filename);
            return;
        }
        const size_t written = imgFile.write(state.buffer, state.offset);
        imgFile.close();
        heap_caps_free(state.buffer);
        uploadStates.erase(filename);
        if (written != state.offset) {
            request->send(500, "text/plain", "Failed to write complete image. Written: " + String(written) + "\n");
        } else {
            EventBus::instance().publish<API_ShowImageEvent>(savePath);
        }
    }
}

void WebService::onShowMessageRequest(AsyncWebServerRequest *request) {
    if (request->hasParam("msg")) {
        const String msg = request->getParam("msg")->value();
        const uint32_t duration = request->hasParam("duration") ? request->getParam("duration")->value().toInt() : 5000;
        EventBus::instance().publish<API_ShowMessageEvent>(msg, duration);
        request->send(200, "text/plain", "Message will be shown on display!\n");
    } else {
        request->send(400, "text/plain", "Missing msg parameter\n");
    }
}

void WebService::onRebootRequest(AsyncWebServerRequest *request) {
    LOG_INFO("Reboot requested");
    request->send(200, "text/plain", "Rebooting ESP32...\n");
    vTaskDelay(pdMS_TO_TICKS(500));
    ESP.restart();
}

void WebService::onKeepAliveRequest(AsyncWebServerRequest *request) {
    const auto now = millis();
    const auto until = now + KEEPALIVE_TIMEOUT;
    LOG_DEBUG("Signal received at %lu", now);
    request->send(200, "application/json", "{\"now\": " + String(now) + ", \"alive_until\": " + String(until) + "}\n");
    EventBus::instance().publish<API_KeepAliveEvent>(now);
}

void WebService::onDiagRequest(AsyncWebServerRequest *request) {
    const auto heap = Diagnostics::collectHeapUsage();
    const String diagnostics = heap
        + "\nMic RMS: " + String(Microphone::rms())
        + " Peak: " + String(Microphone::peak())
        + " Available: " + String(Microphone::available() ? "yes" : "no")
        + "\nBrightness PWM: " + String(Backlight::getBrightness()) + "\n";
    request->send(200, "text/plain", diagnostics);
    LOG_INFO("%s", diagnostics.c_str());
    Diagnostics::printGlobalHeapWatermark();
}

void WebService::onAlbumListRequest(AsyncWebServerRequest *request) {
    String body;
    for (const String &name : AlbumStore::listFiles()) {
        body += name;
        body += "\n";
    }
    AsyncWebServerResponse *response = request->beginResponse(200, "text/plain", body);
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    request->send(response);
}

void WebService::onAlbumGetRequest(AsyncWebServerRequest *request) {
    if (!request->hasParam("name")) {
        request->send(400, "text/plain", "Missing name parameter\n");
        return;
    }
    const String name = AlbumStore::sanitizeName(request->getParam("name")->value());
    if (name.isEmpty()) {
        request->send(400, "text/plain", "Invalid name\n");
        return;
    }
    const String path = AlbumStore::pathFor(name);
    if (!SPIFFS.exists(path)) {
        request->send(404, "text/plain", "Not found\n");
        return;
    }
    request->send(SPIFFS, path, "image/jpeg");
}

void WebService::onAlbumDeleteRequest(AsyncWebServerRequest *request) {
    if (!request->hasParam("name")) {
        request->send(400, "text/plain", "Missing name parameter\n");
        return;
    }
    const String name = AlbumStore::sanitizeName(request->getParam("name")->value());
    if (name.isEmpty()) {
        request->send(400, "text/plain", "Invalid name\n");
        return;
    }
    const String path = AlbumStore::pathFor(name);
    if (!SPIFFS.exists(path)) {
        request->send(404, "text/plain", "Not found\n");
        return;
    }
    if (!SPIFFS.remove(path)) {
        request->send(500, "text/plain", "Delete failed\n");
        return;
    }
    LOG_INFO("Deleted album image %s", name.c_str());
    EventBus::instance().publish<WEB_AlbumUpdatedEvent>();
    request->send(200, "text/plain", "OK\n");
}

void WebService::onAlbumUploadDone(AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "OK\n");
}

void WebService::onAlbumUploadFile(AsyncWebServerRequest *request, const String &filename,
                                   const size_t index, uint8_t *data, const size_t len, const bool final) {
    constexpr size_t maxUploadSize = 512 * 1024;
    constexpr size_t preallocSize = 20 * 1024;

    const String safeName = AlbumStore::sanitizeName(filename);
    if (safeName.isEmpty()) {
        return;
    }

    const String key = "album:" + safeName;
    if (index == 0U) {
        const auto existing = uploadStates.find(key);
        if (existing != uploadStates.end()) {
            if (existing->second.buffer) {
                heap_caps_free(existing->second.buffer);
            }
            uploadStates.erase(existing);
        }

        const size_t allocSize = len > preallocSize ? len : preallocSize;
        auto *buffer = static_cast<uint8_t *>(heap_caps_malloc(allocSize, MALLOC_CAP_SPIRAM));
        if (!buffer) {
            LOG_ERROR("PSRAM allocation failed for album upload %s", safeName.c_str());
            return;
        }
        UploadState state;
        state.buffer = buffer;
        state.size = allocSize;
        state.offset = 0;
        state.lastActivityTime = millis();
        uploadStates.emplace(key, state);
    } else if (uploadStates.find(key) == uploadStates.end()) {
        return;
    }

    auto &state = uploadStates[key];
    state.lastActivityTime = millis();

    const size_t newTotal = state.offset + len;
    if (newTotal > maxUploadSize) {
        LOG_ERROR("Album upload too large: %s", safeName.c_str());
        heap_caps_free(state.buffer);
        uploadStates.erase(key);
        return;
    }
    if (newTotal > state.size) {
        size_t newAlloc = state.size;
        while (newAlloc < newTotal) {
            newAlloc += preallocSize;
        }
        if (newAlloc > maxUploadSize) {
            newAlloc = maxUploadSize;
        }
        auto *newBuffer = static_cast<uint8_t *>(heap_caps_realloc(state.buffer, newAlloc, MALLOC_CAP_SPIRAM));
        if (!newBuffer) {
            heap_caps_free(state.buffer);
            uploadStates.erase(key);
            LOG_ERROR("PSRAM reallocation failed for album upload %s", safeName.c_str());
            return;
        }
        state.buffer = newBuffer;
        state.size = newAlloc;
    }

    memcpy(state.buffer + state.offset, data, len);
    state.offset += len;

    if (final) {
        const String path = AlbumStore::pathFor(safeName);
        File imgFile = SPIFFS.open(path, "w");
        if (!imgFile) {
            LOG_ERROR("Failed to open album file %s for writing", path.c_str());
        } else {
            const size_t written = imgFile.write(state.buffer, state.offset);
            imgFile.close();
            if (written != state.offset) {
                LOG_ERROR("Failed to write complete album image %s: %u/%u", path.c_str(), written, state.offset);
            } else {
                LOG_INFO("Saved album image %s (%u bytes)", safeName.c_str(), state.offset);
                EventBus::instance().publish<WEB_AlbumUpdatedEvent>();
            }
        }
        heap_caps_free(state.buffer);
        uploadStates.erase(key);
    }
}

String WebService::getImagesList() {
    String html = "<ul class='image-list'>";
    File root = SPIFFS.open("/events");

    if (!root || !root.isDirectory()) {
        html += "<li>Could not open SPIFFS</li>";
        html += "</ul>";
        return html;
    }

    struct FileInfo {
        String name;
        String displayName;
        unsigned long mtime = 0;
    };
    std::vector<FileInfo> files;

    File file = root.openNextFile();
    while (file) {
        String fname = file.name();
        if (fname.endsWith(".jpg")) {
            String displayName = fname;
            if (!fname.startsWith("/")) {
                fname = "/events/" + fname;
            }
            FileInfo info;
            info.name = fname;
            info.displayName = displayName;
            info.mtime = file.getLastWrite();
            files.push_back(info);
        }
        file = root.openNextFile();
    }
    root.close();

    std::sort(files.begin(), files.end(), [](const FileInfo &a, const FileInfo &b) {
        return a.mtime > b.mtime;
    });

    for (const FileInfo &info: files) {
        html += "<li>";
        html += "<img src='" + info.name + "' alt='Event image'>";
        html += "<a href='" + info.name + "'>" + info.displayName + "</a></li>";
    }

    html += "</ul>";
    return html;
}

String WebService::getCheckedAttribute(const bool isChecked) {
    return isChecked ? "checked" : "";
}

String WebService::htmlEscape(const String& input) {
    String out;
    out.reserve(input.length() + 8);
    for (size_t i = 0; i < input.length(); ++i) {
        switch (input[i]) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += input[i]; break;
        }
    }
    return out;
}

String WebService::buildHourOptions(const int selectedHour) {
    String options;
    options.reserve(1200);
    for (int hour = 0; hour < 24; ++hour) {
        char label[8];
        snprintf(label, sizeof(label), "%02d:00", hour);
        options += "<option value=\"" + String(hour) + "\"";
        if (hour == selectedHour) {
            options += " selected";
        }
        options += ">";
        options += label;
        options += "</option>";
    }
    return options;
}

String WebService::buildTimezoneOptions(const String& current) {
    String options;
    options.reserve(8192);

    const char* openGroup = nullptr;
    bool selected = false;

    for (const auto& option : kTimezoneOptions) {
        if (openGroup == nullptr || strcmp(option.group, openGroup) != 0) {
            if (openGroup != nullptr) {
                options += "</optgroup>";
            }
            options += "<optgroup label=\"" + htmlEscape(String(option.group)) + "\">";
            openGroup = option.group;
        }

        const bool isSelected = !selected && current == option.value;
        if (isSelected) {
            selected = true;
        }
        options += "<option value=\"" + htmlEscape(String(option.value)) + "\"";
        if (isSelected) {
            options += " selected";
        }
        options += ">" + htmlEscape(String(option.label)) + "</option>";
    }
    if (openGroup != nullptr) {
        options += "</optgroup>";
    }

    if (!selected) {
        if (!current.isEmpty()) {
            const String escaped = htmlEscape(current);
            options = "<option value=\"" + escaped + "\" selected>Custom / current: " + escaped + "</option>" + options;
        } else {
            options = "<option value=\"\" selected disabled>Select a timezone...</option>" + options;
        }
    }

    return options;
}

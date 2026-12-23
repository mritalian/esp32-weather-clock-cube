#include "AlbumStore.h"

#include <SPIFFS.h>
#include <algorithm>
#include <cctype>

namespace {
struct PageOrder {
    int group;
    int number;
    String name;
};

PageOrder pageOrderFor(const String &name) {
    if (name.startsWith("calendar-") && name.endsWith(".jpg")) {
        const String digits = name.substring(9, name.length() - 4);
        if (!digits.isEmpty()) {
            bool numeric = true;
            for (size_t i = 0; i < digits.length(); ++i) {
                if (!isdigit(static_cast<unsigned char>(digits[i]))) {
                    numeric = false;
                    break;
                }
            }
            if (numeric) {
                return {0, digits.toInt(), name};
            }
        }
    }
    if (name == "deliveries.jpg") {
        return {1, 0, name};
    }
    if (name == "vine-rfy.jpg") {
        return {2, 0, name};
    }
    if (name.startsWith("bunnies-") && name.endsWith(".jpg")) {
        const String digits = name.substring(8, name.length() - 4);
        if (!digits.isEmpty()) {
            bool numeric = true;
            for (size_t i = 0; i < digits.length(); ++i) {
                if (!isdigit(static_cast<unsigned char>(digits[i]))) {
                    numeric = false;
                    break;
                }
            }
            if (numeric) {
                return {3, digits.toInt(), name};
            }
        }
    }
    return {4, 0, name};
}
}

namespace AlbumStore {
String sanitizeName(const String &raw) {
    String name = raw;
    const int slash = name.lastIndexOf('/');
    if (slash >= 0) {
        name = name.substring(slash + 1);
    }
    if (name.isEmpty() || name.length() > 48 || name.startsWith(".")) {
        return "";
    }

    for (size_t i = 0; i < name.length(); ++i) {
        const unsigned char c = static_cast<unsigned char>(name[i]);
        if (!(isalnum(c) || c == '-' || c == '_' || c == '.')) {
            return "";
        }
    }

    String lower = name;
    lower.toLowerCase();
    if (!lower.endsWith(".jpg") && !lower.endsWith(".jpeg")) {
        return "";
    }
    return name;
}

String pathFor(const String &name) {
    return String(DIRECTORY) + "/" + name;
}

std::vector<String> listFiles() {
    std::vector<String> names;
    File root = SPIFFS.open(DIRECTORY);
    if (!root || !root.isDirectory()) {
        return names;
    }

    File file = root.openNextFile();
    while (file) {
        if (!file.isDirectory()) {
            String name = file.name();
            const int slash = name.lastIndexOf('/');
            if (slash >= 0) {
                name = name.substring(slash + 1);
            }
            const String safeName = sanitizeName(name);
            if (!safeName.isEmpty()) {
                names.push_back(safeName);
            }
        }
        file = root.openNextFile();
    }
    root.close();

    std::sort(names.begin(), names.end(), [](const String &a, const String &b) {
        const PageOrder oa = pageOrderFor(a);
        const PageOrder ob = pageOrderFor(b);
        if (oa.group != ob.group) {
            return oa.group < ob.group;
        }
        if (oa.number != ob.number) {
            return oa.number < ob.number;
        }
        return oa.name < ob.name;
    });

    return names;
}
}

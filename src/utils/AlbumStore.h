#ifndef ALBUMSTORE_H
#define ALBUMSTORE_H

#include <WString.h>
#include <vector>

namespace AlbumStore {
    constexpr const char* DIRECTORY = "/album";

    // Returns a safe filename (no path components) or an empty string if invalid.
    String sanitizeName(const String& raw);
    String pathFor(const String& name);
    std::vector<String> listFiles();
}

#endif //ALBUMSTORE_H

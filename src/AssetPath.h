#pragma once
#include <fstream>
#include <string>

inline std::string resolveAssetPath(const std::string& relPath) {
    const std::string prefixes[] = {
        "",
        "./",
        "../",
        "../../",
        "../../../",
#ifdef PROJECT_SOURCE_DIR
        std::string(PROJECT_SOURCE_DIR) + "/",
#endif
    };
    for (const auto& p : prefixes) {
        std::string candidate = p + relPath;
        std::ifstream f(candidate, std::ios::binary);
        if (f.good()) return candidate;
    }
    return relPath;
}

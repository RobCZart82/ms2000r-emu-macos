#pragma once
#include "rom_paths.h"
#include <fstream>
#include <utility>

namespace ms2k {
inline std::filesystem::path sharedHomeFile(const std::filesystem::path& library) {
    return library / "Application Support" / "MS2000R" / "home.txt";
}

// Older plugins used Library/MS2000R. Never rewrite a legacy selection on startup.
inline std::filesystem::path rememberedHome(const std::filesystem::path& library) {
    namespace fs = std::filesystem;
    if (!library.is_absolute()) return {};
    fs::path files[] = {sharedHomeFile(library), library / "MS2000R" / "home.txt"};
    std::error_code ec;
    auto shared = fs::last_write_time(files[0], ec);
    auto legacy = fs::last_write_time(files[1], ec);
    if (!ec && legacy > shared) std::swap(files[0], files[1]);
    for (const auto& file : files) {
        if (!romExists(file)) continue;
        std::ifstream input(file);
        std::string line;
        if (!std::getline(input, line)) continue;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.find('\0') != std::string::npos) continue;
        fs::path dir(line);
        if (dir.is_absolute() && hasRoms(dir)) return dir;
    }
    return {};
}
} // namespace ms2k

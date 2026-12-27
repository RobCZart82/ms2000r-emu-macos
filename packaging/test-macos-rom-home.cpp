#include "../source/core/mac_rom_home.h"
#include <cassert>
#include <chrono>

int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    assert(argc == 2);
    const auto library = fs::absolute(argv[1]) / "Library";
    const auto shared = ms2k::sharedHomeFile(library);
    const auto legacy = library / "MS2000R/home.txt";
    const auto a = library / "Régi mappa";
    const auto b = library / "Új mappa";
    assert(shared == library / "Application Support/MS2000R/home.txt");
    assert(ms2k::rememberedHome(library).empty());
    for (auto dir : {a, b}) {
        fs::create_directories(dir);
        std::ofstream(dir / "flash.bin").put('x');
        std::ofstream(dir / "boot-362.bin").put('x');
    }
    fs::create_directories(legacy.parent_path());
    std::ofstream(legacy) << a.string();
    assert(ms2k::rememberedHome(library) == a);
    assert(!fs::exists(shared));
    fs::create_directories(shared.parent_path());
    std::ofstream(shared) << b.string() << "\r\n";
    auto stamp = fs::last_write_time(shared);
    fs::last_write_time(legacy, stamp);
    assert(ms2k::rememberedHome(library) == b);
    fs::last_write_time(legacy, stamp + std::chrono::seconds(5));
    assert(ms2k::rememberedHome(library) == a);
    std::ofstream(legacy) << (library / "missing").string();
    fs::last_write_time(legacy, stamp + std::chrono::seconds(5));
    assert(ms2k::rememberedHome(library) == b);
    std::ofstream(shared).close();
    assert(ms2k::rememberedHome(library).empty());
}

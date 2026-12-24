#include "shared.hpp"
#include "logging.hpp"
#include "map/map.hpp"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>

// Run in a fresh build directory. Use the native peak count width of each target.
int main() {
    acre::logging::open_console();
    using acre::signal::map;
    const std::string path = "tre-map-cache-test.bin";
    if (std::ifstream(path).good()) return 1;
    auto fixture = [&](uint32_t edge, float cell, size_t peaks) {
        const float heights[] = {1, 2, 3, 4};
        std::ofstream out(path, std::ios::binary);
        out.write(reinterpret_cast<const char*>(&edge), sizeof(edge));
        out.write(reinterpret_cast<const char*>(&cell), sizeof(cell));
        out.write(reinterpret_cast<const char*>(heights), sizeof(heights));
        out.write(reinterpret_cast<const char*>(&peaks), sizeof(peaks));
        return out.good();
    };
    auto empty = [](map& terrain) {
        return terrain.map_size() == 0 && terrain.elevation_raw(0, 0) == 0;
    };
    int failures = 0;
    auto check = [&](bool ok, const char* name) {
        if (!ok) {
            std::cerr << "Failed: " << name << '\n';
            ++failures;
        }
    };
    {
        std::ofstream asc(path);
        asc << "ncols 2\nnrows 2\n1  2\n3  4\n";
    }
    map ascii(path, false);
    check(ascii.map_size() == 2 && ascii.elevation_raw(0, 1) == 1 && ascii.elevation_raw(1, 0) == 4, "ASCII rows");
    map oversized(path, 65536u, 1.0f);
    check(empty(oversized), "oversized XYZ grid");
    if (sizeof(size_t) == 4) {
        map wrapped(path, 32768u, 1.0f);
        check(empty(wrapped), "4 GiB XYZ grid");
    }
    for (uint32_t edge : {0u, 3u, 32768u, 65536u}) {
        check(fixture(edge, 1, 0), "write grid fixture");
        map invalid(path);
        check(empty(invalid), "invalid or truncated grid");
    }
    check(fixture(2, std::numeric_limits<float>::infinity(), 0), "write invalid cell");
    map badCell(path);
    check(empty(badCell), "infinite cell size");
    check(fixture(2, 1, 1), "write truncated peaks");
    map truncated(path);
    check(empty(truncated), "missing peak");
    check(fixture(2, 5, 0), "write valid grid");
    map valid(path);
    check(valid.map_size() == 2 && valid.cell_size() == 5 && valid.elevation_raw(1, 1) == 4, "valid grid");
    valid.write_cache(path);
    map restored(path);
    check(restored.map_size() == 2 && restored.elevation_raw(0, 1) == 3, "round trip");
    std::remove(path.c_str());
    return failures;
}

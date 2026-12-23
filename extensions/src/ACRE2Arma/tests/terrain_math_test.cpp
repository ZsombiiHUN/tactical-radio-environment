#include "shared.hpp"
#include "logging.hpp"
#include "antenna/antenna.hpp"
#include "map/map.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

// The terrain and antenna maths behind the signal model, on made up terrains and antennas with known answers.
// The digest at the end covers thousands of samples on rough terrain. It is only printed: compare it between two
// builds of the same architecture to see whether a compiler or library update changed any result.
// Writes a temporary terrain file into the working directory.
namespace {
    const std::string terrain_path = "tre-terrain-math-test.bin";
    int failures = 0;

    void check(const bool ok_, const std::string &name_) {
        std::cout << (ok_ ? "PASS " : "FAIL ") << name_ << '\n';
        failures += ok_ ? 0 : 1;
    }

    bool near_to(const float a_, const float b_, const float tolerance_) {
        return std::fabs(a_ - b_) <= tolerance_;
    }

    bool near_to(const glm::vec3 &a_, const glm::vec3 &b_, const float tolerance_) {
        return near_to(a_.x, b_.x, tolerance_) && near_to(a_.y, b_.y, tolerance_) && near_to(a_.z, b_.z, tolerance_);
    }

    template <typename T>
    void write_value(std::ostream &stream_, const T value_) {
        stream_.write(reinterpret_cast<const char *>(&value_), sizeof(value_));
    }

    bool write_terrain(const uint32_t edge_, const float cell_, const std::vector<float> &heights_) {
        std::ofstream out(terrain_path, std::ios::binary);
        write_value(out, edge_);
        write_value(out, cell_);
        out.write(reinterpret_cast<const char *>(heights_.data()), static_cast<std::streamsize>(heights_.size() * sizeof(float)));
        write_value(out, static_cast<size_t>(0)); // no peaks
        return out.good();
    }

    // 30 to 90 MHz in 10 MHz steps, a sample every 10 degrees. The gain grows by 1 per frequency step and by 2 per
    // elevation step (counted from straight up), and is the same in every direction.
    std::string make_antenna() {
        constexpr uint32_t frequencies = 7u;
        constexpr uint32_t elevations = 10u;
        constexpr uint32_t directions = 36u;
        std::ostringstream out(std::ios::binary);
        write_value(out, 30.0f);
        write_value(out, 90.0f);
        write_value(out, 10.0f);
        write_value(out, frequencies);
        write_value(out, elevations);
        write_value(out, directions);
        write_value(out, 10.0f);
        write_value(out, 10.0f);
        for (uint32_t f = 0u; f < frequencies; ++f) {
            for (uint32_t d = 0u; d < directions; ++d) {
                for (uint32_t e = 0u; e < elevations; ++e) {
                    write_value(out, static_cast<float>(f + 2u * e)); // vertical
                    write_value(out, 0.0f);                           // horizontal
                }
            }
        }
        return out.str();
    }

    class digest {
    public:
        void add(const float value_) {
            unsigned char bytes[sizeof(value_)];
            std::memcpy(bytes, &value_, sizeof(value_));
            for (const unsigned char byte : bytes) {
                _hash = (_hash ^ byte) * 1099511628211ull;
            }
        }
        void add(const glm::vec3 &value_) {
            add(value_.x);
            add(value_.y);
            add(value_.z);
        }
        uint64_t value() const { return _hash; }
    private:
        uint64_t _hash = 14695981039346656037ull; // FNV-1a
    };

    void test_defaults() {
        // The model animations and signal results rely on these
        check(glm::vec3() == glm::vec3(0.0f, 0.0f, 0.0f), "a new vector is zero");
        glm::mat4 matrix;
        check(matrix == glm::mat4(1.0f), "a new matrix is the identity");
        const glm::vec4 turned = glm::rotate(glm::mat4(1.0f), 1.57079633f, glm::vec3(0.0f, 0.0f, 1.0f)) * glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
        check(near_to(glm::vec3(turned.x, turned.y, turned.z), glm::vec3(0.0f, 1.0f, 0.0f), 1e-5f), "rotations are in radians");
    }

    void test_slope() {
        // A plane that rises 2 m per cell to the east and 3 m per cell to the north, with 10 m cells
        constexpr uint32_t edge = 64u;
        std::vector<float> heights;
        for (uint32_t y = 0u; y < edge; ++y) {
            for (uint32_t x = 0u; x < edge; ++x) {
                heights.push_back(static_cast<float>(2u * x + 3u * y));
            }
        }
        check(write_terrain(edge, 10.0f, heights), "write the slope");
        acre::signal::map terrain(terrain_path);
        check(near_to(terrain.elevation(123.0f, 234.0f), 0.2f * 123.0f + 0.3f * 234.0f, 1e-2f), "elevation on a slope");
        check(near_to(terrain.normal(123.0f, 234.0f), glm::normalize(glm::vec3(-0.2f, -0.3f, 1.0f)), 1e-4f), "normal of a slope");

        const glm::vec3 origin(105.0f, 105.0f, 100.0f);
        glm::vec3 hit(0.0f, 0.0f, 0.0f);
        // A shallow ray: ground_intersect can pass over the cell a steep one lands in
        const bool found = terrain.ground_intersect(origin, glm::normalize(glm::vec3(1.0f, 0.0f, -0.02f)), 400.0f, hit);
        std::printf("     hit at %.4f %.4f %.4f\n", hit.x, hit.y, hit.z);
        check(found && near_to(hit, glm::vec3(320.909f, 105.0f, 95.682f), 2e-2f), "a ray meets the slope on its surface");
        check(!terrain.ground_intersect(origin, glm::normalize(glm::vec3(1.0f, 0.5f, 1.0f)), 400.0f), "a ray into the sky misses");

        std::vector<float32_t> profile;
        terrain.terrain_profile(glm::vec3(100.0f, 100.0f, 0.0f), glm::vec3(300.0f, 100.0f, 0.0f), 10.0f, profile);
        check(!profile.empty() && near_to(profile[0], 50.0f, 1e-2f) && near_to(profile.back(), 50.0f + 2.0f * (profile.size() - 1u), 1e-2f),
            "terrain profile along a slope");
    }

    void test_antenna() {
        std::istringstream stream(make_antenna(), std::ios::binary);
        acre::signal::antenna antenna(stream);
        const glm::vec3 level(0.0f, 1.0f, 0.0f);
        check(near_to(antenna.gain(level, glm::vec3(0.0f, 5.0f, 0.0f), 40.0f), 19.0f, 1e-2f), "antenna gain at the horizon");
        check(near_to(antenna.gain(level, glm::vec3(0.0f, 5.0f, 5.0f), 40.0f), 10.0f, 1e-2f), "antenna gain 45 degrees up");
        check(near_to(antenna.gain(level, glm::vec3(0.0f, 0.0f, 0.0f), 40.0f), 0.0f, 0.0f), "antenna gain without a direction");
        check(near_to(antenna.gain(level, level, 200.0f), -1000.0f, 0.0f), "antenna gain outside its band");
    }

    void print_digest() {
        // Only the raw generator output, which the standard fixes; its distributions differ between libraries
        std::mt19937 generator(117u);
        const auto uniform = [&generator](const float low_, const float high_) {
            return low_ + (high_ - low_) * (static_cast<float>(generator() >> 8) / 16777216.0f);
        };
        constexpr uint32_t edge = 128u;
        std::vector<float> heights;
        for (uint32_t i = 0u; i < edge * edge; ++i) {
            heights.push_back(uniform(0.0f, 60.0f));
        }
        check(write_terrain(edge, 12.5f, heights), "write the rough terrain");
        acre::signal::map terrain(terrain_path);
        std::istringstream stream(make_antenna(), std::ios::binary);
        acre::signal::antenna antenna(stream);

        digest results;
        int hits = 0;
        for (int i = 0; i < 5000; ++i) {
            const glm::vec3 from(uniform(100.0f, 1400.0f), uniform(100.0f, 1400.0f), uniform(20.0f, 90.0f));
            const glm::vec3 to(uniform(100.0f, 1400.0f), uniform(100.0f, 1400.0f), uniform(0.0f, 90.0f));
            const glm::vec3 direction = glm::normalize(to - from);
            glm::vec3 hit(0.0f, 0.0f, 0.0f);
            hits += terrain.ground_intersect(from, direction, glm::distance(from, to), hit) ? 1 : 0;
            results.add(hit);
            results.add(terrain.normal(from.x, from.y));
            results.add(antenna.gain(direction, to - from, uniform(30.0f, 79.0f)));
            if (i % 50 == 0) {
                std::vector<float32_t> profile;
                terrain.terrain_profile(from, to, 5.0f, profile);
                for (const float32_t height : profile) {
                    results.add(height);
                }
            }
        }
        check(hits > 0 && hits < 5000, "some rays hit rough terrain and some miss");
        std::printf("     %d-bit digest %016llx, %d hits\n", static_cast<int>(sizeof(void *) * 8), static_cast<unsigned long long>(results.value()), hits);
    }
}

int main() {
    acre::logging::open_console();
    test_defaults();
    test_slope();
    test_antenna();
    print_digest();
    std::remove(terrain_path.c_str());
    std::cout << (failures == 0 ? "All terrain maths checks passed" : "Terrain maths checks FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}

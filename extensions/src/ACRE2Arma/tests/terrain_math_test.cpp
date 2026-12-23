#include "shared.hpp"
#include "logging.hpp"
#include "antenna/antenna.hpp"
#include "map/map.hpp"

#include <algorithm>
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
    // elevation step (counted from straight up). It is the same in every direction, or with directional_ also grows by 1 for
    // every 10 degrees to the right of the front.
    std::string make_antenna(const bool directional_ = false) {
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
                    write_value(out, static_cast<float>(f + 2u * e + (directional_ ? d : 0u))); // vertical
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
        const glm::vec3 upright(0.0f, 0.0f, 1.0f);
        check(near_to(antenna.gain(level, upright, glm::vec3(0.0f, 5.0f, 0.0f), 40.0f), 19.0f, 1e-2f), "antenna gain at the horizon");
        check(near_to(antenna.gain(level, upright, glm::vec3(0.0f, 5.0f, 5.0f), 40.0f), 10.0f, 1e-2f), "antenna gain 45 degrees up");
        check(near_to(antenna.gain(level, upright, glm::vec3(0.0f, 0.0f, 0.0f), 40.0f), 0.0f, 0.0f), "antenna gain without a direction");
        check(near_to(antenna.gain(level, upright, level, 200.0f), -1000.0f, 0.0f), "antenna gain outside its band");
    }

    // Issue 149: the gain only depends on the direction of the signal as the antenna sees it
    void test_antenna_direction() {
        std::istringstream stream(make_antenna(true), std::ios::binary);
        acre::signal::antenna antenna(stream);
        std::istringstream plain_stream(make_antenna(), std::ios::binary);
        acre::signal::antenna plain(plain_stream);
        const glm::vec3 north(0.0f, 1.0f, 0.0f);
        const glm::vec3 east(1.0f, 0.0f, 0.0f);
        const glm::vec3 sky(0.0f, 0.0f, 1.0f);
        const glm::vec3 unknown(0.0f, 0.0f, 0.0f);

        // 40 MHz at the horizon is 1 + 18; 90 degrees to the right adds 9, to the left 27
        check(near_to(antenna.gain(north, sky, north, 40.0f), 19.0f, 1e-2f), "front of an antenna that points north");
        check(near_to(antenna.gain(north, sky, east, 40.0f), 28.0f, 1e-2f), "right of an antenna that points north");
        check(near_to(antenna.gain(east, sky, east, 40.0f), 19.0f, 1e-2f), "front of an antenna that points east");
        check(near_to(antenna.gain(east, sky, north, 40.0f), 46.0f, 1e-2f), "left of an antenna that points east");

        // Nose up 30 degrees: level with the antenna ahead of it, 60 degrees off its axis behind it at 30 degrees up
        const glm::vec3 nose_up(0.0f, 0.8660254f, 0.5f);
        const glm::vec3 behind_up(0.0f, -0.8660254f, 0.5f);
        check(near_to(plain.gain(nose_up, unknown, nose_up, 40.0f), 19.0f, 2e-2f), "ahead of a climbing antenna");
        check(near_to(plain.gain(nose_up, unknown, behind_up, 40.0f), 7.0f, 2e-2f), "behind and above a climbing antenna");
        // Banked 90 degrees, the right side up: straight up is now its left, at its horizon
        check(near_to(antenna.gain(north, east, sky, 40.0f), 46.0f, 1e-2f), "above a banked antenna");
        // Prone player: front straight down, whip axis level
        check(near_to(plain.gain(glm::vec3(0.0f, 0.0f, -1.0f), north, east, 40.0f), 19.0f, 1e-2f), "beside a lying antenna");
        check(near_to(plain.gain(glm::vec3(0.0f, 0.0f, -1.0f), north, north, 40.0f), 1.0f, 1e-2f), "at the tip of a lying antenna");
        check(std::isfinite(antenna.gain(sky, sky, north, 40.0f)) && std::isfinite(antenna.gain(sky, unknown, north, 40.0f))
            && std::isfinite(antenna.gain(unknown, unknown, north, 40.0f)), "directions that leave the front open give a finite gain");

        std::mt19937 generator(149u);
        const auto uniform = [&generator](const float low_, const float high_) {
            return low_ + (high_ - low_) * (static_cast<float>(generator() >> 8) / 16777216.0f);
        };
        const auto direction = [&uniform]() {
            return glm::normalize(glm::vec3(uniform(-1.0f, 1.0f), uniform(-1.0f, 1.0f), uniform(-0.9f, 0.9f)) + glm::vec3(0.001f));
        };
        float turned_error = 0.0f, level_error = 0.0f, unknown_error = 0.0f;
        for (int i = 0; i < 5000; ++i) {
            const glm::vec3 signal = direction();
            const float azimuth = std::atan2(signal.x, signal.y) * 57.29578f;
            if (std::fabs(azimuth) < 1.0f || std::fabs(azimuth) > 9.0f * 38.0f / 2.0f) {
                continue; // the made up pattern jumps from 35 to 0 at the front
            }
            const glm::mat4 turn = glm::rotate(glm::rotate(glm::mat4(1.0f), uniform(-3.1f, 3.1f), direction()), uniform(-3.1f, 3.1f), sky);
            const auto turned = [&turn](const glm::vec3 &v_) { return glm::vec3(turn * glm::vec4(v_, 0.0f)); };
            const float before = antenna.gain(north, sky, signal, 45.0f);
            turned_error = std::max(turned_error, std::fabs(antenna.gain(turned(north), turned(sky), turned(signal), 45.0f) - before));
            // A level whip that is the same all round: the elevation alone decides, as it always did
            const float expected = 1.5f + 2.0f * (90.0f - std::fabs(std::asin(signal.z)) * 57.29578f) / 10.0f;
            const glm::vec3 front = glm::normalize(glm::vec3(uniform(-1.0f, 1.0f), uniform(0.1f, 1.0f), 0.0f));
            level_error = std::max(level_error, std::fabs(plain.gain(front, sky, signal, 45.0f) - expected));
            unknown_error = std::max(unknown_error, std::fabs(antenna.gain(front, unknown, signal, 45.0f) - antenna.gain(front, sky, signal, 45.0f)));
        }
        std::printf("     largest errors: turned %.4f, level whip %.4f, no upright axis %.4f dB\n", turned_error, level_error, unknown_error);
        check(turned_error < 0.02f, "turning the antenna and the signal together keeps the gain");
        check(level_error < 0.02f, "a level whip keeps its gain");
        check(unknown_error < 0.02f, "a level antenna does not need its upright axis");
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
            results.add(antenna.gain(direction, glm::vec3(0.0f), to - from, uniform(30.0f, 79.0f)));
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
    test_antenna_direction();
    print_digest();
    std::remove(terrain_path.c_str());
    std::cout << (failures == 0 ? "All terrain maths checks passed" : "Terrain maths checks FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}

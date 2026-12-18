#pragma once

#include <algorithm>
#include "shared.hpp"
#include "controller.hpp"
#include <sstream>
#include "map/map.hpp"

#include "models/propagation.hpp"

#include "antenna/antenna_library.hpp"
#include "lodepng.h"

#ifdef _WINDOWS
#include <direct.h>
#endif

namespace acre {
    namespace signal {
        struct signal_map_result {
            signal_map_result() { }
            signal_map_result(const signal_map_result &copy_) {
                rx_pos = copy_.rx_pos;
                tx_pos = copy_.tx_pos;
                result = copy_.result;
            }
            signal_map_result(signal_map_result &&move_) {
                rx_pos = std::move(move_.rx_pos);
                tx_pos = std::move(move_.tx_pos);
                result = std::move(move_.result);
            }
            signal_map_result & operator=(const signal_map_result &copy_) {
                rx_pos = copy_.rx_pos;
                tx_pos = copy_.tx_pos;
                result = copy_.result;
                return *this;
            }
            signal_map_result & operator=(signal_map_result &&move_) {
                if (this == &move_) {
                    return *this;
                }
                rx_pos = std::move(move_.rx_pos);
                tx_pos = std::move(move_.tx_pos);
                result = std::move(move_.result);
                return *this;
            }

            glm::vec3 rx_pos;
            glm::vec3 tx_pos;
            acre::signal::result result;
        };
        //typedef std::shared_ptr<signal_map_result> signal_map_result_p;

        class controller : public controller_module {
        protected:
            uint32_t _debug_id;
            acre::signal::map_p _map;

            acre::signal::model::propagation _propagation;

            uint32_t _total_signal_map_steps = 0;
            volatile uint32_t _signal_map_progress = 0;
            std::mutex _signal_lock;

            std::map<std::string, std::vector<signal_map_result>> _signal_map_areas;

            // Antennas that failed to load. Written and read only on the worker thread.
            std::vector<std::string> _failed_antennas;

            float32_t _get_percentage(const float32_t s_, const float32_t min_, const float32_t max_) {
                return (std::min)((std::max)(((s_ - min_) / (max_ - min_)), 0.0f), 1.0f);
            }
        public:
            typedef enum {
                acre_signalArgument_signalPropagationModel,
                acre_signalArgument_id,
                acre_signalArgument_txPositionX,
                acre_signalArgument_txPositionY,
                acre_signalArgument_txPositionZ,
                acre_signalArgument_txDirectionX,
                acre_signalArgument_txDirectionY,
                acre_signalArgument_txDirectionZ,
                acre_signalArgument_txAntennaName,
                acre_signalArgument_rxPositionX,
                acre_signalArgument_rxPositionY,
                acre_signalArgument_rxPositionZ,
                acre_signalArgument_rxDirectionX,
                acre_signalArgument_rxDirectionY,
                acre_signalArgument_rxDirectionZ,
                acre_signalArgument_rxAntennaName,
                acre_signalArgument_frequency,
                acre_signalArgument_power,
                acre_signalArgument_terrainScaling,
                acre_signalArgument_tickTime,
                acre_signalArgument_debugEnabled,
                acre_signalArgument_omnidirectionalRadios,
                // Surroundings of each antenna (tre_sys_signal_fnc_getAntennaEnvironment)
                acre_signalArgument_txGround,
                acre_signalArgument_txClutter,
                acre_signalArgument_txClutterHeight,
                acre_signalArgument_txCoverDepth,
                acre_signalArgument_txIndoor,
                acre_signalArgument_txVehicleLoss,
                acre_signalArgument_txNoise,
                acre_signalArgument_rxGround,
                acre_signalArgument_rxClutter,
                acre_signalArgument_rxClutterHeight,
                acre_signalArgument_rxCoverDepth,
                acre_signalArgument_rxIndoor,
                acre_signalArgument_rxVehicleLoss,
                acre_signalArgument_rxNoise,
                acre_signalArgument_numArguments
            } acre_signalArgument_t;

            // process_jamming: level of one jammer at one receiving antenna (tre_sys_jamming_fnc_getJamming)
            typedef enum {
                tre_jamArgument_id,
                tre_jamArgument_jammerPositionX,
                tre_jamArgument_jammerPositionY,
                tre_jamArgument_jammerPositionZ,
                tre_jamArgument_rxPositionX,
                tre_jamArgument_rxPositionY,
                tre_jamArgument_rxPositionZ,
                tre_jamArgument_rxDirectionX,
                tre_jamArgument_rxDirectionY,
                tre_jamArgument_rxDirectionZ,
                tre_jamArgument_rxAntennaName,
                tre_jamArgument_frequency,
                tre_jamArgument_power,          // whole jammer, mW
                tre_jamArgument_bandMin,        // MHz
                tre_jamArgument_bandMax,        // MHz
                tre_jamArgument_cutoff,         // m, straight distance between the antennas (fades out before it)
                tre_jamArgument_terrainScaling,
                tre_jamArgument_debugEnabled,
                tre_jamArgument_omnidirectionalRadios,
                tre_jamArgument_jammerGround,   // 7 values: jammer surroundings (fnc_getAntennaEnvironment)
                tre_jamArgument_rxGround = tre_jamArgument_jammerGround + 7,
                tre_jamArgument_numArguments = tre_jamArgument_rxGround + 7
            } tre_jamArgument_t;

            // One end of a link from the process_signal arguments, starting at that end's ground argument
            static tre::propagation::Terminal terminal_from_args(const arguments &args_, const glm::vec3 &pos_, const uint32_t first_) {
                tre::propagation::Terminal terminal;
                terminal.x = pos_.x;
                terminal.y = pos_.y;
                terminal.antennaAsl = pos_.z;
                terminal.groundAsl = args_.as_float(first_);
                terminal.clutter = tre::propagation::clutterFromInt(args_.as_int(first_ + 1));
                terminal.clutterHeight = args_.as_float(first_ + 2);
                terminal.coverDepth = args_.as_float(first_ + 3);
                terminal.indoor = args_.as_int(first_ + 4) != 0;
                terminal.vehicleLoss = args_.as_float(first_ + 5);
                terminal.noise = tre::propagation::noiseEnvironmentFromInt(args_.as_int(first_ + 6));
                return terminal;
            }

            controller() {
                acre::controller::get().add("load_map", std::bind(&controller::load, this, std::placeholders::_1, std::placeholders::_2));
                acre::controller::get().add("process_signal", std::bind(&controller::process, this, std::placeholders::_1, std::placeholders::_2));
                acre::controller::get().add("process_jamming", std::bind(&controller::process_jamming, this, std::placeholders::_1, std::placeholders::_2));
                acre::controller::get().add("peaks", std::bind(&controller::peaks, this, std::placeholders::_1, std::placeholders::_2));
                acre::controller::get().add("load_antenna", std::bind(&controller::load_antenna, this, std::placeholders::_1, std::placeholders::_2));
                acre::controller::get().add("antenna_status", std::bind(&controller::antenna_status, this, std::placeholders::_1, std::placeholders::_2));
                acre::controller::get().add("signal_map", std::bind(&controller::signal_map, this, std::placeholders::_1, std::placeholders::_2));
                acre::controller::get().add("signal_map_progress", std::bind(&controller::signal_map_progress, this, std::placeholders::_1, std::placeholders::_2));
                acre::controller::get().add("signal_map_get_sample_data", std::bind(&controller::signal_map_get_sample_data, this, std::placeholders::_1, std::placeholders::_2));

                _debug_id = 0;
            };
            ~controller() { };

            bool load(const arguments & args_, std::string & result) {
                bool loaded = false;
                LOG(INFO) << "Attempting to load map from PBO...";
                acre::wrp::LandscapeResult map_load_result = acre::signal::map_loader::get().get_map(args_.as_string(0), _map, loaded);
                if (map_load_result > acre::wrp::LandscapeResult::Failure) { //Return 0 = OKAY, -1 RECOVERD, -2 FAILURE
                    LOG(INFO) << "Map Loaded, Error Status: " << static_cast<int32_t>(map_load_result);
                    if (!loaded) {
                        LOG(INFO) << "Adding signal processing to map...";
                        _map->setMapClimate(static_cast<acre::signal::MapClimate>(args_.as_int(1)));

                        _propagation = acre::signal::model::propagation(_map);
                        LOG(INFO) << "Finished adding signal processor to map.";
                    } else {
                        LOG(INFO) << "Reloaded current map.";
                    }
                } else {
                    LOG(INFO) << "ERROR Map Loading, Error Code: " << static_cast<int32_t>(map_load_result);
                }
                result = std::to_string(static_cast<int32_t>(map_load_result));
                return true;
            }
            //#define DEBUG_OUTPUT
            bool process(const arguments & args_, std::string & result) {
                if (args_.size() != acre_signalArgument_numArguments) {
                    result = "[]";
                    return true;
                }

                const int32_t logging = args_.as_int(acre_signalArgument_debugEnabled);
                const bool omnidirectional = args_.as_int(acre_signalArgument_omnidirectionalRadios);

                const std::string id = args_.as_string(acre_signalArgument_id);
                const glm::vec3 tx_pos = glm::vec3(args_.as_float(acre_signalArgument_txPositionX),
                                                   args_.as_float(acre_signalArgument_txPositionY),
                                                   args_.as_float(acre_signalArgument_txPositionZ));
                const glm::vec3 tx_dir = glm::vec3(args_.as_float(acre_signalArgument_txDirectionX),
                                                   args_.as_float(acre_signalArgument_txDirectionY),
                                                   args_.as_float(acre_signalArgument_txDirectionZ));
                const std::string tx_antenna_name = args_.as_string(acre_signalArgument_txAntennaName);
                const glm::vec3 rx_pos = glm::vec3(args_.as_float(acre_signalArgument_rxPositionX),
                                                   args_.as_float(acre_signalArgument_rxPositionY),
                                                   args_.as_float(acre_signalArgument_rxPositionZ));
                const glm::vec3 rx_dir = glm::vec3(args_.as_float(acre_signalArgument_rxDirectionX),
                                                   args_.as_float(acre_signalArgument_rxDirectionY),
                                                   args_.as_float(acre_signalArgument_rxDirectionZ));
                const std::string rx_antenna_name = args_.as_string(acre_signalArgument_rxAntennaName);

                acre::signal::antenna_p tx_antenna;
                acre::signal::antenna_p rx_antenna;

                if (!acre::signal::antenna_library::get().get_antenna(tx_antenna_name, tx_antenna)) {
                    result = "[]";
                    LOG(INFO) << "MISSING ANTENNA FROM LIBRARY: " << tx_antenna_name;
                    return true;
                }

                if (!acre::signal::antenna_library::get().get_antenna(rx_antenna_name, rx_antenna)) {
                    result = "[]";
                    LOG(INFO) << "MISSING ANTENNA FROM LIBRARY: " << rx_antenna_name;
                    return true;
                }

                const float32_t frequency_MHz = args_.as_float(acre_signalArgument_frequency);
                const float32_t power_mW = args_.as_float(acre_signalArgument_power);
                const float32_t scale = args_.as_float(acre_signalArgument_terrainScaling);

                auto tx = terminal_from_args(args_, tx_pos, acre_signalArgument_txGround);
                auto rx = terminal_from_args(args_, rx_pos, acre_signalArgument_rxGround);
                // Only the PRC-343 uses this antenna. Jammer paths never set these flags.
                tx.prc343 = tx_antenna_name == "ACRE_2HALFINCH_UHF_TNC";
                rx.prc343 = rx_antenna_name == "ACRE_2HALFINCH_UHF_TNC";

                acre::signal::result signal_result;
                tre::propagation::LinkLoss breakdown;
                _propagation.process(&signal_result, tx, tx_dir, rx, rx_dir, tx_antenna, rx_antenna, frequency_MHz, power_mW, scale, omnidirectional, &breakdown);

                if (logging >= 1) {
                    LOG(INFO) << "SIGNAL LOSS " << id << ": free space " << breakdown.freeSpace << ", terrain " << breakdown.terrain
                              << ", ground cover " << breakdown.clutter << ", woodland " << breakdown.vegetation << ", building " << breakdown.building
                              << ", vehicle " << breakdown.vehicle << ", location " << breakdown.location << ", noise " << breakdown.noise << " dB";
                }

                // Sanatize numbers as arma will not be able to parse bad values (can remove if no more errors are reported)
                if (!isfinite(signal_result.result_dbm) || !isfinite(signal_result.result_v)) {
                    if (logging >= 1) { LOG(ERROR) << "Signal was NaN/infinite: " << args_.to_string() << ": " << signal_result.result_dbm << "," << signal_result.result_v; }
                    // No signal rather than a perfect one: the game treats anything below -500 dBm as none
                    signal_result.result_dbm = -999.0f;
                    signal_result.result_v = 0.0f;
                }

#ifdef DEBUG_OUTPUT
                std::stringstream filename;
                filename << "ref_" << _debug_id << ".sqf";
                ++_debug_id;
                std::ofstream demo_file("userconfig\\debug_signal\\" + filename.str());
                std::stringstream ss;
                ss.precision(16);
                ss << "[\"" << id << "\"," << std::fixed << signal_result.result_dbm << "," << std::fixed << signal_result.result_v << ",\"" << filename.str() << "\"]";
                result = ss.str();
#else
                std::stringstream ss;
                ss.precision(16);
                ss << "[\"" << id << "\"," << std::fixed << signal_result.result_dbm << "," << std::fixed << signal_result.result_v << "]";
                result = ss.str();

                if (logging >= 1) {
                    LOG(INFO) << "SIGNAL: " << args_.to_string() << signal_result.result_dbm << "," << signal_result.result_v;
                }

#endif
#ifdef DEBUG_OUTPUT
                ss << ",[" << tx_pos.x << "," << tx_pos.y << "," << tx_pos.z << "],[" << rx_pos.x << "," << rx_pos.y << "," << rx_pos.z << "],[";
                for (acre::signal::reflection reflection : signal_result.reflect_points) {
                    ss << "[" << "[" << reflection.point.x << "," << reflection.point.y << "," << reflection.point.z << "],"
                        << "[" << reflection.normal.x << "," << reflection.normal.y << "," << reflection.normal.z << "],"
                        << reflection.phase << ","
                        << reflection.reflect_coefficient << "," << reflection.path_budget_dbm << "],";
                }
                ss << "[]]";
                demo_file << "[" << ss.str() << "]";
                demo_file.close();
#endif
                return true;
            }

            // Returns ["id", level in dBm inside the receiver's channel], or [] for bad arguments
            bool process_jamming(const arguments & args_, std::string & result) {
                if (args_.size() != tre_jamArgument_numArguments) {
                    result = "[]";
                    return true;
                }

                const std::string id = args_.as_string(tre_jamArgument_id);
                const glm::vec3 jammer_pos = glm::vec3(args_.as_float(tre_jamArgument_jammerPositionX),
                                                       args_.as_float(tre_jamArgument_jammerPositionY),
                                                       args_.as_float(tre_jamArgument_jammerPositionZ));
                const glm::vec3 rx_pos = glm::vec3(args_.as_float(tre_jamArgument_rxPositionX),
                                                   args_.as_float(tre_jamArgument_rxPositionY),
                                                   args_.as_float(tre_jamArgument_rxPositionZ));
                const glm::vec3 rx_dir = glm::vec3(args_.as_float(tre_jamArgument_rxDirectionX),
                                                   args_.as_float(tre_jamArgument_rxDirectionY),
                                                   args_.as_float(tre_jamArgument_rxDirectionZ));
                const std::string rx_antenna_name = args_.as_string(tre_jamArgument_rxAntennaName);

                acre::signal::antenna_p rx_antenna;
                if (!acre::signal::antenna_library::get().get_antenna(rx_antenna_name, rx_antenna)) {
                    result = "[]";
                    LOG(INFO) << "MISSING ANTENNA FROM LIBRARY: " << rx_antenna_name;
                    return true;
                }

                const float32_t frequency_MHz = args_.as_float(tre_jamArgument_frequency);
                const tre::propagation::Terminal jammer = terminal_from_args(args_, jammer_pos, tre_jamArgument_jammerGround);
                const tre::propagation::Terminal rx = terminal_from_args(args_, rx_pos, tre_jamArgument_rxGround);

                acre::signal::result jam_result;
                tre::propagation::LinkLoss breakdown;
                _propagation.process_jammer(&jam_result, jammer, rx, rx_dir, rx_antenna, frequency_MHz, args_.as_float(tre_jamArgument_power),
                                            args_.as_float(tre_jamArgument_bandMin), args_.as_float(tre_jamArgument_bandMax),
                                            args_.as_float(tre_jamArgument_cutoff), args_.as_float(tre_jamArgument_terrainScaling),
                                            args_.as_int(tre_jamArgument_omnidirectionalRadios) != 0, &breakdown);

                float32_t level = jam_result.result_dbm;
                if (!isfinite(level)) {
                    level = -1000.0f;
                }
                if (args_.as_int(tre_jamArgument_debugEnabled) >= 1) {
                    LOG(INFO) << "JAMMING " << id << ": " << level << " dBm in channel; free space " << breakdown.freeSpace
                              << ", terrain " << breakdown.terrain << ", ground cover " << breakdown.clutter << ", woodland " << breakdown.vegetation
                              << ", building " << breakdown.building << ", vehicle " << breakdown.vehicle << ", noise " << breakdown.noise << " dB";
                }

                std::stringstream ss;
                ss.precision(16);
                ss << "[\"" << id << "\"," << std::fixed << level << "]";
                result = ss.str();
                return true;
            }

            bool peaks(const arguments & args_, const std::string &result) {
                (void) result;
                if (!_map) {
                    return true;
                }

                std::stringstream filename;
                filename << "peaks" << ".sqf";
                std::ofstream demo_file("userconfig\\debug_signal\\" + filename.str());

                std::stringstream ss;
                ss.precision(16);
                for (auto peak : _map->peaks) {
                    ss << "[" << peak.x << "," << peak.y << "," << peak.z << "],";
                }
                ss << "[]";
                demo_file << "[" << ss.str() << "]";
                demo_file.close();
                return true;
            }

            bool load_antenna(const arguments &args_, std::string &result) {
                const auto name = args_.as_string(0);
                const auto path = args_.as_string(1);
                result = "0";
                if (name.empty() || path.empty()) return true;
                acre::controller::get().enqueue_startup([this, name, path] {
                    if (!acre::signal::antenna_library::get().load_antenna(name, path)) {
                        LOG(ERROR) << "Failed to load antenna " << name << " [" << path << "]";
                        _failed_antennas.push_back(name);
                    }
                });
                result = "1"; // Accepted for loading
                return true;
            }

            // Threaded: runs after the startup queue, so every queued antenna load has finished.
            bool antenna_status(const arguments &args_, std::string &result) {
                std::stringstream ss;
                ss << "[";
                for (size_t i = 0; i < _failed_antennas.size(); ++i) {
                    if (i > 0) ss << ",";
                    std::string name = _failed_antennas[i];
                    for (size_t pos = name.find('"'); pos != std::string::npos; pos = name.find('"', pos + 2)) {
                        name.insert(pos, 1, '"');
                    }
                    ss << "\"" << name << "\"";
                }
                ss << "]";
                result = ss.str();
                return true;
            }

            bool signal_map(arguments &args_, std::string &result) {
                _signal_map_progress = 0;

                const std::string id = args_.as_string();
                const float32_t sample_size = (std::max)(std::floor(args_.as_float()), 1.0f);

                float32_t x = args_.as_float();
                float32_t y = args_.as_float();
                float32_t z = args_.as_float();
                glm::vec3 start_pos = glm::vec3(x, y, z);

                x = args_.as_float();
                y = args_.as_float();
                z = args_.as_float();
                glm::vec3 end_pos = glm::vec3(x, y, z);

                x = args_.as_float();
                y = args_.as_float();
                z = args_.as_float();
                glm::vec3 tx_pos = glm::vec3(x, y, z);

                x = args_.as_float();
                y = args_.as_float();
                z = args_.as_float();
                glm::vec3 tx_dir = glm::vec3(x, y, z);

                const float32_t tx_antenna_height = args_.as_float();
                const float32_t rx_antenna_height = args_.as_float();

                tx_pos.z += tx_antenna_height;

                const std::string tx_antenna_name = args_.as_string();
                const std::string rx_antenna_name = args_.as_string();

                const float32_t f = args_.as_float();
                const float32_t power = args_.as_float();

                const float32_t lower_sensitivity = args_.as_float();
                const float32_t upper_sensitivity = args_.as_float();
                const bool omnidirectional = args_.as_int();

                const float32_t start_x = start_pos.x;
                const float32_t start_y = start_pos.y;

                if (!_map) {
                    result = "[]";
                    return true;
                }

                // The area, cut off at the map's far edges; nothing for an area that is empty or turned around
                const float32_t map_extent = _map->cell_size() * _map->map_size();
                const float32_t width = (std::max)((std::min)(end_pos.x, map_extent) - start_x, 0.0f);
                const float32_t height = (std::max)((std::min)(end_pos.y, map_extent) - start_y, 0.0f);

                const uint32_t count_x = (int32_t)std::floor(width / sample_size);
                const uint32_t count_y = (int32_t)std::floor(height / sample_size);

                _total_signal_map_steps = count_x * count_y;

                acre::signal::antenna_p tx_antenna;
                acre::signal::antenna_p rx_antenna;

                if (!acre::signal::antenna_library::get().get_antenna(tx_antenna_name, tx_antenna)) {
                    result = "[]";
                    return true;
                }

                if (!acre::signal::antenna_library::get().get_antenna(rx_antenna_name, rx_antenna)) {
                    result = "[]";
                    return true;
                }

                uint32_t thread_count = 1;

                uint32_t y_chunk_size, y_chunk_remainder;
                if (count_y > thread_count) {
                    y_chunk_size = (uint32_t)std::floor(count_y / thread_count);
                    y_chunk_remainder = count_y % thread_count;
                } else {
                    y_chunk_size = 1;
                    thread_count = count_y;
                    y_chunk_remainder = 0;
                }
                std::vector<std::thread> thread_pool;
                std::vector<std::vector<signal_map_result>> result_sets;
                result_sets.resize(thread_count);

                for (uint32_t i = 0; i < thread_count; ++i) {
                    std::vector<signal_map_result> *result_entry = &result_sets[i];
                    result_entry->resize(static_cast<size_t>(y_chunk_size) * count_x);
                    thread_pool.push_back(std::thread(&acre::signal::controller::signal_map_chunk, this, result_entry, start_y, start_x, y_chunk_size*i, y_chunk_size, count_x, sample_size,
                        rx_antenna_height, tx_pos, tx_dir, tx_antenna, rx_antenna, f, power, 12.0f, omnidirectional));
                }

                if (y_chunk_remainder) {
                    std::vector<signal_map_result> *result_entry = &result_sets[thread_count];
                    result_entry->resize(static_cast<size_t>(y_chunk_size) * count_x);
                    thread_pool.push_back(std::thread(&acre::signal::controller::signal_map_chunk, this, result_entry, start_y, start_x, y_chunk_size*thread_count, y_chunk_remainder, count_x, sample_size,
                        rx_antenna_height, tx_pos, tx_dir, tx_antenna, rx_antenna, f, power, 12.0f, omnidirectional));
                }

                for (size_t c = 0; c < thread_pool.size(); ++c) {
                    thread_pool[c].join();
                }

                std::vector<uint8_t> png_data;
                png_data.resize(4096 * 4096 * 4);
                std::fill(png_data.begin(), png_data.end(), 0);
                int32_t c = 0;
                std::vector<signal_map_result> total_results;
                for (auto results : result_sets) {
                    int32_t y_count = 0;
                    for (uint32_t y = (c * y_chunk_size); y < (c * y_chunk_size) + y_chunk_size - 1; ++y) {
                        for (uint32_t x = 0; x < count_x; ++x) {
                            const float32_t s = results.at(static_cast<size_t>(y_count) * count_x + x).result.result_dbm;
                            const float32_t p = _get_percentage(s, lower_sensitivity, upper_sensitivity);
                            draw_square(png_data, 4096, static_cast<uint32_t>(sample_size), x, y, static_cast<uint8_t>(255.0f * (1.0f - p)), static_cast<uint8_t>(255.0f * p), 0, static_cast<uint8_t>(225.0f * p));
                        }
                        y_count++;
                    }
                    total_results.insert(std::end(total_results), std::begin(results), std::end(results));
                    c++;
                }
                lodepng::State state;
                state.encoder.auto_convert = false;
                std::vector<unsigned char> png;
                const uint32_t error = lodepng::encode(png, png_data, 4096u, 4096u, state);

                char path[FILENAME_MAX];
                _getcwd(path, sizeof(path));
                std::string output_path = std::string(path);
                output_path += "\\userconfig\\" + id + ".png";
                //GetModuleFileName(NULL, path, len);
                _signal_map_areas[id] = total_results;
                if (!error) {
                    lodepng::save_file(png, output_path.c_str());
                }
                std::string encode_path = "P:\\TexView2\\Pal2PacE.exe \"" + output_path + "\"";
                system(encode_path.c_str());
                result = "";
                return true;
            }

            void draw_square(std::vector<uint8_t> &image_, const uint32_t image_size_, const uint32_t square_size_, const uint32_t x_, const uint32_t y_, const uint8_t r_, const uint8_t g_, const uint8_t b_, const  uint8_t a_) {
                // Squares that fall past the fixed-size image are clipped; an area larger than the image
                // used to write past the end of the buffer.
                const uint64_t x_begin = static_cast<uint64_t>(x_) * square_size_;
                const uint64_t y_begin = static_cast<uint64_t>(y_) * square_size_;
                const uint64_t x_end = (std::min)(x_begin + square_size_, static_cast<uint64_t>(image_size_));
                const uint64_t y_end = (std::min)(y_begin + square_size_, static_cast<uint64_t>(image_size_));
                for (uint64_t y = y_begin; y < y_end; ++y) {
                    const size_t row = static_cast<size_t>(4u) * image_size_ * static_cast<size_t>((image_size_ - 1u) - y);
                    for (uint64_t x = x_begin; x < x_end; ++x) {
                        const size_t pixel = row + static_cast<size_t>(4u * x);
                        if (pixel + 3u >= image_.size()) {
                            return;
                        }
                        image_[pixel + 0] = r_;
                        image_[pixel + 1] = g_;
                        image_[pixel + 2] = b_;
                        image_[pixel + 3] = a_;
                    }
                }
            }

            void signal_map_chunk(std::vector<signal_map_result> *results, const float32_t start_y, const float32_t start_x, const uint32_t y_offset, const uint32_t length, const uint32_t x_size, const float32_t sample_size,
                                  const float32_t rx_antenna_height, const glm::vec3 &tx_pos_, const glm::vec3 &tx_dir_, const antenna_p &tx_antenna_, const antenna_p &rx_antenna_, const float32_t frequency_, const float32_t power_, const float32_t sinad_, const bool omnidirectional_) {
                uint32_t y_val = 0;
                for (uint32_t y = y_offset; y < y_offset+length; ++y) {
                    if (stopped()) {
                        return;
                    }
                    for (uint32_t x = 0; x < x_size; ++x) {
                        if (stopped()) {
                            return;
                        }
                        const float32_t rx_x_pos = start_x + (static_cast<float32_t>(x)*sample_size) + (sample_size / 2.0f);
                        const float32_t rx_y_pos = start_y + (static_cast<float32_t>(y)*sample_size) + (sample_size / 2.0f);
                        const float32_t z = _map->elevation(rx_x_pos, rx_y_pos) + rx_antenna_height;
                        signal_map_result result;
                        result.rx_pos = glm::vec3(rx_x_pos, rx_y_pos, z);
                        result.tx_pos = glm::vec3(tx_pos_);
                        // Open ground at both ends, as the map tool knows nothing about the surroundings
                        tre::propagation::Terminal tx;
                        tx.x = tx_pos_.x;
                        tx.y = tx_pos_.y;
                        tx.antennaAsl = tx_pos_.z;
                        tx.groundAsl = _map->elevation(tx_pos_.x, tx_pos_.y);
                        tre::propagation::Terminal rx;
                        rx.x = rx_x_pos;
                        rx.y = rx_y_pos;
                        rx.antennaAsl = z;
                        rx.groundAsl = z - rx_antenna_height;
                        _propagation.process(&result.result, tx, tx_dir_, rx, glm::vec3(0.0f, 1.0f, 0.0f), tx_antenna_, rx_antenna_, frequency_, power_, 1.0f, omnidirectional_);
                        {
                            std::lock_guard<std::mutex> lock(_signal_lock);
                            results->at(y_val * x_size + x) = result;
                        }
                    }
                    y_val++;
                    std::lock_guard<std::mutex> lock(_signal_lock);
                    _signal_map_progress += x_size;
                }
            }

            bool signal_map_progress(const arguments &args_, std::string &result) {
                (void) args_;

                std::lock_guard<std::mutex> lock(_signal_lock);
                std::stringstream ss;
                ss.precision(16);
                ss << "[" << _signal_map_progress << "," << _total_signal_map_steps << "]";
                result = ss.str();
                return true;
            }

            bool signal_map_get_sample_data(arguments &args_, std::string &result_) {
                const std::string id = args_.as_string();
                const uint32_t x = args_.as_uint32();
                const uint32_t y = args_.as_uint32();
                const uint32_t x_size = args_.as_uint32();
                const uint32_t y_size = args_.as_uint32();

                result_ = "[]";
                if (_signal_map_areas.find(id) != _signal_map_areas.end()) {
                    auto result_set = _signal_map_areas[id];
                    const uint64_t index = static_cast<uint64_t>(y) * x_size + x;
                    if (index < result_set.size()) {
                        auto result = result_set[index];
                        std::stringstream ss;
                        ss.precision(16);
                        ss << "[";
                        ss << "[" << result.tx_pos.x << "," << result.tx_pos.y << "," << result.tx_pos.z << "],";
                        ss << "[" << result.rx_pos.x << "," << result.rx_pos.y << "," << result.rx_pos.z << "],";
                        ss << result.result.result_dbm << ",";
                        ss << "[";
                        for (auto reflection : result.result.reflect_points) {
                            ss << "[";
                            ss << "[" << reflection.point.x << "," << reflection.point.y << "," << reflection.point.z << "],";
                            ss << "[" << reflection.normal.x << "," << reflection.normal.y << "," << reflection.normal.z << "],";
                            ss << reflection.phase << "," << reflection.reflect_coefficient << "," << reflection.path_budget_dbm;
                            ss << "],";
                        }
                        ss << "[]";
                        ss << "]";
                        ss << "]";
                        std::string result_string = ss.str();
                        if (result_string.length() <= 4096) {
                            result_ = ss.str();
                        }
                    }
                }
                return true;
            }
        };
        typedef std::shared_ptr<controller> controller_p;
    }
}

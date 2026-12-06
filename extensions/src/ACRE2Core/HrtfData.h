#pragma once
/*
 * TRE HRTF table, baked by tools/hrtf_bake.py from the SADIE II database (subject D1, Neumann KU100).
 * Copyright 2018, University of York, Apache License 2.0. See NOTICE.md.
 *
 * Regular grid: azimuth 0..355 in kAzimuthDegrees steps, counter-clockwise seen from above
 * (0 = front, 90 = left), elevation -90..90 in kElevationDegrees steps.
 * Only the left ear is stored; the right ear at azimuth a is the left ear at azimuth -a.
 * Filters are minimum phase (no delay); the interaural time difference is in kItd.
 */

#include <cstdint>

namespace tre {
namespace dsp {
namespace hrtf {

constexpr int kTaps = 96;
constexpr int kAzimuthDegrees = 5;
constexpr int kElevationDegrees = 10;
constexpr int kAzimuthSteps = 360 / kAzimuthDegrees;
constexpr int kElevationSteps = 180 / kElevationDegrees + 1;

extern const float kFilterScale;
extern const float kItd[kElevationSteps * kAzimuthSteps];
extern const int16_t kFilters[kElevationSteps * kAzimuthSteps * kTaps];

} // namespace hrtf
} // namespace dsp
} // namespace tre

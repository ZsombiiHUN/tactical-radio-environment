#pragma once

#include "compat.h"
#include "AudioDsp.h"

#include <x3daudio.h>

// Direction and distance cues for one voice in the world, used by TRE's enhanced audio.
struct SpatialCues {
    float distance = 0.0f;        // metres
    float listenerFacing = 1.0f;  // cos(angle between listener's view and the direction to the source)
    float talkerFacing = 1.0f;    // cos(angle between where the talker faces and the direction to the listener)
    float lateral = 0.0f;         // -1 fully left .. +1 fully right of the listener
    float cutoff = 20000.0f;      // tone (low-pass cutoff, Hz) from tre::dsp::spatialCutoff
    tre::dsp::HeadVector head;    // direction to the source relative to the listener's head (x right, y up, z forward),
                                  // including where the listener looks up or down
};

// Positions and directions in X3DAudio coordinates (left-handed: x east, y up, z north).
// isVoice: true for a talker (applies voice directivity), false for a radio loudspeaker.
SpatialCues computeSpatialCues(const X3DAUDIO_VECTOR &listenerPosition, const X3DAUDIO_VECTOR &listenerFront,
    const X3DAUDIO_VECTOR &talkerPosition, const X3DAUDIO_VECTOR &talkerFront, bool isVoice);

#include "SpatialCues.h"

#include <algorithm>
#include <cmath>

namespace {
    inline X3DAUDIO_VECTOR normalized(const X3DAUDIO_VECTOR &v, const X3DAUDIO_VECTOR &fallback) {
        const float length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        if (length < 1e-6f) {
            return fallback;
        }
        return X3DAUDIO_VECTOR(v.x / length, v.y / length, v.z / length);
    }

    inline float dot(const X3DAUDIO_VECTOR &a, const X3DAUDIO_VECTOR &b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }
}

SpatialCues computeSpatialCues(const X3DAUDIO_VECTOR &listenerPosition, const X3DAUDIO_VECTOR &listenerFront,
    const X3DAUDIO_VECTOR &talkerPosition, const X3DAUDIO_VECTOR &talkerFront, const bool isVoice) {
    // X3DAudio coordinates are left-handed: x right (east), y up, z forward (north).
    const X3DAUDIO_VECTOR toTalker(talkerPosition.x - listenerPosition.x, talkerPosition.y - listenerPosition.y, talkerPosition.z - listenerPosition.z);
    const float distance = std::sqrt(dot(toTalker, toTalker));
    const X3DAUDIO_VECTOR direction = normalized(toTalker, X3DAUDIO_VECTOR(0.0f, 0.0f, 1.0f));
    const X3DAUDIO_VECTOR front = normalized(listenerFront, X3DAUDIO_VECTOR(0.0f, 0.0f, 1.0f));

    // right = up x front
    const X3DAUDIO_VECTOR up(0.0f, 1.0f, 0.0f);
    X3DAUDIO_VECTOR right(up.y * front.z - up.z * front.y, up.z * front.x - up.x * front.z, up.x * front.y - up.y * front.x);
    right = normalized(right, X3DAUDIO_VECTOR(1.0f, 0.0f, 0.0f));

    SpatialCues cues;
    cues.distance = distance;
    cues.listenerFacing = (distance < 0.05f) ? 1.0f : dot(front, direction);
    cues.lateral = (distance < 0.05f) ? 0.0f : dot(right, direction);
    if (isVoice && distance >= 0.05f) {
        const X3DAUDIO_VECTOR mouth = normalized(talkerFront, X3DAUDIO_VECTOR(0.0f, 0.0f, 1.0f));
        cues.talkerFacing = -dot(mouth, direction); // talker facing the listener: mouth points opposite to listener->talker
    } else {
        cues.talkerFacing = 1.0f; // loudspeakers: no talker directivity
    }
    cues.cutoff = tre::dsp::spatialCutoff(distance, cues.talkerFacing, cues.listenerFacing);

    // Head frame for 3D headphone audio: forward is the full view direction (looking up or down included),
    // up is perpendicular to it in the vertical plane (same construction as CFilterPosition::getUpVector).
    const float pitch = std::asin(std::min(1.0f, std::max(-1.0f, front.y))) + 1.5707963268f;
    const float heading = std::atan2(front.x, front.z);
    const X3DAUDIO_VECTOR headUp(std::cos(pitch) * std::sin(heading), std::sin(pitch), std::cos(pitch) * std::cos(heading));
    X3DAUDIO_VECTOR headRight(headUp.y * front.z - headUp.z * front.y, headUp.z * front.x - headUp.x * front.z,
        headUp.x * front.y - headUp.y * front.x);
    headRight = normalized(headRight, right);
    if (distance < 0.05f) {
        cues.head = tre::dsp::HeadVector{};
    } else {
        cues.head.x = dot(headRight, direction);
        cues.head.y = dot(headUp, direction);
        cues.head.z = dot(front, direction);
    }
    return cues;
}

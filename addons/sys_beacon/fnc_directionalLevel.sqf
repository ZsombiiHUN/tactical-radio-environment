#include "script_component.hpp"
// A simulated handheld antenna pattern. Broad forward peak, 20 dB
// rejection at the sides, 40 dB to the rear. Angles in degrees.
params ["_level", "_offset"];
_level - 20 * (1 - cos _offset)

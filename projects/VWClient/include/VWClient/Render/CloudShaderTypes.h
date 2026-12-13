#pragma once

// The clouds, shared by C++ and Metal, so both sides agree on every byte.

#include <simd/simd.h>

/// After this the clouds repeat. The same as in CloudWeather.
enum VWCloudPeriod {
    VWCloudPeriodMetres = 65536,
    VWCloudChangePeriod = 64,
};

/// Both layers of clouds are sums of noise in finer and finer steps. At the first step this
/// many cells fill the period; each further step has twice as many.
enum VWCloudCells {
    VWLowCloudCellsX = 64,
    VWLowCloudCellsZ = 64,
    VWLowCloudSteps = 6,
    VWHighCloudCellsX = 14,
    VWHighCloudCellsZ = 30,
    VWHighCloudSteps = 5,
};

/// For the numbers of one step: which, and at which moments of change.
struct VWCloudNoise {
    unsigned int seed;
    unsigned int now;
    unsigned int next;
};

/// The state of the clouds, made by CloudView.
struct VWClouds {
    /// Added to a place in metres, for the low and the high layer, this gives the
    /// place in the pattern that the clouds are made of.
    simd_float2 pattern[2];
    float change;
    float cover;
    unsigned int seed;
};

#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <simd/simd.h>

/// Where a picture is; see PictureLibrary. Corner and size are shares of the layer, of 65535.
struct VWPicturePlace {
    /// Or VWPeopleNoPicture.
    unsigned short shelf;
    unsigned short layer;
    unsigned short corner[2];
    /// 65535 for a picture that has the layer for itself. Only that one may repeat.
    unsigned short size[2];
};

enum VWSolidity {
    VWSolid,
    /// With holes that have hard edges.
    VWCut,
    VWSeeThrough,
};

/// The look of a placed thing. PackMaker works it out.
struct VWMaterial {
    VWPicturePlace color;
    /// Across in red and up in how solid it is.
    VWPicturePlace slope;
    /// Roughness, shade and share of metal.
    VWPicturePlace mixed;
    unsigned short solidity;
    unsigned short is_two_sided;
    float cut_below;
    /// Both times what the picture says.
    float roughness;
    float metal;
    /// An amount of light, times the picture and the color of the point, and how solid it is.
    simd_float4 tint;
    simd_float3 glow;
};

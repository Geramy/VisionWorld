#pragma once

// Shared by C++ and Metal, so both sides agree on every byte. See SkinCanvas.

#include <VWClient/Render/PeopleShaderTypes.h>

#include <simd/simd.h>

enum VWSkinBuffers { VWSkinBufferSteps = 0, VWSkinBufferUsual = 1, VWSkinBufferPoints = 2 };
/// After those of people.
enum VWSkinTextures { VWSkinTexturePicture = (int)VWTextureIndexPeople + (int)VWPeoplePictureShelves };

/// As SkinTemplate::Step.
struct VWSkinStep {
    simd_float4 from;
    simd_float4 to;
    unsigned int is_turned;
};

/// The skin that a person came with, in the colors of their look.
struct VWUsualSkin {
    VWPersonPicture picture;
    simd_float3 usual;
    /// As in VWPerson.
    simd_float4 dye;
    simd_float3 growth;
    /// Among those of the person.
    unsigned int surface;
};

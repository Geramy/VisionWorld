#pragma once

// Shared by C++ and Metal, so both sides agree on every byte. Apart from ShaderTypes.h,
// as only people need it.

#include <VWClient/Render/ShaderPlaces.h>

#include <simd/simd.h>

enum VWPeopleLimits {
    VWPeopleBones = 69,
    /// Those of the face and, after them, those of the joints.
    VWPeopleShapes = 65,
    VWPeopleNoPicture = 255,
    /// As PersonColors::kParts: what never changes, pieces of clothing, skin, hair, brows and eyes.
    VWPeopleParts = 13,
    VWPeopleEyes = 12,
};

/// The picture of SkinRelief, in pixels, and how much skin it covers until it repeats.
enum VWSkinReliefSize { VWSkinReliefPixels = 512 };
#define VW_SKIN_RELIEF_METRES 0.045F

/// Nearer than this people are drawn with that relief and with wet eyes.
#define VW_CLOSE_UP_METRES 1.6F

/// The same in tools/avatar/packing/person_mesh.py.
enum VWPersonSurfaceKind {
    VWPersonCloth = 0,
    VWPersonSkin = 1,
    VWPersonHair = 2,
    VWPersonWet = 3,
};

/// As PersonFile::Point, packed.
struct VWPersonPoint {
    unsigned short place[3];
    unsigned short surface;
    short normal[2];
    unsigned short uv[2];
    unsigned char bones[4];
    unsigned char weights[4];
    /// Square roots of red, green and blue. For skin with a picture instead what it lacks: white
    /// for plain skin, less red where it is wet, less green where it is oily, less blue where it
    /// is so thin that light shines through. At the end, how much of the sky is seen.
    unsigned char tint[3];
    unsigned char shade;
};

/// As PersonFile::Move.
struct VWPersonMove {
    short offset[3];
    unsigned short shape;
};

/// As BoneFrames::Frame: three rows that take a point of the rest pose into the world.
struct VWPersonBone {
    simd_float4 rows[3];
};

/// What all people of one look and one level share.
struct VWPersonBody {
    simd_float3 low;
    simd_float3 size;
    float move_size;
    unsigned int first_point;
    unsigned int first_start;
    /// So many points move with the face. 0 for people further away.
    unsigned int moved_count;
};

/// Where PictureLibrary put a picture.
struct VWPersonPicture {
    /// From 0 on, or VWPeopleNoPicture.
    unsigned short shelf;
    unsigned short layer;
};

struct VWPersonSurface {
    unsigned int kind;
    VWPersonPicture color;
    VWPersonPicture slope;
    float roughness;
    unsigned int part;
    /// How long the whole picture would be on the person, along u and along v.
    simd_float2 metres;
    /// The color of that part on average.
    simd_float3 usual;
};

/// One person in one frame.
struct VWPerson {
    simd_float3 place;
    unsigned int first_bone;
    unsigned int first_shape;
    /// From 1, solid, to 0 for someone who stands where the viewer is. Below 0 it shows just the
    /// pixels that the same number above 0 leaves out.
    float presence;
    /// How much sun comes through the clouds to them. The graphics chip fills it in.
    float sunlight;
    /// What each part is multiplied by, or with a 1 at the end, which color it has instead.
    simd_float4 dyes[VWPeopleParts];
    /// The color of beards and of what is under the hair, where the skin gets another color.
    simd_float3 growth;
};

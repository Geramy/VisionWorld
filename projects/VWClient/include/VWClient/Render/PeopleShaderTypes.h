#pragma once

// Shared by C++ and Metal, so both sides agree on every byte. Apart from ShaderTypes.h,
// as only people need it.

#include <simd/simd.h>

enum VWPeopleBuffer {
    VWPeopleBufferPoints = 10,
    VWPeopleBufferPeople = 11,
    VWPeopleBufferBones = 12,
    VWPeopleBufferStarts = 13,
    VWPeopleBufferMoves = 14,
    VWPeopleBufferFaces = 15,
    VWPeopleBufferBody = 16,
    VWPeopleBufferSurfaces = 17,
};

enum VWPeopleLimits {
    VWPeopleBones = 65,
    VWPeopleFaceShapes = 52,
    /// Textures of one person, which follow VWPeopleFirstTexture.
    VWPeopleTextures = 28,
    VWPeopleFirstTexture = 10,
    VWPeopleNoTexture = 255,
    /// Pieces of clothing with a color of their own. Number 0 is for all that has none.
    VWPeoplePieces = 9,
};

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
    /// Square roots of red, green and blue, and how much of the sky is seen.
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

struct VWPersonSurface {
    unsigned int kind;
    unsigned int color;
    unsigned int slope;
    float roughness;
    unsigned int piece;
};

/// One person in one frame.
struct VWPerson {
    simd_float3 place;
    unsigned int first_bone;
    unsigned int first_face;
    /// From 1, solid, to 0 for someone who stands where the viewer is.
    float presence;
    /// What each piece is multiplied by.
    simd_float3 dyes[VWPeoplePieces];
};

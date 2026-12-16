#pragma once

// Shared by C++ and Metal. Every place for a buffer or a texture in the pass that draws the
// world. What is bound once for the whole picture must never be replaced by a later pass, so
// each entry says how many places it takes and the next one follows after it. The shaders
// have their samplers in their own code, except for those that the player's choice changes.

/// The simulator has no more, for buffers and for textures. A headset has more.
#define VW_PLACES_ALLOWED 31

enum VWTextureCounts {
    /// They hold the pictures of all people; see PictureLibrary. Compare pictures of hair from
    /// 2 to 10 m before there are more: with 9 or 10 the compiler took its blur for 0.
    VWPeoplePictureShelves = 8,
    /// Noises that decide where grass and soil lie; see VWGroundNoise.
    VWGroundNoises = 7,
    /// Low and high clouds.
    VWCloudLayers = 2,
    /// See VWKeptCloudPictures.
    VWKeptCloudLayers = 3,
};

#define VW_TEXTURES(name, count) VWTextureIndex##name, VWTextureIndex##name##Last = VWTextureIndex##name + (count)-1

enum VWTextureIndex {
    VW_TEXTURES(GroundDetail, 1),
    VW_TEXTURES(GroundNoise, VWGroundNoises),
    VW_TEXTURES(Clouds, VWKeptCloudLayers),
    /// What a flat thing shows: a sign, a name, a button, a map or options. Each binds its own.
    VW_TEXTURES(Picture, 1),
    VW_TEXTURES(People, VWPeoplePictureShelves),
    /// The pores and fine lines of all skin; see SkinRelief.
    VW_TEXTURES(SkinRelief, 1),
    /// Of a model from a file. Each binds its own.
    VW_TEXTURES(Slopes, 1),
    /// The look of the ground around the player; see KeptGroundPictures.
    VW_TEXTURES(KeptShares, 1),
    VW_TEXTURES(KeptTiles, 1),
    /// Directional sun depth map for 3D object-on-object and object-on-ground shadows.
    VW_TEXTURES(ShadowMap, 1),
    VWTexturePlaces,
};

#undef VW_TEXTURES

enum VWSamplerIndex { VWSamplerIndexGround };

enum VWBufferIndex {
    VWBufferIndexVertices,
    VWBufferIndexScene,
    VWBufferIndexAvatars,
    VWBufferIndexEdgeShade,
    VWBufferIndexPlates,
    /// For corners a piece of land, and for pixels where its kept pictures lie.
    VWBufferIndexLand,
    /// What a sign or a waypoint looks like. Each binds its own.
    VWBufferIndexSign,
    VWBufferIndexHoldRing,
    VWBufferIndexRoundButton,
    VWBufferIndexFlatSpace,
    VWBufferIndexButtonSide,
    VWBufferIndexMenuStrip,
    VWBufferIndexGazeArea,
    VWBufferIndexOptions,
    VWBufferIndexBorder,
    VWBufferIndexThings,
    VWMapBufferIndexSheet,
    VWMapBufferIndexPiece,
    VWMapBufferIndexDisc,
    VWMapBufferIndexMarks,
    VWMapBufferIndexTile,
    VWMapBufferIndexArea,
    VWPeopleBufferPoints,
    VWPeopleBufferPeople,
    VWPeopleBufferBones,
    VWPeopleBufferStarts,
    VWPeopleBufferMoves,
    VWPeopleBufferShapes,
    VWPeopleBufferBody,
    VWPeopleBufferSurfaces,
    /// Where a model stands, and of what it is.
    VWBufferIndexModel,
    VWBufferPlaces,
};

static_assert(VWTexturePlaces <= VW_PLACES_ALLOWED, "Too many textures for the simulator");
static_assert(VWBufferPlaces <= VW_PLACES_ALLOWED, "Too many buffers for the simulator");

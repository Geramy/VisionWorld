#pragma once

// Shared by C++ and Metal, so both sides agree on every byte.

#include <VWClient/Render/LandTypes.h>
#include <VWClient/Render/ShaderPlaces.h>

#include <simd/simd.h>

/// The layers of the ground's textures, in the order of tools/ground/make_textures.py.
enum VWGround {
    VWGroundGrass = 0,
    /// Any soft ground from further away.
    VWGroundWide = 1,
    VWGroundSoil = 2,
    VWGroundRock = 3,
    VWGroundSand = 4,
    VWGroundSnow = 5,
};

/// After this the pattern of the ground repeats.
enum VWGroundPeriod { VWGroundPeriodMetres = 1024 };

/// The noises of the ground that GroundNoise works out beforehand.
enum VWGroundNoise {
    VWGroundNoiseBroad = 0,
    VWGroundNoiseWorn = 1,
    VWGroundNoiseWornFine = 2,
    /// Patches of tiles of level 0, followed by the levels up to the coarsest.
    VWGroundNoisePatches = 3,
};

struct VWTerrainVertex {
    simd_float3 position;
    simd_float3 normal;
};

/// How high the eyes of a life-size figure are, in metres.
#define VW_FIGURE_EYE_HEIGHT 1.640F

/// One point of a figure that stands at the origin and faces -z.
struct VWFigureVertex {
    simd_float3 position;
    simd_float3 normal;
    /// How much the point follows a leg and an arm, from 0 to 1.
    float leg;
    float arm;
};

/// The soft shadow of a person is drawn as so many strips across.
enum VWSpot { VWSpotBands = 6 };
enum VWLemonBot { VWLemonBotParts = 18, VWLemonBotTiles = 4 };

/// One player in one frame.
struct VWAvatar {
    /// Where the feet are, and which way the ground faces there.
    simd_float3 position;
    simd_float3 ground_normal;
    /// How far the ground is below the feet, in a jump or in water.
    float metres_up;
    float yaw;
    float scale;
    /// How far through two steps, in radians, and how fast in metres a second.
    float stride;
    float speed;
    /// Picks the clothes, skin and hair.
    unsigned int look;
    unsigned int is_companion;
    unsigned int lemon_expression;
};

/// Leading space for the lemon, in half heights of a plate.
enum VWPlateInset { VWCompanionPlateInset = 1 };

/// A plate with text that hangs in the world and faces the viewer.
struct VWPlate {
    simd_float3 centre;
    /// From the centre to the edges.
    simd_float3 right;
    simd_float3 up;
    float opacity;
    /// How round the corners are, as a share of half the height.
    float corner;
    /// Which picture holds the text, and how much of its width and height.
    unsigned int picture;
    simd_float2 used;
    /// How green its rim shines, from 0 to 1, for someone who speaks.
    float glow;
    unsigned int is_companion;
};

enum VWEdgeShadeRings {
    /// Rings between the clear middle and the darkest edge. With so many the steps are below one of 255.
    VWEdgeShadeSteps = 16,
    VWEdgeShadeSides = 64,
    /// The corners of one ring, and of the disc in the middle, which comes first.
    VWEdgeShadeRingCorners = VWEdgeShadeSides * 6,
    /// With that disc and all that lies beyond the darkest edge.
    VWEdgeShadeCorners = (VWEdgeShadeSteps + 2) * VWEdgeShadeRingCorners,
};

/// How dark the edges of the view are, from 0 to 1, around where the head faces.
struct VWEdgeShade {
    simd_float3 forward;
    float strength;
    /// Cosines of the angles from there: clear within the first, and darkest beyond
    /// the second.
    float clear;
    float darkest;
    /// The same for the whole view.
    float darkness;
};

/// A picture in the view, from its centre to its edges.
struct VWSign {
    simd_float3 centre;
    simd_float3 right;
    simd_float3 up;
    float opacity;
};

/// The ring that fills while the player pinches and holds, from its centre to its edges.
struct VWHoldRing {
    simd_float3 centre;
    simd_float3 right;
    simd_float3 up;
    float progress;
};

/// A round button in the view.
struct VWRoundButton {
    simd_float3 centre;
    /// From the centre to the rim.
    simd_float3 right;
    simd_float3 up;
    /// The colour below its symbol, or 0 for that of all glass.
    simd_float4 disc;
    /// How high a lighter shade of that stands in it, from 0 to 1.
    float level;
    /// From 0 to 1, while a pinch is on it.
    float pressed;
    /// The layer of the texture with its symbol.
    unsigned int picture;
    float opacity;
    /// 1 for a switch that is on, otherwise 0.
    float lit;
};

/// The dark strip behind the buttons of an open bar, around the eyes. All are one long.
struct VWMenuStrip {
    /// From the eyes to the middle of its ends, along its middle line.
    simd_float3 left;
    simd_float3 right;
    /// At right angles to both.
    simd_float3 up;
    float metres;
    /// In radians.
    float half_height;
    float opacity;
};

/// A short part of the border of a piece of land, on the ground.
struct VWBorderStep {
    simd_float3 from;
    simd_float3 to;
    /// How far the light reaches up, in metres.
    float height;
};

/// The picture with the options of a thing, from its centre to its edges.
struct VWOptions {
    simd_float3 centre;
    simd_float3 right;
    simd_float3 up;
    /// From where to where a pinch is on it, from 0 at the top to 1. Negative for none.
    simd_float2 pressed;
};

/// A flat part of the picture that the player can look at and pinch.
struct VWGazeArea {
    simd_float3 centre;
    /// From the centre to the edges.
    simd_float3 right;
    simd_float3 up;
    /// The radius of its corners, in metres.
    float corner;
    /// What the headset calls it in this frame.
    unsigned int number;
};

struct VWViewUniforms {
    simd_float4x4 projection_from_world;
    simd_float4x4 world_from_clip;
    simd_float3 eye_position;
};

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

struct VWSceneUniforms {
    /// One for each eye.
    struct VWViewUniforms views[2];
    simd_float3 sun_direction;
    float sea_level;
    float time_seconds;
    struct VWClouds clouds;
    /// Added to a place in metres, this gives the place in the pattern of the ground.
    simd_float2 ground_offset;
    float ground_blur; ///< See GraphicsChoice.
    /// Between both eyes. From some metres on light looks the same from there, and is worked out once for both.
    simd_float3 middle_eye;
    /// Orthographic light-space clip matrix for the 3D directional shadow map.
    simd_float4x4 shadow_from_world;
    /// 1 while the 3D directional shadow map is active, 0 otherwise.
    float shadow_strength;
};

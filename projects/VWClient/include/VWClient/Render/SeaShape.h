#pragma once

// Shared by the app and its shaders.

/// How the surface of the sea is drawn around the player.
enum VWSea {
    VWSeaRings = 32,
    VWSeaSpokes = 64,
    VWSeaReachMetres = 11000,
    /// The same as globe::Ball::kRadiusMetres.
    VWPlanetRadiusMetres = 1440000,
};

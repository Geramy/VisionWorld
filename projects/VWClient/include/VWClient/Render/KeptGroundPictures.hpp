#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Land/PlacedPatch.hpp>
#include <VWClient/Render/GroundNoise.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/KeptGroundTypes.h>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Land/KeptGround.hpp>
#include <VWClientCore/World/Scene.hpp>

#import <Metal/Metal.h>

#include <array>

namespace vw::client {

/// Works out once how the server's land looks around the player and keeps that in pictures:
/// how much there is of each kind of ground, and the wide tiles on it. Pixels only read them.
class KeptGroundPictures {
public:
    KeptGroundPictures(id<MTLDevice> device, id<MTLLibrary> library);

    struct Look {
        const GroundTextures& textures;
        const GroundNoise& noise;
        /// How fine the pictures are; see GraphicsChoice. After a change they are made anew.
        int points_per_tile = VWKeptPoints / KeptTile::kPerSide;
    };
    struct Place {
        const Scene& scene;
        simd_float3 eye;
        /// As in VWSceneUniforms.
        simd_float2 ground_offset;
    };
    /// Before the picture. `placed` is all of `land`. Makes a few tiles in each frame, so it never costs much. True when
    /// nothing is left to do.
    bool update(id<MTLCommandBuffer> commands, const DrawnLand& land,
                std::span<const PlacedPatch> placed, const Place& place, const Look& look);

    /// What VWLandPiece says about a piece.
    [[nodiscard]] simd_float2 corner_of(const globe::PieceId& piece) const;

    /// For the land that is drawn after this.
    void bind(id<MTLRenderCommandEncoder> encoder) const;

private:
    void begin_anew(int points_per_tile);
    void move_to(const Place& place);
    void make(id<MTLComputeCommandEncoder> encoder, const KeptTile& tile, const PlacedPatch& patch,
              simd_float2 ground_offset) const;

    void finish(id<MTLCommandBuffer> commands, std::span<const PlacedPatch> placed, const Place& place, const Look& look);
    id<MTLComputePipelineState> finish_;
    id<MTLTexture> colors_;
    id<MTLTexture> leans_;
    simd_float2 finished_at_{1.0e9F, 0.0F};

    id<MTLComputePipelineState> pipeline_;
    id<MTLDevice> device_;
    int points_ = 0;
    id<MTLTexture> shares_;
    id<MTLTexture> tiles_;
    /// The same picture, one for each size.
    std::array<id<MTLTexture>, VWKeptTileLevels> tile_levels_;
    KeptGround ground_;
    /// Where the player is. The corners of the others count from this one.
    globe::PieceId here_{};
    Scene scene_;
    VWKeptGround shown_{};
    /// Only to see that it has changed.
    std::map<globe::PieceId, std::shared_ptr<const LandPatch>> patches_;
};

}  // namespace vw::client

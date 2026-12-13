#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Render/GroundNoise.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/KeptGroundTypes.h>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Land/KeptGround.hpp>
#include <VWClientCore/World/Scene.hpp>

#import <Metal/Metal.h>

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
    /// Before the picture. Makes a few tiles in each frame, so it never costs much. True when
    /// nothing is left to do.
    bool update(id<MTLCommandBuffer> commands, const DrawnLand& land, const Scene& scene,
                simd_float3 eye, const Look& look);

    /// For the land that is drawn after this.
    void bind(id<MTLRenderCommandEncoder> encoder) const;

private:
    void place(const wire::WorldPosition& origin, simd_float3 eye);
    void begin_anew(int points_per_tile);
    void make(id<MTLComputeCommandEncoder> encoder, const KeptTile& tile, const LandPatch& patch) const;

    id<MTLComputePipelineState> pipeline_;
    id<MTLDevice> device_;
    int points_ = 0;
    id<MTLTexture> shares_;
    id<MTLTexture> tiles_;
    KeptGround ground_;
    VWKeptGround shown_{};
    /// Only to see that it has changed.
    std::map<TerrainChunkId, std::shared_ptr<const LandPatch>> patches_;
};

}  // namespace vw::client

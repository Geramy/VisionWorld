#include <VWScanMaker/Model/ReadModel.hpp>

#import <ImageIO/ImageIO.h>
#import <ModelIO/ModelIO.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <cstring>

namespace vw::scan {
namespace {

using avatar::Vector3;

constexpr double kPictureQuality = 0.85;

ByteBuffer jpeg(MDLMaterial* material, MDLMaterialSemantic use) {
    MDLMaterialProperty* property = [material propertyWithSemantic:use];
    CGImageRef picture = [property.textureSamplerValue.texture imageFromTexture];
    if (picture == nullptr) {
        return {};
    }
    NSMutableData* data = [NSMutableData data];
    CGImageDestinationRef file = CGImageDestinationCreateWithData(
        (__bridge CFMutableDataRef)data, (__bridge CFStringRef)UTTypeJPEG.identifier, 1, nullptr);
    NSDictionary* options = @{(__bridge NSString*)kCGImageDestinationLossyCompressionQuality : @(kPictureQuality)};
    CGImageDestinationAddImage(file, picture, (__bridge CFDictionaryRef)options);
    const bool is_written = CGImageDestinationFinalize(file);
    CFRelease(file);
    if (!is_written) {
        return {};
    }
    const auto* bytes = static_cast<const std::byte*>(data.bytes);
    return {bytes, bytes + data.length};
}

template <std::size_t kCount>
std::array<float, kCount> value_at(MDLVertexAttributeData* data, NSUInteger index) {
    std::array<float, kCount> value{};
    std::memcpy(value.data(), static_cast<const std::byte*>(data.dataStart) + index * data.stride, sizeof value);
    return value;
}

Vector3 changed(simd_float4x4 by, const std::array<float, 3>& v, float w) {
    const simd_float4 result = simd_mul(by, simd_make_float4(v[0], v[1], v[2], w));
    return {result.x, result.y, result.z};
}

Vector3 with_length_one(const Vector3& v) {
    const simd_float3 unit = simd_normalize(simd_make_float3(v.x, v.y, v.z));
    return {unit.x, unit.y, unit.z};
}

bool add_mesh(MDLMesh* mesh, ModelLevel& level) {
    if ([mesh vertexAttributeDataForAttributeNamed:MDLVertexAttributeNormal] == nil) {
        [mesh addNormalsWithAttributeNamed:MDLVertexAttributeNormal creaseThreshold:0.0F];
    }
    MDLVertexAttributeData* points = [mesh vertexAttributeDataForAttributeNamed:MDLVertexAttributePosition
                                                                       asFormat:MDLVertexFormatFloat3];
    MDLVertexAttributeData* normals = [mesh vertexAttributeDataForAttributeNamed:MDLVertexAttributeNormal
                                                                        asFormat:MDLVertexFormatFloat3];
    MDLVertexAttributeData* places = [mesh vertexAttributeDataForAttributeNamed:MDLVertexAttributeTextureCoordinate
                                                                       asFormat:MDLVertexFormatFloat2];
    if (points == nil || normals == nil || places == nil) {
        return false;
    }
    const simd_float4x4 place = [MDLTransform globalTransformWithObject:mesh atTime:0.0];
    const auto first = static_cast<std::uint32_t>(level.points.size());
    for (NSUInteger i = 0; i < mesh.vertexCount; ++i) {
        level.points.push_back(changed(place, value_at<3>(points, i), 1.0F));
        level.normals.push_back(with_length_one(changed(place, value_at<3>(normals, i), 0.0F)));
        const std::array<float, 2> at = value_at<2>(places, i);
        // USD counts from the lower left corner, glTF from the upper left.
        level.picture_places.push_back({at[0], 1.0F - at[1]});
    }
    for (MDLSubmesh* part in mesh.submeshes) {
        if (part.geometryType != MDLGeometryTypeTriangles) {
            return false;
        }
        MDLMeshBufferMap* map = [[part indexBufferAsIndexType:MDLIndexBitDepthUInt32] map];
        const auto* corners = static_cast<const std::uint32_t*>(map.bytes);
        for (NSUInteger i = 0; i < part.indexCount; ++i) {
            level.corners.push_back(first + corners[i]);
        }
        if (level.color_picture.empty()) {
            level.color_picture = jpeg(part.material, MDLMaterialSemanticBaseColor);
            level.normal_picture = jpeg(part.material, MDLMaterialSemanticTangentSpaceNormal);
        }
    }
    return true;
}

}  // namespace

std::optional<ModelLevel> read_model(NSURL* file) {
    MDLAsset* asset = [[MDLAsset alloc] initWithURL:file];
    [asset loadTextures];
    ModelLevel level;
    for (MDLMesh* mesh in [asset childObjectsOfClass:MDLMesh.class]) {
        if (!add_mesh(mesh, level)) {
            return std::nullopt;
        }
    }
    if (level.points.empty()) {
        return std::nullopt;
    }
    return level;
}

}  // namespace vw::scan

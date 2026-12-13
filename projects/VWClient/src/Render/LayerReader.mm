#include <VWClient/Render/LayerReader.hpp>

#include <algorithm>

namespace vw::client {

PipelineFactory::Formats LayerReader::formats_of(cp_layer_renderer_t layer) {
    const auto configuration = cp_layer_renderer_get_configuration(layer);
    return {cp_layer_renderer_configuration_get_color_format(configuration),
            cp_layer_renderer_configuration_get_depth_format(configuration),
            cp_layer_renderer_properties_get_view_count(cp_layer_renderer_get_properties(layer)),
            cp_layer_renderer_configuration_get_tracking_areas_format(configuration),
            [NSUserDefaults.standardUserDefaults boolForKey:@"MeasureFrames"] != NO};
}

EyePicture LayerReader::picture_of(cp_drawable_t drawable) {
    EyePicture picture{
        .color = cp_drawable_get_color_texture(drawable, 0),
        .depth = cp_drawable_get_depth_texture(drawable, 0),
        .ground = nil,
        .rates = cp_drawable_get_rasterization_rate_map_count(drawable) > 0
                     ? cp_drawable_get_rasterization_rate_map(drawable, 0)
                     : nil,
        .eyes = {},
        .eye_count = std::min(cp_drawable_get_view_count(drawable), EyePicture::kMostEyes),
        .shown_at = cp_time_to_cf_time_interval(
            cp_frame_timing_get_presentation_time(cp_drawable_get_frame_timing(drawable)))};
    for (std::size_t i = 0; i < picture.eye_count; ++i) {
        const auto view = cp_drawable_get_view(drawable, i);
        picture.eyes[i] = {
            .head_from_eye = cp_view_get_transform(view),
            .clip_from_eye = cp_drawable_compute_projection(
                drawable, cp_axis_direction_convention_right_up_back, i),
            .viewport = cp_view_texture_map_get_viewport(cp_view_get_view_texture_map(view))};
    }
    return picture;
}

std::size_t LayerReader::pixels_of(cp_drawable_t drawable) {
    id<MTLTexture> picture = cp_drawable_get_color_texture(drawable, 0);
    const auto eyes = cp_drawable_get_view_count(drawable);
    if (cp_drawable_get_rasterization_rate_map_count(drawable) == 0) {
        return picture.width * picture.height * eyes;
    }
    id<MTLRasterizationRateMap> rates = cp_drawable_get_rasterization_rate_map(drawable, 0);
    std::size_t pixels = 0;
    for (NSUInteger layer = 0; layer < rates.layerCount; ++layer) {
        const auto size = [rates physicalSizeForLayer:layer];
        pixels += size.width * size.height;
    }
    return pixels;
}

}  // namespace vw::client

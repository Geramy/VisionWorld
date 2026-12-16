#pragma once

#include <VWScanCore/Model/Model.hpp>
#include <VWScanCore/Pack/ModelPack.hpp>

#include <VWSchemas/models/ModelFile_generated.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace vw::scan {

/// Turns the levels of a model into small points and few groups.
class ModelFileWriter {
public:
    struct Range {
        std::array<float, 2> low{};
        std::array<float, 2> size{1.0F, 1.0F};
    };
    struct Level {
        std::vector<wire::ModelPoint> points;
        std::vector<std::uint8_t> vertex_parts;
        std::vector<std::uint32_t> corners;
        std::vector<wire::ModelGroup> groups;
        float triangle_area = 0;
    };

    ModelFileWriter(const Model& model, const ModelPack& pack);

    [[nodiscard]] const wire::ModelBounds& box() const { return box_; }
    [[nodiscard]] Level level(const Model::Level& from) const;
    [[nodiscard]] wire::ModelMaterial material(std::size_t number) const;
    [[nodiscard]] std::array<float, 3> unit_pivot(const avatar::Vector3& pivot) const;
    [[nodiscard]] std::array<float, 3> unit_delta(const std::array<float, 3>& delta) const;

private:
    [[nodiscard]] wire::ModelPoint point(const Model::Level& from, std::uint32_t number, std::size_t material) const;

    const ModelPack& pack_;
    wire::ModelBounds box_;
    /// Of the places in the pictures, for each material.
    std::vector<Range> ranges_;
};

}  // namespace vw::scan

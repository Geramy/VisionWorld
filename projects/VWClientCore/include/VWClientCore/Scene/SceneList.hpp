#pragma once

#include <VWClientCore/Scene/SceneGroup.hpp>
#include <VWClientCore/Scene/SceneView.hpp>
#include <VWClientCore/Scene/ThingBlock.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::client {

/// All that is drawn with models. It finds out what is in view and how fine, and sorts it so
/// that one call draws all things with the same mesh.
///
/// Things lie in cells, which have a place in the world: when the scene gets another origin,
/// nothing has to be worked out again. Looking at them takes no memory. Only filling does,
/// when there are more things than ever before.
class SceneList {
public:
    /// The number of a cell.
    enum class Cell : std::uint32_t {};

    /// Takes the memory for so many things at once.
    explicit SceneList(std::size_t things = 0) { make_room(things); }

    [[nodiscard]] SceneModels& models() { return models_; }
    [[nodiscard]] const SceneModels& models() const { return models_; }

    /// An empty cell.
    [[nodiscard]] Cell add();
    /// Puts other things into it. Best within 1 km of `corner`, as their places are in float.
    void fill(Cell cell, const wire::WorldPosition& corner, std::span<const SceneThing> things);
    /// The thing at that place among those that the cell was filled with. Until the next fill().
    void hide(Cell cell, std::size_t place, bool is_hidden);
    /// The number may be given to a new cell.
    void remove(Cell cell);

    /// Once for each picture.
    void look(const SceneView& view);
    /// What look() found, in the order to draw it. In each group the cells come in the order
    /// of their distance, the nearest first.
    [[nodiscard]] std::span<const SceneGroup> groups() const { return groups_; }
    /// How many instances all groups have together.
    [[nodiscard]] std::size_t count() const { return seen_.size(); }
    /// Writes count() instances in the order of the groups. It never reads from `out`, which
    /// may be the memory of the graphics chip.
    void write(std::span<SceneInstance> out);

private:
    struct CellEntry {
        wire::WorldPosition corner;
        std::vector<std::uint32_t> blocks;
    };
    /// A cell that has things, in this picture.
    struct Looked {
        float metres_squared;
        std::uint32_t cell;
        CellSight sight;
    };
    struct Seen {
        std::uint32_t block;
        std::uint32_t mesh;
        std::uint8_t place;
    };

    void make_room(std::size_t things);
    void sort_cells(const SceneView& view);
    void set_blocks(CellEntry& entry, std::size_t count);
    void form_groups();

    SceneModels models_;
    std::vector<CellEntry> cells_;
    std::vector<Cell> free_cells_;
    std::vector<Looked> looked_;
    std::vector<ThingBlock> blocks_;
    /// Where the cell of each block is in the scene.
    std::vector<avatar::Vector3> corners_;
    std::vector<std::uint32_t> free_blocks_;
    std::vector<Seen> seen_;
    /// For each mesh: how many things look() found, then where the next one is written.
    std::vector<std::size_t> of_mesh_;
    std::vector<SceneGroup> groups_;
};

}  // namespace vw::client

#pragma once

#include <VWClientCore/Scene/NearThing.hpp>
#include <VWClientCore/Scene/SceneGroup.hpp>
#include <VWClientCore/Scene/SceneStand.hpp>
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
/// Things lie in cells. When the scene begins anew somewhere else, only the cells have to be
/// told where they stand now. Looking at things takes no memory. Only filling does, when
/// there are more things than ever before.
class SceneList {
public:
    /// The number of a cell.
    enum class Cell : std::uint32_t {};

    /// Takes the memory for so many things at once.
    explicit SceneList(std::size_t things = 0) { make_room(things); }

    [[nodiscard]] SceneModels& models() { return models_; }
    [[nodiscard]] const SceneModels& models() const { return models_; }

    /// An empty cell at the origin of the scene.
    [[nodiscard]] Cell add();
    void place(Cell cell, const SceneStand& stand) { entry_of(cell).stand = stand; }
    /// Puts other things into it. Best within 1 km of it, as their places are in float.
    void fill(Cell cell, std::span<const SceneThing> things);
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

    /// Calls `use(NearThing)` for all that are not hidden and have their middle so near to the
    /// viewer of the last look(), also behind them. Leaves out blocks of which even
    /// `beyond(block, filled)` metres around their things are out of view; a slot belongs to the
    /// block slot / ThingBlock::kThings.
    template <typename Beyond, typename Use>
    void each_near(float metres, const Beyond& beyond, const Use& use) const {
        ThingBlock::Places places;
        for (const auto& looked : looked_) {
            for (const auto number : cells_[looked.cell].blocks) {
                const auto& block = blocks_[number];
                const auto count = block.find_near(looked.sight, {metres, beyond(number, block.filled())}, places);
                for (std::size_t i = 0; i < count; ++i) {
                    use(NearThing{.model = block.model(places[i]),
                                  .slot = number * ThingBlock::kThings + places[i],
                                  .filled = block.filled(),
                                  .instance = block.instance(places[i], looked.sight.stand)});
                }
            }
        }
    }
    /// For how many things there is memory.
    [[nodiscard]] std::size_t room() const { return blocks_.size() * ThingBlock::kThings; }

private:
    struct CellEntry {
        SceneStand stand;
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

    [[nodiscard]] CellEntry& entry_of(Cell cell) { return cells_[static_cast<std::uint32_t>(cell)]; }
    void make_room(std::size_t things);
    void sort_cells(const SceneView& view);
    void set_blocks(CellEntry& entry, std::size_t count);
    void form_groups();

    SceneModels models_;
    std::vector<CellEntry> cells_;
    std::vector<Cell> free_cells_;
    std::vector<Looked> looked_;
    std::vector<ThingBlock> blocks_;
    /// That of the cell of each block.
    std::vector<SceneStand> stands_;
    std::vector<std::uint32_t> free_blocks_;
    std::vector<Seen> seen_;
    /// For each mesh: how many things look() found, then where the next one is written.
    std::vector<std::size_t> of_mesh_;
    std::vector<SceneGroup> groups_;
    std::uint32_t fill_count_ = 0;
};

}  // namespace vw::client

#pragma once

#include <VWClientCore/Scene/SceneGroup.hpp>
#include <VWClientCore/Scene/SceneStand.hpp>
#include <VWClientCore/Scene/SceneView.hpp>
#include <VWClientCore/Scene/ThingBlock.hpp>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <span>
#include <utility>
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
    /// The same for a cell that stays where it is. Blocks whose things are still the same go on
    /// as they are, and so does what others keep for them.
    void change(Cell cell, std::span<const SceneThing> things);
    /// The thing at that place among those that the cell was filled with. Until the next fill() or
    /// change().
    void hide(Cell cell, std::size_t place, bool is_hidden);
    /// The number may be given to a new cell.
    void remove(Cell cell);

    /// Once for each picture.
    void look(const SceneView& view);
    /// What look() found, in the order to draw it. In each group the cells come in the order
    /// of their distance, the nearest first.
    [[nodiscard]] std::span<const SceneGroup> groups() const { return groups_; }
    /// How many instances all groups have together.
    [[nodiscard]] std::size_t count() const { return count_; }
    /// Writes count() instances in the order of the groups. It never reads from `out`, which
    /// may be the memory of the graphics chip.
    void write(std::span<SceneInstance> out);

    /// Calls `use(number, block, sight)` for the blocks that have something so near to the
    /// viewer of the last look(), also behind them. Nearer cells come first. Whoever works
    /// something out for a block may keep it under its number, which is below block_count(), for
    /// as long as ThingBlock::filled() and stood() are the same.
    template <typename Use>
    void each_block_near(float metres, const Use& use) {
        for (const auto& looked : looked_) {
            for (const auto number : cells_[looked.cell].blocks) {
                if (auto& block = blocks_[number]; block.is_near(looked.sight, metres)) {
                    block.stand_at(looked.sight.stand);
                    use(number, std::as_const(block), looked.sight);
                }
            }
        }
    }
    [[nodiscard]] std::size_t block_count() const { return blocks_.size(); }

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
    /// Things of one block with the same mesh that are in view.
    struct Seen {
        const std::uint8_t* places;
        std::uint32_t count;
        std::uint32_t block;
        std::uint32_t mesh;
    };

    [[nodiscard]] CellEntry& entry_of(Cell cell) { return cells_[static_cast<std::uint32_t>(cell)]; }
    void make_room(std::size_t things);
    void sort_cells(const SceneView& view);
    void set_blocks(CellEntry& entry, std::size_t count);
    void add_seen(std::uint32_t number, const ThingChoice& choice);
    /// Only those things that are in view.
    void add_seen(std::uint32_t number, const ThingChoice& choice, const CellSight& sight);
    void form_groups();

    SceneModels models_;
    std::vector<CellEntry> cells_;
    std::vector<Cell> free_cells_;
    std::vector<Looked> looked_;
    /// They stay where they are when more are added.
    std::deque<ThingBlock> blocks_;
    std::vector<std::uint32_t> free_blocks_;
    std::vector<Seen> seen_;
    std::size_t count_ = 0;
    /// The places that `seen_` points to of blocks that are partly in view. It has room for all.
    std::vector<std::uint8_t> partly_;
    /// For each mesh: how many things look() found, then where the next one is written.
    std::vector<std::size_t> of_mesh_;
    std::vector<SceneGroup> groups_;
    std::uint32_t fill_count_ = 0;
};

}  // namespace vw::client

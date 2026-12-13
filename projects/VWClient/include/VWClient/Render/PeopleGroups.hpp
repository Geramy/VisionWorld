#pragma once

#include <VWClient/Render/PersonModel.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <span>
#include <vector>

namespace vw::client {

/// Who is drawn in one go: people with the same look, body, level and finish.
class PeopleGroups {
public:
    enum class Finish {
        Plain,
        /// One of the few so near that pores and wet eyes can be seen.
        CloseUp,
        /// Light and dyes are worked out at the corners of triangles.
        Afar,
        /// Too close to the viewer to be solid, or blocked.
        Fading,
        /// On the way from one level to another: each of both shows the pixels that the other leaves out.
        Changing,
    };

    struct Shown {
        std::size_t person;
        /// As in VWPerson.
        float presence;
    };

    struct Kind {
        const PersonModel* model;
        const PersonBody* body;
        /// Null for the one that comes with the model.
        const PersonSkin* skin;
        std::size_t level;
        Finish finish;
        /// Without it there is no hair either, whose ends hang over the chest.
        bool has_head;

        bool operator==(const Kind&) const = default;
    };

    struct Group {
        Kind kind;
        std::vector<Shown> people;
        NSUInteger first = 0;
    };

    /// Forgets everybody, also the models and bodies, which may be gone by the next picture. Only
    /// the room in memory stays.
    void clear() { count_ = 0; }
    void add(const Kind& kind, Shown shown);
    [[nodiscard]] std::span<Group> all() { return std::span{groups_}.first(count_); }

    void draw(id<MTLRenderCommandEncoder> encoder, id<MTLRenderPipelineState> pipeline, PersonModel::Part part,
              Finish finish) const;

private:
    /// Those after the first `count_` are only room for later.
    std::vector<Group> groups_;
    std::size_t count_ = 0;
};

}  // namespace vw::client

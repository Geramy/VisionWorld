#pragma once

#include <VWSchemas/terrain/PieceId_generated.h>
#include <VWShared/Globe/PieceId.hpp>

namespace vw::packets {

struct PieceWire {
    [[nodiscard]] static wire::PieceId write(const globe::PieceId& piece) {
        return {piece.patch, piece.level, piece.column, piece.row};
    }
    /// May be a piece that does not exist.
    [[nodiscard]] static globe::PieceId read(const wire::PieceId& piece) {
        return {.patch = piece.patch(), .level = piece.level(), .column = piece.column(), .row = piece.row()};
    }
};

}  // namespace vw::packets

#pragma once

#include <VWScanCore/Model/GlbReader.hpp>
#include <VWScanCore/Model/ModelReading.hpp>

#include <string_view>

namespace vw::scan {

/// All formats that can be read.
class ModelFormats {
public:
    /// `ending` is that of the file's name, in small letters and without the dot.
    [[nodiscard]] static ModelReading read(ByteView file, std::string_view ending,
                                           const ModelLimits& limits = {}) {
        return read_with<GlbReader>(file, ending, limits);
    }

private:
    /// The first reader that knows the file reads it, so name those first that cannot be wrong.
    template <typename... Readers>
    [[nodiscard]] static ModelReading read_with(ByteView file, std::string_view ending,
                                                const ModelLimits& limits) {
        ModelReading reading{{}, ModelTrouble::kNotKnown};
        static_cast<void>(
            ((Readers::knows(file, ending) && (reading = Readers::read(file, limits), true)) || ...));
        return reading;
    }
};

}  // namespace vw::scan

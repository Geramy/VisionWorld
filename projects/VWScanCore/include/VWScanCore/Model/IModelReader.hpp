#pragma once

#include <VWScanCore/Model/ModelCheck.hpp>
#include <VWScanCore/Model/ModelReading.hpp>
#include <VWShared/Core/Bytes.hpp>

#include <string_view>

namespace vw::scan {

/// Thrown by readers only; IModelReader::read catches it.
struct ModelStop {
    ModelTrouble why;
};

/// Reads one format of files that a stranger may have made. To add a format, write its reader
/// and name it in ModelFormats.
template <typename Derived>
class IModelReader {
public:
    /// `ending` is that of the file's name, in small letters and without the dot.
    [[nodiscard]] static bool knows(ByteView file, std::string_view ending) {
        return Derived::do_knows(file, ending);
    }

    [[nodiscard]] static ModelReading read(ByteView file, const ModelLimits& limits = {}) {
        try {
            if (file.size() > limits.file_bytes) {
                return {{}, ModelTrouble::kFileTooLarge};
            }
            ModelReading reading{Derived::do_read(file, limits), ModelTrouble::kNone};
            reading.trouble = ModelCheck::trouble_with(reading.model, limits);
            return reading.trouble == ModelTrouble::kNone ? reading : ModelReading{{}, reading.trouble};
        } catch (const ModelStop& stop) {
            return {{}, stop.why};
        }
    }

private:
    friend Derived;
    IModelReader() = default;
};

}  // namespace vw::scan

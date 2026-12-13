#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWLand/Office/ModelUse.hpp>
#include <VWShared/Files/FileKind.hpp>

#include <algorithm>
#include <optional>
#include <set>
#include <vector>

namespace vw::server {

/// The files of all models that people may see. Remembers them until the models change.
class NeededFiles {
public:
    void models_changed() { files_.reset(); }

    /// What `file` is. Empty when no model needs it.
    [[nodiscard]] std::optional<files::FileKind> kind_of(const Sha256::Digest& file, const land::LandBooks& books) {
        if (!in(books).contains(file)) {
            return std::nullopt;
        }
        return books.models.contains(file) ? files::FileKind::Model : files::FileKind::Page;
    }

    /// Those of a model that was taken away. Others keep the pages that they share with it.
    [[nodiscard]] std::vector<Sha256::Digest> only_of(const land::ImportedModel& model,
                                                      const land::LandBooks& books) {
        std::vector<Sha256::Digest> files{model.key()};
        for (const auto& page : model.pages) {
            if (!in(books).contains(page.file)) {
                files.push_back(page.file);
            }
        }
        return files;
    }

private:
    [[nodiscard]] const std::set<Sha256::Digest>& in(const land::LandBooks& books) {
        return files_ ? *files_ : files_.emplace(land::ModelUse{books}.files());
    }

    std::optional<std::set<Sha256::Digest>> files_;
};

}  // namespace vw::server

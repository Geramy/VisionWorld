#pragma once

#include <VWScanCore/Model/Model.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Sha256.hpp>

#include <cstddef>
#include <vector>

namespace vw::client {

/// What an import leaves behind: one file for the model and one for each page of its pictures,
/// each named by its content. Files that are already in the world need not be sent again.
struct ImportFiles {
    struct File {
        Sha256::Digest name{};
        ByteBuffer bytes;
    };

    File model;
    std::vector<File> pages;
    /// How much of the pages shows a picture that is used.
    double used_share = 0;

    /// May take some seconds, so not on a thread that draws. The model has its true size.
    /// Without bytes when the system could not pack a page.
    [[nodiscard]] static ImportFiles make(scan::Model model);

    [[nodiscard]] std::size_t bytes() const;
};

}  // namespace vw::client

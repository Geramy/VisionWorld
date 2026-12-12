#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWShared/Land/LandOwner.hpp>
#include <VWShared/Land/Subject.hpp>

#include <string>

namespace vw::server {

/// What people read in place of a number. Empty for what is not there any more.
class LandNames {
public:
    /// `books` must outlive this.
    explicit LandNames(const land::LandBooks& books) : books_(books) {}

    [[nodiscard]] std::string of(const land::LandOwner& owner) const;
    /// The group, also when only a role in it is meant. Empty for friends and for everyone.
    [[nodiscard]] std::string of(const land::Subject& subject) const;

private:
    const land::LandBooks& books_;
};

}  // namespace vw::server

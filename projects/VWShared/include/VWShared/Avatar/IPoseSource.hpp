#pragma once

#include <VWShared/Avatar/BodyPose.hpp>

namespace vw::avatar {

/// CRTP base of everything that finds out about a pose: the headset, the hands, the
/// voice, the video of the face, a recording. Derived provides:
///   static constexpr BodyPart kPart;
///   Certainty do_certainty() const;        // Rest while it knows nothing
///   void do_write(BodyPose& pose) const;   // only what belongs to kPart
template <typename Derived>
class IPoseSource {
public:
    /// Writes its part, unless the pose already knows that part better. So the order
    /// of the sources does not matter. Says whether it wrote.
    bool write_to(BodyPose& pose) const {
        const auto certainty = self().do_certainty();
        if (certainty == Certainty::Rest || certainty < pose.certainty(Derived::kPart)) {
            return false;
        }
        self().do_write(pose);
        pose.set_certainty(Derived::kPart, certainty);
        return true;
    }

protected:
    IPoseSource() = default;
    ~IPoseSource() = default;
    IPoseSource(const IPoseSource&) = default;
    IPoseSource& operator=(const IPoseSource&) = default;

private:
    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

}  // namespace vw::avatar

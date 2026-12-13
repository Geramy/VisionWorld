#pragma once

#include <VWPhysics/Core/Handles.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Globe/Place.hpp>

#include <cstdint>
#include <map>
#include <vector>

namespace vw::loose {

/// Where everybody stands, as the physics needs it. A person is a body in there only while
/// something loose is near, so crowds cost nothing.
class People {
public:
    struct Person {
        physics::BodyId body{};
        globe::Place before;
        globe::Place feet;
        bool is_in_world = false;
    };

    /// For a tick. Someone who went further than any walk is put there without a way between.
    Person& stand(PlayerId who, const globe::Place& feet);
    [[nodiscard]] Person* find(PlayerId who);
    /// The number of their body is free again afterwards.
    void leave(PlayerId who);

    /// In the same order on every machine.
    [[nodiscard]] std::map<PlayerId, Person>& all() { return people_; }

private:
    /// Above all numbers of things.
    static constexpr std::uint32_t kFirstBody = 0x8000'0000;

    std::map<PlayerId, Person> people_;
    std::vector<physics::BodyId> free_;
};

}  // namespace vw::loose

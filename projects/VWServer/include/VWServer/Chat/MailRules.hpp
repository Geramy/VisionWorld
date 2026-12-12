#pragma once

#include <VWLand/Mail/Letter.hpp>
#include <VWLand/Mail/Mail.hpp>
#include <VWLand/People/People.hpp>
#include <VWShared/Chat/Refusal.hpp>

#include <optional>
#include <vector>

namespace vw::server {

/// Who may write to whom, and who may read what.
class MailRules {
public:
    explicit MailRules(const land::People& people) : people_(people) {}

    /// Why someone may not write to `audience`, which is a friend or a group. Nobody can
    /// tell a person who blocked them from one who ended the friendship.
    [[nodiscard]] std::optional<chat::Refusal> refusal_for(PersonId writer,
                                                           const chat::Audience& audience) const;

    /// All who would get a message of `writer`, whom refusal_for() let write. Blocks do not
    /// change it, so that they cannot be told from how long the server takes.
    [[nodiscard]] std::vector<PersonId> readers_of(PersonId writer,
                                                   const chat::Audience& audience) const;

    /// Whether `reader` may see it now. Much can have changed since it was written.
    [[nodiscard]] bool may_read(PersonId reader, const land::Mail& mail) const;

private:
    const land::People& people_;
};

}  // namespace vw::server

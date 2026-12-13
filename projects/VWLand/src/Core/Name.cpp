#include <VWLand/Core/Name.hpp>

#include <VWShared/Text/PlainText.hpp>
#include <VWShared/Text/RudeWords.hpp>

namespace vw::land {

bool is_name(std::string_view text) {
    return !text.empty() && text.size() <= kMaxNameBytes &&
           PlainText::from(text, PlainText::Lines::One) == text && !RudeWords::are_in_name(text);
}

}  // namespace vw::land

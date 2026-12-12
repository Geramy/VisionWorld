#include <VWLand/Core/Name.hpp>

#include <VWShared/Text/PlainText.hpp>

namespace vw::land {

bool is_name(std::string_view text) {
    return !text.empty() && text.size() <= kMaxNameBytes &&
           PlainText::from(text, PlainText::Lines::One) == text;
}

}  // namespace vw::land

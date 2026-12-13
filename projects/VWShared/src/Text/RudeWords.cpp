#include <VWShared/Text/RudeWords.hpp>

#include <VWShared/Text/PlainText.hpp>
#include <VWWords/RudeWordTable_generated.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace vw {
namespace {

constexpr int kRude = 2;
constexpr int kStrong = 3;
constexpr int kWorst = 4;
/// Of the phrases in the list that are worth finding.
constexpr std::size_t kMostWords = 6;
/// Of single letters that are read as one word.
constexpr std::size_t kMostSpelled = 16;

bool is_letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool is_digit(char c) { return c >= '0' && c <= '9'; }
/// Also parts of letters that are not ASCII, so that a word with one is no other word.
bool is_in_word(char c) {
    return is_letter(c) || is_digit(c) || c == '@' || c == '$' || c == '*' || (c & 0x80) != 0;
}
char lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

char meant_by(char c) {
    switch (c) {
        case '0': return 'o';
        case '1': return 'i';
        case '3': return 'e';
        case '4':
        case '@': return 'a';
        case '5':
        case '$': return 's';
        case '7': return 't';
        default: return c;
    }
}

struct Word {
    std::size_t begin = 0;
    std::size_t end = 0;
    /// In lower case.
    std::string text;
};

std::vector<Word> words_in(std::string_view text) {
    std::vector<Word> words;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (!is_in_word(text[i])) {
            continue;
        }
        if (words.empty() || words.back().end != i) {
            words.push_back({.begin = i, .end = i, .text = {}});
        }
        words.back().text += lower(text[i]);
        words.back().end = i + 1;
    }
    return words;
}

/// With at most `most` of the same letter in a row.
std::string shortened(const std::string& word, std::size_t most) {
    std::string shorter;
    for (const char c : word) {
        const auto same = shorter.size() - std::min(shorter.size(), shorter.find_last_not_of(c) + 1);
        if (same < most) {
            shorter += c;
        }
    }
    return shorter;
}

/// 0 when it is not in the list.
int severity_of(const std::string& word) {
    if (const auto star = word.find('*'); star != std::string::npos) {
        const auto found = std::ranges::find_if(words::kRudeWords, [&](const auto& rude) {
            return star != 0 && rude.text.size() == word.size() &&
                   std::ranges::equal(rude.text, word,
                                      [](char is, char has) { return has == '*' || has == is; });
        });
        return found == words::kRudeWords.end() ? 0 : found->severity;
    }
    const auto found =
        std::ranges::lower_bound(words::kRudeWords, word, {}, &words::RudeWord::text);
    return found == words::kRudeWords.end() || found->text != word ? 0 : found->severity;
}

int severity_with_tricks(const std::string& word) {
    auto letters = word;
    std::ranges::transform(letters, letters.begin(), meant_by);
    auto worst = std::max(severity_of(word), severity_of(letters));
    for (const std::size_t most : {std::size_t{1}, std::size_t{2}}) {
        // Only longer rows than any word has were meant to hide one.
        if (shortened(letters, 2) != letters) {
            worst = std::max(worst, severity_of(shortened(letters, most)));
        }
    }
    if (worst == 0 && letters.size() > 3 && letters.ends_with('s')) {
        letters.pop_back();
        worst = severity_of(letters);
    }
    return worst;
}

struct Rude {
    std::size_t begin = 0;
    std::size_t end = 0;
    int severity = 0;
};

std::vector<Rude> rude_in(std::string_view text) {
    std::vector<Rude> all;
    const auto words = words_in(text);
    for (std::size_t first = 0; first < words.size(); ++first) {
        std::string phrase;
        std::string spelled;
        for (auto last = first; last < words.size(); ++last) {
            const auto& word = words[last].text;
            const auto count = last - first + 1;
            const auto is_spelled =
                spelled.size() == count - 1 && word.size() == 1 && count <= kMostSpelled;
            spelled += is_spelled ? word : "";
            if (count > kMostWords && !is_spelled) {
                break;
            }
            phrase += (phrase.empty() ? "" : " ") + word;
            const auto severity =
                std::max(severity_with_tricks(phrase),
                         is_spelled && count > 2 ? severity_with_tricks(spelled) : 0);
            if (severity != 0) {
                all.push_back({words[first].begin, words[last].end, severity});
            }
        }
    }
    return all;
}

/// Puts a space where a new word begins in "NewWord", as names are often written so.
std::string spaced(std::string_view name) {
    std::string words;
    for (const char c : name) {
        if (c >= 'A' && c <= 'Z' && !words.empty() && is_letter(words.back()) &&
            lower(words.back()) == words.back()) {
            words += ' ';
        }
        words += c;
    }
    return words;
}

/// Only for the worst, as ordinary words contain many of the others.
bool is_worst_inside(std::string_view name) {
    constexpr std::size_t kFewestLetters = 5;
    std::string letters;
    for (const char c : name) {
        if (is_in_word(c)) {
            letters += meant_by(lower(c));
        }
    }
    return std::ranges::any_of(words::kRudeWords, [&](const auto& rude) {
        return rude.severity == kWorst && rude.text.size() >= kFewestLetters &&
               letters.find(rude.text) != std::string::npos;
    });
}

}  // namespace

std::string RudeWords::covered(std::string_view text) {
    constexpr std::string_view kDot = "\xE2\x80\xA2";
    std::vector<bool> is_covered(text.size(), false);
    for (const auto& rude : rude_in(text)) {
        if (rude.severity >= kRude) {
            std::fill(is_covered.begin() + static_cast<std::ptrdiff_t>(rude.begin),
                      is_covered.begin() + static_cast<std::ptrdiff_t>(rude.end), true);
        }
    }
    std::string shown;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (!is_covered[i] || !is_in_word(text[i])) {
            shown += text[i];
        } else if ((text[i] & 0xC0) != 0x80) {
            shown += kDot;
        }
    }
    return shown;
}

bool RudeWords::are_in_name(std::string_view name) {
    const auto is_strong = [](std::string_view text) {
        return std::ranges::any_of(rude_in(text),
                                   [](const Rude& rude) { return rude.severity >= kStrong; });
    };
    return is_strong(name) || is_strong(spaced(name)) || is_worst_inside(name);
}

}  // namespace vw

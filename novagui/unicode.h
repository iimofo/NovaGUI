#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

struct _SBParagraph;

namespace tinygui {
enum class TextDirection { Auto, LTR, RTL };

std::vector<std::size_t> graphemeBoundaries(std::string_view text);
TextDirection paragraphDirection(std::string_view text, TextDirection requested = TextDirection::Auto);

namespace detail {
struct Codepoint { int value; std::size_t end; };
Codepoint decode(std::string_view text, std::size_t offset);
std::string encode(unsigned int codepoint);
std::string sanitizeText(std::string_view text, bool multiline);
bool paragraphSeparator(int codepoint);
int wordClass(int codepoint);
bool lineOpportunity(int codepoint);
struct BidiRun { std::size_t start, length; bool rtl; };

class BidiParagraph {
public:
    BidiParagraph(std::string_view text, TextDirection direction);
    ~BidiParagraph();
    BidiParagraph(const BidiParagraph&) = delete;
    BidiParagraph& operator=(const BidiParagraph&) = delete;

    TextDirection direction() const { return base; }
    std::vector<BidiRun> runs(std::size_t start, std::size_t length) const;
private:
    const ::_SBParagraph* paragraph = nullptr;
    TextDirection base = TextDirection::LTR;
};
}
}

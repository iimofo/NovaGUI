#include "unicode.h"

#include <SheenBidi/SheenBidi.h>
#include <utf8proc.h>

namespace tinygui {
namespace detail {
Codepoint decode(std::string_view text, std::size_t offset) {
    utf8proc_int32_t codepoint = 0;
    const auto bytes = utf8proc_iterate(reinterpret_cast<const utf8proc_uint8_t*>(text.data()) + offset,
        static_cast<utf8proc_ssize_t>(text.size() - offset), &codepoint);
    if (bytes <= 0) return {0xfffd, offset + 1};
    return {codepoint, offset + static_cast<std::size_t>(bytes)};
}

std::string encode(unsigned int codepoint) {
    if (codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff)) return {};
    unsigned char bytes[4];
    const auto count = utf8proc_encode_char(static_cast<utf8proc_int32_t>(codepoint), bytes);
    return {reinterpret_cast<const char*>(bytes), static_cast<std::size_t>(count)};
}

bool paragraphSeparator(int codepoint) {
    return utf8proc_get_property(codepoint)->bidi_class == UTF8PROC_BIDI_CLASS_B;
}

std::string sanitizeText(std::string_view text, bool multiline) {
    std::string result;
    result.reserve(text.size());
    for (std::size_t offset = 0; offset < text.size();) {
        auto cp = decode(text, offset);
        offset = cp.end;
        if (cp.value == '\r' && offset < text.size() && text[offset] == '\n') ++offset;
        const auto* property = utf8proc_get_property(cp.value);
        if (paragraphSeparator(cp.value) || cp.value == 0x2028) {
            if (!multiline) result += ' ';
            else result += encode(cp.value == '\r' ? '\n' : cp.value);
        } else if (cp.value == '\t') {
            result += multiline ? '\t' : ' ';
        } else if (property->category != UTF8PROC_CATEGORY_CC) {
            result += encode(cp.value);
        }
    }
    return result;
}

int wordClass(int codepoint) {
    const auto type = utf8proc_category(codepoint);
    if (type >= UTF8PROC_CATEGORY_ZS && type <= UTF8PROC_CATEGORY_ZP) return 0;
    if (codepoint == '\t' || codepoint == '\n') return 0;
    if ((codepoint >= 0x2e80 && codepoint <= 0x9fff)
        || (codepoint >= 0x20000 && codepoint <= 0x323af)) return 2;
    if ((type >= UTF8PROC_CATEGORY_LU && type <= UTF8PROC_CATEGORY_NO)
        || type == UTF8PROC_CATEGORY_PC) return 1;
    return 2;
}

bool lineOpportunity(int cp) {
    return (wordClass(cp) == 0 && cp != 0xa0 && cp != 0x202f)
        || cp == '-' || cp == 0x2010 || cp == 0x200b
        || (cp >= 0x2e80 && cp <= 0x9fff) || (cp >= 0xac00 && cp <= 0xd7af)
        || (cp >= 0x20000 && cp <= 0x323af);
}

BidiParagraph::BidiParagraph(std::string_view text, TextDirection direction)
    : base(direction == TextDirection::RTL ? TextDirection::RTL : TextDirection::LTR) {
    if (text.empty()) return;
    const SBCodepointSequence sequence{SBStringEncodingUTF8, const_cast<char*>(text.data()), text.size()};
    const auto algorithm = SBAlgorithmCreate(&sequence);
    if (!algorithm) return;
    const SBLevel level = direction == TextDirection::Auto ? SBLevelDefaultLTR
        : static_cast<SBLevel>(direction == TextDirection::RTL);
    paragraph = SBAlgorithmCreateParagraph(algorithm, 0, text.size(), level);
    SBAlgorithmRelease(algorithm);
    if (paragraph) base = (SBParagraphGetBaseLevel(paragraph) & 1) ? TextDirection::RTL : TextDirection::LTR;
}

BidiParagraph::~BidiParagraph() {
    if (paragraph) SBParagraphRelease(paragraph);
}

std::vector<BidiRun> BidiParagraph::runs(std::size_t start, std::size_t length) const {
    if (!length) return {};
    const auto line = paragraph ? SBParagraphCreateLine(paragraph, start, length) : nullptr;
    if (!line) return {{start, length, base == TextDirection::RTL}};
    const auto* runs = SBLineGetRunsPtr(line);
    std::vector<BidiRun> result;
    result.reserve(SBLineGetRunCount(line));
    for (SBUInteger i = 0; i < SBLineGetRunCount(line); ++i)
        result.push_back({runs[i].offset, runs[i].length, (runs[i].level & 1) != 0});
    SBLineRelease(line);
    return result;
}
}

std::vector<std::size_t> graphemeBoundaries(std::string_view text) {
    std::vector<std::size_t> result{0};
    if (text.empty()) return result;
    auto previous = detail::decode(text, 0);
    utf8proc_int32_t state = 0;
    while (previous.end < text.size()) {
        const auto current = detail::decode(text, previous.end);
        if (utf8proc_grapheme_break_stateful(previous.value, current.value, &state))
            result.push_back(previous.end);
        previous = current;
    }
    result.push_back(text.size());
    return result;
}

TextDirection paragraphDirection(std::string_view text, TextDirection requested) {
    return detail::BidiParagraph(text, requested).direction();
}
}

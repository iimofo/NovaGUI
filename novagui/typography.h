#pragma once

#include <filesystem>
#include <string_view>
#include <span>
#include "unicode.h"

namespace tinygui {

enum class FontWeight { Regular = 400, Medium = 500, Semibold = 600, Bold = 700 };

struct FontStyle {
    float size = 14.0f;
    FontWeight weight = FontWeight::Regular;
    bool ligatures = true;
    TextDirection direction = TextDirection::Auto;
    std::string_view language{};
};

inline constexpr FontStyle BODY_FONT{14};
inline constexpr FontStyle BUTTON_FONT{14};
inline constexpr FontStyle MENU_FONT{13};
inline constexpr FontStyle SIDEBAR_FONT{14};
inline constexpr FontStyle SECTION_FONT{20, FontWeight::Semibold};
inline constexpr FontStyle HEADING_FONT{28, FontWeight::Semibold};
inline constexpr FontStyle CAPTION_FONT{12};

struct TextMetrics {
    float width = 0;
    float height = 0;
    float baseline = 0;
    float descent = 0;
    float lineHeight = 0;
};

struct VisualCluster {
    std::size_t start, end, line;
    float left, right;
    bool rtl;
};

struct VisualLine {
    std::size_t start, end;
    float width, offset;
    TextDirection direction;
};

struct TextLayout {
    TextMetrics metrics;
    std::vector<VisualLine> lines;
    std::vector<VisualCluster> clusters;
};

// Metrics are in logical pixels. Height describes the line box, including descenders.
TextMetrics measureText(std::string_view text, FontStyle style = BODY_FONT);
TextLayout layoutText(std::string_view text, FontStyle style = BODY_FONT,
    float wrapWidth = 0, float alignmentWidth = 0);
const char* fontFamily(FontWeight weight = FontWeight::Regular);
// An empty path restores automatic platform font selection.
bool setFontFile(const std::filesystem::path& path);

namespace detail {
inline constexpr FontStyle INPUT_FONT{14, FontWeight::Regular, false};
void setFontDensity(float x, float y);
void releaseFontAtlas();
void drawText(float x, float y, std::string_view text, FontStyle style,
    float red, float green, float blue, float alpha, float wrapWidth = 0, float alignmentWidth = 0);
float textCaretPositions(std::string_view text, FontStyle style, std::span<float> positions);
}
}

namespace tinygui { struct AtlasStats { std::size_t pages, glyphs; }; AtlasStats atlasStats(); }

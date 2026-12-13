#include "typography.h"

#include "detail/draw_list.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MULTIPLE_MASTERS_H
#include <hb.h>
#include <hb-ot.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <compare>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <vector>

namespace tinygui {
namespace detail {
extern const unsigned char fallbackFont[];
extern const std::size_t fallbackFontSize;
}

namespace {
namespace fs = std::filesystem;
constexpr int atlasSize = 1024;
constexpr FT_Int32 glyphFlags = FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP;

struct Face {
    std::vector<unsigned char> bytes;
    FT_Face handle = nullptr;
    hb_font_t* shaper = nullptr;

    ~Face() {
        if (shaper) hb_font_destroy(shaper);
        if (handle) FT_Done_Face(handle);
    }
};

void selectWeight(FT_Library library, FT_Face face, FontWeight weight) {
    FT_MM_Var* variations = nullptr;
    if (FT_Get_MM_Var(face, &variations)) return;
    std::vector<FT_Fixed> values;
    values.reserve(variations->num_axis);
    for (FT_UInt i = 0; i < variations->num_axis; ++i) {
        const auto& axis = variations->axis[i];
        values.push_back(axis.tag == FT_MAKE_TAG('w', 'g', 'h', 't')
            ? std::clamp(static_cast<FT_Fixed>(weight) * 65536L, axis.minimum, axis.maximum)
            : axis.def);
    }
    FT_Set_Var_Design_Coordinates(face, variations->num_axis, values.data());
    FT_Done_MM_Var(library, variations);
}

std::vector<fs::path> fontRoots() {
#ifdef _WIN32
    std::vector<fs::path> roots;
    if (const auto* windir = _wgetenv(L"WINDIR")) roots.push_back(fs::path(windir) / "Fonts");
    if (const auto* local = _wgetenv(L"LOCALAPPDATA"))
        roots.push_back(fs::path(local) / "Microsoft/Windows/Fonts");
#else
#ifdef __APPLE__
    std::vector<fs::path> roots{"/System/Library/Fonts", "/Library/Fonts"};
    if (const auto* home = std::getenv("HOME")) roots.push_back(fs::path(home) / "Library/Fonts");
#else
    std::vector<fs::path> roots{"/usr/share/fonts", "/usr/local/share/fonts"};
    if (const auto* home = std::getenv("HOME")) {
        roots.push_back(fs::path(home) / ".local/share/fonts");
        roots.push_back(fs::path(home) / ".fonts");
    }
    if (const auto* xdg = std::getenv("XDG_DATA_HOME")) roots.push_back(fs::path(xdg) / "fonts");
#endif
#endif
    return roots;
}

std::map<std::string, fs::path> discoverFonts() {
    std::map<std::string, fs::path> files;
    for (const auto& root : fontRoots()) {
        std::error_code error;
        fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, error);
        for (const fs::recursive_directory_iterator end; !error && it != end; it.increment(error)) {
            if (!it->is_regular_file(error) || error) {
                error.clear();
                continue;
            }
#ifdef _WIN32
            const auto filename = it->path().filename().u8string();
            std::string name(filename.begin(), filename.end());
#else
            auto name = it->path().filename().string();
#endif
            for (char& c : name) {
                if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
            }
            if (name.ends_with(".ttf") || name.ends_with(".otf") || name.ends_with(".ttc"))
                files.try_emplace(std::move(name), it->path());
        }
    }
    return files;
}

struct AtlasPage {
    Texture texture;
    int x = 1, y = 1, rowHeight = 0;

    bool place(int w, int h, int& left, int& top) {
        if (x + w >= atlasSize) {
            x = 1;
            y += rowHeight + 2;
            rowHeight = 0;
        }
        if (y + h >= atlasSize) return false;
        left = x;
        top = y;
        x += w + 2;
        rowHeight = std::max(rowHeight, h);
        return true;
    }
};

struct Glyph {
    int page = -1;
    int x = 0, y = 0, w = 0, h = 0;
    int left = 0, top = 0;
};

struct PositionedGlyph {
    Glyph glyph;
    float x, baseline;
};

struct GlyphKey {
    FontWeight weight;
    bool fallback;
    FT_F26Dot6 size;
    FT_UInt index;
    auto operator<=>(const GlyphKey&) const = default;
};

unsigned nextCodepoint(std::string_view text, std::size_t& offset) {
    const auto lead = static_cast<unsigned char>(text[offset++]);
    if (lead < 0x80) return lead;
    const int count = lead >= 0xf0 ? 3 : lead >= 0xe0 ? 2 : 1;
    if (lead < 0xc2 || lead > 0xf4 || text.size() - offset < static_cast<std::size_t>(count))
        return 0xfffd;
    unsigned result = lead & (0x7f >> (count + 1));
    for (int i = 0; i < count; ++i) {
        const auto byte = static_cast<unsigned char>(text[offset + i]);
        if ((byte & 0xc0) != 0x80) return 0xfffd;
        result = (result << 6) | (byte & 0x3f);
    }
    if ((count == 2 && result < 0x800) || (count == 3 && result < 0x10000)
        || result > 0x10ffff || (result >= 0xd800 && result <= 0xdfff)) return 0xfffd;
    offset += count;
    return result;
}

class Typography {
public:
    Typography() : files(discoverFonts()) { FT_Init_FreeType(&library); }

    ~Typography() {
        primary.clear();
        fallback.clear();
        if (library) FT_Done_FreeType(library);
    }

    Face& face(FontWeight weight, bool embedded = false) {

        auto& slots = embedded ? fallback : primary;
        if (const auto loaded = slots.find(weight); loaded != slots.end()) return loaded->second;
        auto& slot = slots.try_emplace(weight).first->second;
        if (!library) return slot;
        if (!embedded) {
            const auto path = custom.empty() ? defaultPath(weight) : custom;
            if (!path.empty()) open(slot, path);
        }
        if (!slot.handle) {
            slot.bytes.clear();
            FT_New_Memory_Face(library, detail::fallbackFont,
                static_cast<FT_Long>(detail::fallbackFontSize), 0, &slot.handle);
        }
        if (slot.handle) {
            selectWeight(library, slot.handle, weight);
            const auto* data = slot.bytes.empty() ? detail::fallbackFont : slot.bytes.data();
            const auto size = slot.bytes.empty() ? detail::fallbackFontSize : slot.bytes.size();
            auto* blob = hb_blob_create(reinterpret_cast<const char*>(data),
                static_cast<unsigned>(size), HB_MEMORY_MODE_READONLY, nullptr, nullptr);
            auto* hbFace = hb_face_create(blob, 0);
            slot.shaper = hb_font_create(hbFace);
            hb_ot_font_set_funcs(slot.shaper);
            const hb_variation_t variation{HB_TAG('w', 'g', 'h', 't'), static_cast<float>(weight)};
            hb_font_set_variations(slot.shaper, &variation, 1);
            hb_face_destroy(hbFace);
            hb_blob_destroy(blob);
        }
        return slot;
    }

    bool setFile(const fs::path& path) {
        if (!library) return false;
        if (!path.empty()) {
            Face test;
            if (!open(test, path)) return false;
        }
        release();
        primary.clear();
        custom = path;
        return true;
    }

    void release() {
        pages.clear();
        glyphs.clear();
    }

    void density(float x, float y) {
        x = std::clamp(x, 0.25f, 8.0f);
        y = std::clamp(y, 0.25f, 8.0f);
        if (sx != x || sy != y || pages.size() > 10) release();
        sx = x;
        sy = y;
    }

    TextMetrics layout(std::string_view text, FontStyle style,
        std::span<float> positions = {}, std::vector<PositionedGlyph>* quads = nullptr) {
        auto& primaryFace = face(style.weight);
        const auto currentFace = primaryFace.handle;
        if (!currentFace) return {};
        const float size = std::clamp(std::isfinite(style.size) ? style.size : BODY_FONT.size, 1.0f, 256.0f);
        const auto logicalSize = static_cast<FT_F26Dot6>(std::lround(size * 64));
        setSize(currentFace, logicalSize);
        const auto scaleY = currentFace->size->metrics.y_scale;
        const float ascent = FT_MulFix(currentFace->ascender, scaleY) / (64 * sy);
        const float descent = -FT_MulFix(currentFace->descender, scaleY) / (64 * sy);
        const float lineHeight = std::max(ascent + descent,
            FT_MulFix(currentFace->height, scaleY) / (64 * sy));
        TextMetrics metrics{0, lineHeight, ascent + (lineHeight - ascent - descent) * 0.5f,
            descent, lineHeight};
        float pen = 0;
        float baseline = metrics.baseline;
        Face* backup = nullptr;
        std::unique_ptr<hb_buffer_t, decltype(&hb_buffer_destroy)> buffer(hb_buffer_create(), hb_buffer_destroy);
        const auto shape = [&](Face& selected, std::string_view run, std::size_t start, bool tab) {
            hb_buffer_reset(buffer.get());
            hb_buffer_add_utf8(buffer.get(), run.data(), static_cast<int>(run.size()), 0, static_cast<int>(run.size()));
            hb_buffer_guess_segment_properties(buffer.get());
            hb_font_set_scale(selected.shaper, logicalSize, logicalSize);
            constexpr hb_feature_t noLigatures[] = {
                {HB_TAG('l', 'i', 'g', 'a'), 0, 0, HB_FEATURE_GLOBAL_END},
                {HB_TAG('c', 'l', 'i', 'g'), 0, 0, HB_FEATURE_GLOBAL_END}
            };
            hb_shape(selected.shaper, buffer.get(), style.ligatures ? nullptr : noLigatures,
                style.ligatures ? 0 : static_cast<unsigned>(std::size(noLigatures)));
            unsigned count = 0;
            const auto* info = hb_buffer_get_glyph_infos(buffer.get(), &count);
            const auto* placements = hb_buffer_get_glyph_positions(buffer.get(), nullptr);
            std::map<unsigned, float> clusters;
            for (unsigned n = 0; n < count; ++n) {
                const auto& placement = placements[n];
                if (!positions.empty()) clusters.try_emplace(info[n].cluster, pen);
                if (quads && !tab) {
                    const auto& glyph = getGlyph(selected.handle,
                        {style.weight, &selected != &primaryFace, logicalSize, info[n].codepoint});
                    if (glyph.page >= 0) {
                        quads->push_back({glyph, pen + placement.x_offset / 64.0f,
                            baseline - placement.y_offset / 64.0f});
                    }
                }
                pen += placement.x_advance / 64.0f * (tab ? 4 : 1);
            }
            if (start < positions.size()) {
                for (auto it = clusters.begin(); it != clusters.end(); ++it) {
                    const auto next = std::next(it);
                    const auto end = next == clusters.end() ? run.size() : next->first;
                    for (auto offset = it->first; offset < end && start + offset < positions.size(); ++offset)
                        positions[start + offset] = it->second;
                }
            }
        };

        for (std::size_t offset = 0; offset < text.size();) {
            const auto start = offset;
            const auto codepoint = nextCodepoint(text, offset);
            if (codepoint == '\r' || codepoint == '\n') {
                if (start < positions.size()) positions[start] = pen;
                if (codepoint == '\n') {
                    metrics.width = std::max(metrics.width, pen);
                    metrics.height += lineHeight;
                    baseline += lineHeight;
                    pen = 0;
                }
                continue;
            }
            if (codepoint == '\t') {
                shape(primaryFace, " ", start, true);
                continue;
            }
            const bool missing = !FT_Get_Char_Index(currentFace, codepoint);
            while (offset < text.size()) {
                auto next = offset;
                const auto cp = nextCodepoint(text, next);
                if (cp == '\r' || cp == '\n' || cp == '\t'
                    || missing != (FT_Get_Char_Index(currentFace, cp) == 0)) break;
                offset = next;
            }
            if (missing && !backup) {
                backup = &face(style.weight, true);
                if (backup->handle) setSize(backup->handle, logicalSize);
            }
            auto& selected = missing && backup->handle ? *backup : primaryFace;
            shape(selected, text.substr(start, offset - start), start, false);
        }
        if (text.size() < positions.size()) positions[text.size()] = pen;
        metrics.width = std::max(metrics.width, pen);
        return metrics;
    }

    void draw(float x, float y, std::string_view text, FontStyle style,
        float red, float green, float blue, float alpha) {
        if (text.empty()) return;
        std::vector<PositionedGlyph> quads;
        layout(text, style, {}, &quads);
        for (const auto& quad : quads) {
            const auto& glyph = quad.glyph;
            const Rect rect{x + quad.x + glyph.left / sx, y + quad.baseline - glyph.top / sy,
                glyph.w / sx, glyph.h / sy};
            const Rect uv{static_cast<float>(glyph.x) / atlasSize, static_cast<float>(glyph.y) / atlasSize,
                static_cast<float>(glyph.w) / atlasSize, static_cast<float>(glyph.h) / atlasSize};
            detail::texturedQuad(rect, pages[glyph.page].texture, uv, {red, green, blue, alpha});
        }
    }

private:
    bool open(Face& slot, const fs::path& path) const {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        const auto size = file ? static_cast<std::streamoff>(file.tellg()) : 0;
        if (size <= 0 || size > 128 * 1024 * 1024) return false;
        slot.bytes.resize(static_cast<std::size_t>(size));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char*>(slot.bytes.data()), size)) return false;
        if (FT_New_Memory_Face(library, slot.bytes.data(), static_cast<FT_Long>(size), 0, &slot.handle))
            return false;
        if (FT_IS_SCALABLE(slot.handle) && !FT_Select_Charmap(slot.handle, FT_ENCODING_UNICODE))
            return true;
        FT_Done_Face(slot.handle);
        slot.handle = nullptr;
        return false;
    }

    fs::path defaultPath(FontWeight weight) const {
        const auto find = [&](const char* name) -> fs::path {
            const auto found = files.find(name);
            return found == files.end() ? fs::path{} : found->second;
        };
#ifdef _WIN32
        if (auto path = find("seguivar.ttf"); !path.empty()) return path;
        switch (weight) {
            case FontWeight::Bold: return find("segoeuib.ttf");
            case FontWeight::Semibold: return find("seguisb.ttf");
            case FontWeight::Medium: return {};
            case FontWeight::Regular: return find("segoeui.ttf");
        }
#elif defined(__APPLE__)
        if (weight == FontWeight::Regular) return find("helvetica.ttc");
#else
        if (auto path = find("notosans-variablefont_wdth,wght.ttf"); !path.empty()) return path;
        if (weight == FontWeight::Regular) {
            if (auto path = find("notosans-regular.ttf"); !path.empty()) return path;
            return find("dejavusans.ttf");
        }
        if (weight == FontWeight::Bold) {
            if (auto path = find("notosans-bold.ttf"); !path.empty()) return path;
            return find("dejavusans-bold.ttf");
        }
#endif
        return {};
    }

    void setSize(FT_Face face, FT_F26Dot6 size) const {
        FT_Set_Char_Size(face, std::lround(size * sx), std::lround(size * sy), 72, 72);
    }

    const Glyph& getGlyph(FT_Face face, GlyphKey key) {
        auto [it, inserted] = glyphs.try_emplace(key);
        auto& entry = it->second;
        if (!inserted) return entry;
        if (FT_Load_Glyph(face, key.index, glyphFlags)) return entry;



        if (FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL)) return entry;
        const auto& bitmap = face->glyph->bitmap;
        if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY || !bitmap.width || !bitmap.rows
            || bitmap.width >= atlasSize - 2 || bitmap.rows >= atlasSize - 2) return entry;

        entry.w = bitmap.width;
        entry.h = bitmap.rows;
        if (pages.empty() || !pages.back().place(entry.w, entry.h, entry.x, entry.y)) {
            const std::vector<unsigned char> clear(atlasSize * atlasSize);
            auto texture = detail::makeTexture(atlasSize, atlasSize, detail::TextureFormat::Coverage, clear.data());
            if (!texture) {
                glyphs.erase(it);
                static const Glyph unavailable{};
                return unavailable;
            }
            auto& page = pages.emplace_back();
            page.texture = std::move(texture);
            page.place(entry.w, entry.h, entry.x, entry.y);
        }
        entry.page = static_cast<int>(pages.size()) - 1;
        entry.left = face->glyph->bitmap_left;
        entry.top = face->glyph->bitmap_top;
        std::vector<unsigned char> pixels(entry.w * entry.h);
        for (int row = 0; row < entry.h; ++row) {
            const auto* source = bitmap.buffer + static_cast<std::ptrdiff_t>(row) * bitmap.pitch;
            std::copy_n(source, entry.w, pixels.data() + row * entry.w);
        }
        if (!detail::updateTexture(pages.back().texture, entry.x, entry.y, entry.w, entry.h, pixels.data())) {
            entry.page = -1;
        }
        return entry;
    }

    FT_Library library = nullptr;
    std::map<std::string, fs::path> files;
    fs::path custom;
    std::map<FontWeight, Face> primary, fallback;
    std::map<GlyphKey, Glyph> glyphs;
    std::vector<AtlasPage> pages;
    float sx = 1, sy = 1;
};

Typography& typography() {
    static Typography engine;
    return engine;
}
}

TextMetrics measureText(std::string_view text, FontStyle style) {
    return typography().layout(text, style);
}

const char* fontFamily(FontWeight weight) {
    const auto face = typography().face(weight).handle;
    return face && face->family_name ? face->family_name : "";
}

bool setFontFile(const std::filesystem::path& path) { return typography().setFile(path); }

namespace detail {
void setFontDensity(float x, float y) { typography().density(x, y); }
void releaseFontAtlas() { typography().release(); }

void drawText(float x, float y, std::string_view text, FontStyle style,
    float red, float green, float blue, float alpha) {
    typography().draw(x, y, text, style, red, green, blue, alpha);
}

float textCaretPositions(std::string_view text, FontStyle style, std::span<float> positions) {
    return typography().layout(text, style, positions).width;
}
}
}

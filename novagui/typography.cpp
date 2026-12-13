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
#include <tuple>
#include <utility>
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
    std::uintptr_t face;
    FT_F26Dot6 size;
    FT_UInt index;
    auto operator<=>(const GlyphKey&) const = default;
};

class Typography {
public:
    Typography() : files(discoverFonts()) { FT_Init_FreeType(&library); }

    ~Typography() {
        primary.clear();
        fallback.clear();
        systemFallback.clear();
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
        if (slot.handle) prepare(slot, weight);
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

    AtlasStats stats() const { return {pages.size(), glyphs.size()}; }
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


    TextLayout layout(std::string_view text, FontStyle style, float wrapWidth = 0,
        float alignmentWidth = 0, std::vector<PositionedGlyph>* quads = nullptr) {
        auto& primaryFace = face(style.weight);
        if (!primaryFace.handle) return {};
        const float size = std::clamp(std::isfinite(style.size) ? style.size : BODY_FONT.size, 1.0f, 256.0f);
        const auto logicalSize = static_cast<FT_F26Dot6>(std::lround(size * 64));
        setSize(primaryFace.handle, logicalSize);
        const auto scaleY = primaryFace.handle->size->metrics.y_scale;
        const float ascent = FT_MulFix(primaryFace.handle->ascender, scaleY) / (64 * sy);
        const float descent = -FT_MulFix(primaryFace.handle->descender, scaleY) / (64 * sy);
        const float lineHeight = std::max(ascent + descent,
            FT_MulFix(primaryFace.handle->height, scaleY) / (64 * sy));
        TextLayout result;
        result.metrics = {0, 0, ascent + (lineHeight - ascent - descent) * 0.5f, descent, lineHeight};
        std::unique_ptr<hb_buffer_t, decltype(&hb_buffer_destroy)> buffer(hb_buffer_create(), hb_buffer_destroy);

        std::size_t paragraphStart = 0;
        while (true) {
            auto paragraphEnd = paragraphStart;
            while (paragraphEnd < text.size()) {
                const auto cp = detail::decode(text, paragraphEnd);
                if (detail::paragraphSeparator(cp.value)) break;
                paragraphEnd = cp.end;
            }
            const auto paragraph = text.substr(paragraphStart, paragraphEnd - paragraphStart);
            const auto boundaries = graphemeBoundaries(paragraph);
            const detail::BidiParagraph bidi(paragraph, style.direction);

            auto shapeLine = [&](std::size_t start, std::size_t end, bool emit, TextLayout& target) {
                float pen = 0;
                const auto firstQuad = quads ? quads->size() : 0;
                const auto firstCluster = target.clusters.size();
                const auto line = target.lines.size();
                const auto baseline = result.metrics.baseline + line * lineHeight;

                for (const auto& run : bidi.runs(start, end - start)) {
                    struct Segment { std::size_t start, end; hb_script_t script; Face* font; bool tab; };
                    std::vector<Segment> segments;
                    const auto runEnd = run.start + run.length;
                    auto neutral = [](hb_script_t script) {
                        return script == HB_SCRIPT_COMMON || script == HB_SCRIPT_INHERITED
                            || script == HB_SCRIPT_UNKNOWN;
                    };
                    hb_script_t activeScript = HB_SCRIPT_COMMON;
                    for (std::size_t i = run.start; i < runEnd;) {
                        const auto cp = detail::decode(paragraph, i);
                        const auto script = hb_unicode_script(hb_unicode_funcs_get_default(), cp.value);
                        if (!neutral(script)) { activeScript = script; break; }
                        i = cp.end;
                    }

                    for (auto at = run.start; at < runEnd;) {
                        const auto next = std::upper_bound(boundaries.begin(), boundaries.end(), at);
                        const auto limit = next == boundaries.end() ? runEnd : std::min(*next, runEnd);
                        const auto cp = detail::decode(paragraph, at);
                        const auto script = hb_unicode_script(hb_unicode_funcs_get_default(), cp.value);
                        if (!neutral(script)) activeScript = script;
                        auto fallbackScript = activeScript;
                        if (activeScript == HB_SCRIPT_HAN && style.language.starts_with("ja"))
                            fallbackScript = HB_SCRIPT_HIRAGANA;
                        if (activeScript == HB_SCRIPT_HAN && style.language.starts_with("ko"))
                            fallbackScript = HB_SCRIPT_HANGUL;
                        auto& selected = chooseFace(primaryFace, style.weight, paragraph.substr(at, limit - at), fallbackScript);
                        const bool tab = cp.value == '\t';
                        if (!segments.empty() && segments.back().font == &selected
                            && segments.back().script == activeScript && !tab && !segments.back().tab) {
                            segments.back().end = limit;
                        } else {
                            segments.push_back({at, limit, activeScript, &selected, tab});
                        }
                        at = limit;
                    }
                    if (run.rtl) std::reverse(segments.begin(), segments.end());
                    for (const auto& segment : segments) {
                        auto& selected = *segment.font;
                        setSize(selected.handle, logicalSize);
                        hb_font_set_scale(selected.shaper, logicalSize, logicalSize);
                        hb_buffer_reset(buffer.get());
                        hb_buffer_set_direction(buffer.get(), run.rtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
                        hb_buffer_set_script(buffer.get(), segment.script);
                        hb_buffer_set_language(buffer.get(), style.language.empty() ? hb_language_get_default()
                            : hb_language_from_string(style.language.data(), static_cast<int>(style.language.size())));
                        if (segment.tab) hb_buffer_add_utf8(buffer.get(), " ", 1, 0, 1);
                        else hb_buffer_add_utf8(buffer.get(), paragraph.data(), static_cast<int>(paragraph.size()),
                            static_cast<unsigned>(segment.start), static_cast<int>(segment.end - segment.start));
                        constexpr hb_feature_t noLigatures[] = {
                            {HB_TAG('l','i','g','a'), 0, 0, HB_FEATURE_GLOBAL_END},
                            {HB_TAG('c','l','i','g'), 0, 0, HB_FEATURE_GLOBAL_END}
                        };
                        hb_shape(selected.shaper, buffer.get(), style.ligatures ? nullptr : noLigatures,
                            style.ligatures ? 0 : 2);
                        unsigned count = 0;
                        const auto* info = hb_buffer_get_glyph_infos(buffer.get(), &count);
                        const auto* placements = hb_buffer_get_glyph_positions(buffer.get(), nullptr);
                        std::map<std::size_t, std::pair<float, float>> boxes;
                        for (unsigned n = 0; n < count; ++n) {
                            const auto& placement = placements[n];
                            const auto cluster = segment.tab ? segment.start : info[n].cluster;
                            const auto step = placement.x_advance / 64.0f * (segment.tab ? 4 : 1);
                            auto& box = boxes.try_emplace(cluster, pen, pen).first->second;
                            box.second = pen + step;
                            if (emit && quads && !segment.tab) {
                                const auto& glyph = getGlyph(selected.handle, {reinterpret_cast<std::uintptr_t>(&selected),
                                    logicalSize, info[n].codepoint});
                                if (glyph.page >= 0) quads->push_back({glyph, pen + placement.x_offset / 64.0f,
                                    baseline - placement.y_offset / 64.0f});
                            }
                            pen += step;
                        }
                        for (auto it = boxes.begin(); it != boxes.end(); ++it) {
                            const auto next = std::next(it);
                            const auto boxEnd = next == boxes.end() ? segment.end : next->first;
                            const auto begin = std::lower_bound(boundaries.begin(), boundaries.end(), it->first);
                            const auto finish = std::lower_bound(begin, boundaries.end(), boxEnd);
                            const auto steps = finish - begin;
                            for (auto b = begin; b != finish; ++b) {
                                const float index = static_cast<float>(b - begin);
                                const float u = index / steps, v = (index + 1) / steps;
                                const auto [left, right] = it->second;
                                target.clusters.push_back({paragraphStart + *b, paragraphStart + *(b + 1), line,
                                    std::lerp(left, right, run.rtl ? 1 - v : u),
                                    std::lerp(left, right, run.rtl ? 1 - u : v), run.rtl});
                            }
                        }
                    }
                }
                const float offset = bidi.direction() == TextDirection::RTL ? std::max(0.0f, alignmentWidth - pen) : 0;
                for (std::size_t i = firstCluster; i < target.clusters.size(); ++i) {
                    target.clusters[i].left += offset;
                    target.clusters[i].right += offset;
                }
                if (emit && quads) {
                    for (std::size_t i = firstQuad; i < quads->size(); ++i) (*quads)[i].x += offset;
                }
                target.lines.push_back({paragraphStart + start, paragraphStart + end, pen, offset, bidi.direction()});
                target.metrics.width = std::max(target.metrics.width, pen);
            };

            auto lineStart = std::size_t{};
            while (true) {
                auto lineEnd = lineStart;
                while (lineEnd < paragraph.size()) {
                    const auto cp = detail::decode(paragraph, lineEnd);
                    if (cp.value == 0x2028) break;
                    lineEnd = cp.end;
                }
                if (wrapWidth <= 0 || lineStart == lineEnd) {
                    shapeLine(lineStart, lineEnd, true, result);
                } else {
                    TextLayout probe;
                    shapeLine(lineStart, lineEnd, false, probe);
                    std::sort(probe.clusters.begin(), probe.clusters.end(),
                        [](const VisualCluster& a, const VisualCluster& b) { return a.start < b.start; });
                    auto begin = static_cast<std::size_t>(std::lower_bound(boundaries.begin(), boundaries.end(), lineStart)
                        - boundaries.begin());
                    const auto last = static_cast<std::size_t>(std::lower_bound(boundaries.begin(), boundaries.end(), lineEnd)
                        - boundaries.begin());
                    while (begin < last) {
                        float width = 0;
                        std::size_t end = begin, preferred = begin;
                        auto cluster = std::lower_bound(probe.clusters.begin(), probe.clusters.end(), paragraphStart + boundaries[begin],
                            [](const VisualCluster& c, std::size_t byte) { return c.start < byte; });
                        while (end < last) {
                            float advance = 0;
                            if (cluster != probe.clusters.end() && cluster->start == paragraphStart + boundaries[end]) {
                                advance = cluster->right - cluster->left;
                                ++cluster;
                            }
                            if (end > begin && width + advance > wrapWidth) {
                                if (preferred > begin) end = preferred;
                                break;
                            }
                            width += advance;
                            if (detail::lineOpportunity(detail::decode(paragraph, boundaries[end]).value)) preferred = end + 1;
                            ++end;
                        }
                        shapeLine(boundaries[begin], boundaries[end], true, result);
                        begin = end;
                    }
                }
                if (lineEnd == paragraph.size()) break;
                lineStart = detail::decode(paragraph, lineEnd).end;
            }

            if (paragraphEnd == text.size()) break;
            paragraphStart = detail::decode(text, paragraphEnd).end;
            if (text[paragraphEnd] == '\r' && paragraphStart < text.size() && text[paragraphStart] == '\n') ++paragraphStart;
        }
        result.metrics.height = result.lines.size() * lineHeight;
        return result;
    }

    void draw(float x, float y, std::string_view text, FontStyle style, float red, float green,
        float blue, float alpha, float wrapWidth, float alignmentWidth) {
        if (text.empty()) return;
        std::vector<PositionedGlyph> quads;
        layout(text, style, wrapWidth, alignmentWidth, &quads);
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

    void prepare(Face& slot, FontWeight weight) {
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

    Face& chooseFace(Face& main, FontWeight weight, std::string_view cluster, hb_script_t script) {
        const auto covers = [&](const Face& font) {
            if (!font.handle) return false;
            for (std::size_t i = 0; i < cluster.size();) {
                const auto cp = detail::decode(cluster, i);
                i = cp.end;
                const auto category = hb_unicode_general_category(hb_unicode_funcs_get_default(), cp.value);
                if (category == HB_UNICODE_GENERAL_CATEGORY_FORMAT || cp.value == '\t'
                    || (cp.value >= 0xfe00 && cp.value <= 0xfe0f)
                    || (cp.value >= 0xe0100 && cp.value <= 0xe01ef)) continue;
                if (!FT_Get_Char_Index(font.handle, cp.value)) return false;
            }
            return true;
        };
        if (covers(main)) return main;
        auto& bundled = face(weight, true);
        if (covers(bundled)) return bundled;
        const auto key = std::tuple{weight, script, std::string(cluster)};
        if (const auto cached = fallbackMatches.find(key); cached != fallbackMatches.end())
            return cached->second ? *cached->second : main;
        std::initializer_list<const char*> names{};
        static const auto arabic = {"tahoma.ttf", "arabtype.ttf", "arial.ttf", "geeza pro.ttc",
            "notosansarabic-regular.ttf", "notonaskharabic-regular.ttf", "dejavusans.ttf"};
        static const auto japanese = {"yugothr.ttc", "meiryo.ttc", "hiragino sans w3.ttc", "notosanscjk-regular.ttc", "notosansjp-regular.otf", "msyh.ttc"};
        static const auto korean = {"malgun.ttf", "apple sd gothic neo.ttc", "notosanskr-regular.otf",
            "notosanscjk-regular.ttc", "nanumgothic.ttf"};
        static const auto han = {"msyh.ttc", "simsun.ttc", "pingfang.ttc", "stheiti light.ttc",
            "notosanscjk-regular.ttc", "notosanssc-regular.otf", "wenquanyi zen hei.ttc", "yugothr.ttc"};
        static const auto other = {"seguisym.ttf", "arial.ttf", "dejavusans.ttf", "arial unicode.ttf",
            "notosanssymbols2-regular.ttf", "tahoma.ttf"};
        if (script == HB_SCRIPT_ARABIC) names = arabic;
        else if (script == HB_SCRIPT_HIRAGANA || script == HB_SCRIPT_KATAKANA) names = japanese;
        else if (script == HB_SCRIPT_HANGUL) names = korean;
        else if (script == HB_SCRIPT_HAN || script == HB_SCRIPT_BOPOMOFO) names = han;
        else names = other;
        const auto findFace = [&](const fs::path& path) -> Face* {
            const auto faceKey = std::pair{path, weight};
            const auto found = systemFallback.find(faceKey);
            if (found != systemFallback.end())
                return covers(found->second) ? &found->second : nullptr;

            // Probe one file at a time. Retain rasterizer and shaping data only
            // for a face that covers the entire grapheme.
            Face candidate;
            if (!open(candidate, path) || !covers(candidate)) return nullptr;
            auto& stored = systemFallback.try_emplace(faceKey).first->second;
            stored.bytes.swap(candidate.bytes);
            stored.handle = std::exchange(candidate.handle, nullptr);
            prepare(stored, weight);
            return &stored;
        };
        Face* selected = nullptr;
        for (const auto* name : names) {
            const auto path = files.find(name);
            if (path != files.end() && (selected = findFace(path->second))) break;
        }
        if (!selected) {
            for (const auto& [name, path] : files)
                if ((selected = findFace(path))) break;
        }
        if (fallbackMatches.size() >= 4096) fallbackMatches.clear();
        fallbackMatches.emplace(key, selected);
        return selected ? *selected : main;
    }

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
    std::map<std::pair<fs::path, FontWeight>, Face> systemFallback;
    std::map<std::tuple<FontWeight, hb_script_t, std::string>, Face*> fallbackMatches;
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
    return typography().layout(text, style).metrics;
}

TextLayout layoutText(std::string_view text, FontStyle style, float wrapWidth, float alignmentWidth) {
    return typography().layout(text, style, wrapWidth, alignmentWidth);
}

const char* fontFamily(FontWeight weight) {
    const auto face = typography().face(weight).handle;
    return face && face->family_name ? face->family_name : "";
}

AtlasStats atlasStats() { return typography().stats(); }

bool setFontFile(const std::filesystem::path& path) { return typography().setFile(path); }

namespace detail {
void setFontDensity(float x, float y) { typography().density(x, y); }
void releaseFontAtlas() { typography().release(); }

void drawText(float x, float y, std::string_view text, FontStyle style,
    float red, float green, float blue, float alpha, float wrapWidth, float alignmentWidth) {
    typography().draw(x, y, text, style, red, green, blue, alpha, wrapWidth, alignmentWidth);
}

float textCaretPositions(std::string_view text, FontStyle style, std::span<float> positions) {
    const auto layout = layoutText(text, style);
    for (const auto& cluster : layout.clusters) {
        for (auto i = cluster.start; i < std::min(cluster.end, positions.size()); ++i)
            positions[i] = cluster.rtl ? cluster.right : cluster.left;
    }
    if (text.size() < positions.size() && !layout.lines.empty()) positions[text.size()] = layout.lines.back().width;
    return layout.metrics.width;
}
}
}

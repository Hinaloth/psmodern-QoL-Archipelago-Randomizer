// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace psmodern::app::retro {
inline constexpr int width = 256, height = 192, glyph_height = 10;
inline constexpr std::uint32_t white = 0xffffffff, black = 0xff000000,
    gold = 0xfff7d358, grey = 0xff9aa2b1, cyan = 0xff66d9ff, rule = 0xff4a4e5a;
enum class Align { left, right, center };

// The caller supplies the Japanese ROM after cartridge identification.
// Bitmaps are decoded once and owned by the font.
class JapaneseFont {
public:
    struct Bitmap {
        int width{};
        std::array<std::uint8_t, glyph_height> rows{};
    };

    explicit JapaneseFont(std::span<const std::uint8_t> verified_rom);
    const Bitmap* glyph(char32_t character) const;

private:
    std::array<Bitmap, U'\u30fc' - U'\u3000' + 1> glyphs_{};
    std::array<Bitmap, 6> opening_{};
};

// Selects the font on this thread for both measurement and drawing. Nested
// scopes restore the previous font, and nullptr selects the ordinary font.
class ScopedJapaneseFont {
public:
    explicit ScopedJapaneseFont(const JapaneseFont* font);
    ~ScopedJapaneseFont();
    ScopedJapaneseFont(const ScopedJapaneseFont&) = delete;
    ScopedJapaneseFont& operator=(const ScopedJapaneseFont&) = delete;

private:
    const JapaneseFont* previous_;
};

// UTF-8. The anchor y is the cap line; accents occupy the two pixels above.
// Alignment uses the exact width without a trailing inter-letter gap.
bool has_glyph(char32_t character);
// Byte length of the first rendered glyph in a nonempty UTF-8 string.
unsigned glyph_bytes(std::string_view input);
int text_width(std::string_view line);
// Archipelago (ap/core/slot.h, toned()): private-use code points U+E001 to
// U+E004 draw the following letters in an item's tone (progression, useful,
// filler, trap) and U+E000 returns to the line's own colour. They take no
// room; a plain line never holds them. Progression gold, useful blue, filler
// grey, trap red (maintainer decision, 2026-12-27); the gold is deeper than a
// selected row's and the grey more neutral than an unavailable row's.
inline constexpr std::uint32_t tone_progression=0xffffbe1f, tone_useful=0xff6d8be8,
                               tone_filler=0xffb4b4b4, tone_trap=0xffff4d4d;
bool tone_marker(char32_t code);
// `name` in tone 1 to 4 (each word between its marker and U+E000); 0: as it is.
std::string toned(std::string_view name, unsigned tone);
// The bytes of the tone markers at the start of `input` (0: none).
unsigned tone_marker_bytes(std::string_view input);
// The line cut between glyphs and ended with "…" when it is wider than
// max_width (the result fits, "…" included); unchanged when it fits.
std::string fit(std::string_view line, int max_width);
void text(std::span<std::uint32_t> pixels, int x, int y, std::string_view line,
          std::uint32_t color = white, Align align = Align::left);
void box(std::span<std::uint32_t> pixels, int x, int y, int w, int h, std::uint32_t color = white);
void divider(std::span<std::uint32_t> pixels, int x, int y, int w, std::uint32_t color = rule);

// Fit-sweep instrumentation (milestone 23). While an observer is set on the
// calling thread, every text(), box() and divider() call that draws reports
// its final geometry: for text the left edge after alignment, the cap line,
// text_width() and glyph_height, with the anchor and alignment it was given.
// Drawing itself is unchanged; production never sets an observer.
enum class DrawKind : std::uint8_t { text, box, divider };
struct DrawCall {
    DrawKind kind;
    int x, y, w, h;
    std::string_view text;
    std::uint32_t color;
    int anchor;
    Align align;
};
class DrawObserver {
public:
    virtual ~DrawObserver() = default;
    virtual void drawn(const DrawCall& call) = 0;
};
// Returns the previous observer; pass nullptr to stop observing.
DrawObserver* set_draw_observer(DrawObserver* observer);

// Hard line breaks (including blank lines) survive pagination. An oversized
// word splits between glyphs. Japanese lines use kinsoku rules when the
// Japanese font is selected. A single glyph may exceed a narrower budget.
using Lines = std::vector<std::string>;
Lines wrap(std::string_view message, int max_width);
std::vector<Lines> paginate(std::string_view message, int max_width, unsigned lines_per_page = 2);
}

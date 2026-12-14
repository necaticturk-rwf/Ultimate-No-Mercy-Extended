#include "nmu_hud.h"
#include "../lodepng/lodepng.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace nmu {
namespace {
using Pixels = std::vector<uint8_t>;
using Path = std::filesystem::path;

Pixels png(const Path& file, unsigned w, unsigned h, bool mask = false) {
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    auto size = input.tellg();
    if (size <= 0 || size > 2 * 1024 * 1024) throw std::runtime_error("Invalid PNG size");
    Pixels bytes(static_cast<size_t>(size));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(bytes.data()), size)) throw std::runtime_error("Short PNG read");
    lodepng::State state;
    unsigned x = 0, y = 0;
    if (lodepng_inspect(&x, &y, &state, bytes.data(), bytes.size()) || x != w || y != h)
        throw std::runtime_error("Unexpected PNG dimensions");
    state.decoder.read_text_chunks = 0;
    if (mask) state.info_raw.colortype = LCT_GREY;
    Pixels out;
    if (lodepng::decode(out, x, y, state, bytes) || out.size() != w * h * (mask ? 1 : 4))
        throw std::runtime_error("Invalid HUD asset");
    return out;
}

// Dynamic ink and tiles are confined to opaque parts of the steel plate.
void over(Pixels& image, int x, int y, int r, int g, int b, int alpha) {
    auto* dst = &image[(y * width + x) * 4];
    for (int channel : {r, g, b}) {
        *dst = uint8_t((*dst * (255 - alpha) + channel * alpha + 127) / 255);
        ++dst;
    }
}

enum Face { Name, Summary, Mark };

// tools/nmu_hud/export.py emits three native sizes. Measure the ink once at
// load time so names can use proportional spacing without a font library.
struct Type {
    static constexpr int stride = 16 * 64;
    Pixels atlas;
    struct Glyph { int start, width; };
    Glyph glyphs[3][96]{};

    explicit Type(const Path& dir) : atlas(png(dir / "type.png", stride, 3 * 6 * 72, true)) {
        for (int row = 0; row < 3; ++row) {
            for (int i = 0; i < 96; ++i) {
                int origin = (row * 6 + i / 16) * 72 * stride + i % 16 * 64;
                int first = 64, last = -1;
                for (int y = 0; y < 72; ++y)
                    for (int x = 0; x < 64; ++x)
                        if (atlas[origin + y * stride + x]) {
                            first = std::min(first, x);
                            last = std::max(last, x);
                        }
                glyphs[row][i] = last < 0 ? Glyph{origin, row == Summary ? 6 : 11}
                                           : Glyph{origin + first, last - first + 1};
            }
        }
    }

    void print(Pixels& image, Face face, const std::string& text, int x, int y, int limit,
               bool right = false) const {
        const int gap = face == Name ? 4 : 2;
        std::vector<Glyph> run;
        int length = -gap;
        for (unsigned char c : text) {
            if ((c & 0xc0) == 0x80) continue; // one fallback per unsupported UTF-8 code point
            if (c < 32 || c > 126) c = '?';
            if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
            auto glyph = glyphs[face][c - 32];
            if (length + gap + glyph.width > limit && face == Name) {
                auto dot = glyphs[face]['.' - 32];
                while (length + 3 * (gap + dot.width) > limit) {
                    length -= run.back().width + gap;
                    run.pop_back();
                }
                run.insert(run.end(), 3, dot);
                length += 3 * (gap + dot.width);
                break;
            }
            run.push_back(glyph);
            length += gap + glyph.width;
        }
        if (face == Mark) x -= length / 2;
        else if (right) x -= length;
        const int tone = face == Summary ? 200 : 242;
        for (auto glyph : run) {
            for (int line = 0; line < 72; ++line) {
                for (int i = 0; i < glyph.width; ++i) {
                    int a = atlas[glyph.start + line * stride + i];
                    if (a) over(image, x + i, y - 36 + line, tone, tone, tone, a);
                }
            }
            x += glyph.width + gap;
        }
    }
};
} // namespace

std::vector<uint8_t> compose(const Path& dir, const RecentForm& form) {
    auto image = png(dir / "plate.png", width, height);
    Type type(dir);
    const char* labels[] = {"", "W", "L", "D", "NC"};
    const char* files[] = {"empty.png", "w.png", "l.png", "d.png", "nc.png"};
    Pixels tiles[5];
    for (int side = 0; side < 2; ++side) {
        const auto& p = form[side];
        int anchor = side ? 1554 : 46;
        type.print(image, Name, p.name, anchor, 112, 352, side);
        type.print(image, Summary, p.summary(), anchor, 171, 338, side);
        for (int i = 0; i < 5; ++i) {
            int result = int(p.results[i]);
            const int left = (side ? 843 : 433) + 66 * i;
            auto& tile = tiles[result];
            if (tile.empty()) tile = png(dir / files[result], 60, 74);
            for (int y = 0; y < 74; ++y) {
                for (int x = 0; x < 60; ++x) {
                    const auto* src = &tile[(y * 60 + x) * 4];
                    over(image, left + x, 97 + y, src[0], src[1], src[2], src[3]);
                }
            }
            type.print(image, Mark, labels[result], left + 30, 134, 56);
        }
    }
    return image;
}
} // namespace nmu

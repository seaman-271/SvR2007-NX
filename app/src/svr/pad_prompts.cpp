// The game's button pictures, redrawn with Switch buttons as they are uploaded: the DXT5 blocks under each Xbox button
// are decoded, drawn over and encoded again; everything else keeps the game's bytes. Which textures, and where their
// buttons are, comes from the PC recomp (nefariousjosiah/WWE-SVR2007-RECOMP, src/pad_icons_tables.h). The glyphs are
// Kenney's (CC0), from JohnJames29/NX-Controller-Integration-Guide, whose rule the letters follow: a prompt names the
// button to press at that moment. Menus go by letter, play by position. tools/svr/prompt_test.cpp draws them all to files.
#include "pad_prompts.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <span>
#include <utility>
#include <vector>

#include <rex/cvar.h>
#include <rex/logging.h>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../../../sdk/thirdparty/stb/stb_image.h"
#pragma GCC diagnostic pop

#ifdef __SWITCH__
REXCVAR_DECLARE(bool, input_xbox_layout);
constexpr bool kOnSwitch = true;
#else  // (the PC build has no Switch pad: for tests)
REXCVAR_DEFINE_BOOL(input_xbox_layout, true, "Input", "PC: the layout svr_switch_prompts draws for");
constexpr bool kOnSwitch = false;
#endif
REXCVAR_DEFINE_BOOL(svr_switch_prompts, kOnSwitch, "Game",
                    "Switch buttons in the game's prompts, menus and tips (false: the Xbox 360's)");
REXCVAR_DEFINE_BOOL(svr_menu_letters, true, "Game",
                    "Menus go by letter (A confirms, B cancels) whatever input_xbox_layout says; matches keep that layout");

namespace svr {
namespace {

// The Xbox buttons, and from kPlainL on drawings of the sheet itself. Also the sheet's columns, but for the four letters.
enum Btn : uint8_t { A, B, X, Y, L1, R1, L2, R2, L3, R3, LStick, RStick, Start, Back, Guide, DPad, LabelL, LabelR };
constexpr int kCell = 128, kColumns = 18;

// One button: its place on the picture and how it is drawn. kClear: in place of the Xbox button, its shape kept; kFill: the
// same, stretched to the place; kOver: stretched over what is there (dark, on a drawn controller or stick).
enum How : uint8_t { kClear, kFill, kOver };
struct Stamp {
  uint16_t x, y, w, h;
  Btn button;
  How how = kClear;
};
struct Picture {
  uint16_t width, height;
  uint64_t hash;  // FNV-1a 64 of the level
  enum Where : uint8_t { kFont, kPlay, kMenu } where;
  std::span<const Stamp> stamps;
  // Drawn whole instead, from a sheet at (sx, sy): w x h at (x, y). It shows play by position: with other options, 'stamps'.
  struct Whole { uint8_t sheet = 0; uint16_t sx = 0, sy = 0, x = 0, y = 0, w = 0, h = 0; } whole{};
};

#include "pad_prompts_tables.h"

// Textures of these sizes are many (skins, arenas, the crowd): only one with this block at this place is hashed whole.
struct PageKey {
  uint16_t width, height;
  uint32_t at;
  uint64_t block[2];
};
constexpr uint32_t kNoKey = ~0u;  // every picture of this size is hashed
constexpr PageKey kPageKeys[] = {
    {256, 512, 4976, {0x07F17FCBFC2FE80Dull, 0x68785A5E080174CEull}},
    {256, 512, 2912, {0x17FC8FD81DB2C503ull, 0x6058565500206B4Dull}},
    {512, 512, 4960, {0x17FC8FD81DB2C503ull, 0x6058565500206B4Dull}},
    {1024, 1024, 240, {0xFF9FEAF06636F219ull, 0x2AABA5D508215AEBull}},
    {1024, 1024, 240, {0xFF9FEAF06636F219ull, 0x2AABA5D508215AEBull}},
    {1024, 1024, 240, {0xFF9FEAF06636F219ull, 0x2AABA5D508215AEBull}},
    {32, 32, 80, {0xFFF84F0A5D82F206ull, 0x78575555002046E9ull}},
    {32, 32, 752, {0xC0FD3F07F5FFF941ull, 0x57545C580001083Cull}},
    {32, 32, 32, {0xFFFFCCB161B6FC0Bull, 0x0DD575550820E410ull}},
    {64, 64, 2096, {0x01100700500427FEull, 0xC9E1E3B31122636Cull}},
    {64, 64, 576, {0xFEEE462361B6C414ull, 0x0925955500206B4Dull}},
    {64, 64, 960, {0x3FF7FF17FC8FEE18ull, 0xA0E87A5A0085B46Aull}},
    {64, 64, 416, {0xFFF67FC19DB6E90Cull, 0x02C05C550001632Dull}},
    {512, 64, 2992, {0xFF9FF9FFDFCAEB4Cull, 0x15955555002073AEull}},
    {512, 64, 16640, {0x17F07F5FF7FFF606ull, 0x5557575400001082ull}},
    {512, 32, 2368, {0xFF9FFCFFBFF8BD40ull, 0x1595D555000073A0ull}},
    {512, 32, 4928, {0xFFEFEEFD6FC6FEB3ull, 0x1515955500007BC3ull}},
    {512, 32, 11616, {0xFF8FFEFCEFEEF91Bull, 0x15D5555580E3AACBull}},
    {512, 32, 1712, {0xFF9FFDFECB60E80Bull, 0x15D5555580C3CD34ull}},
    {512, 32, 12896, {0xFCEFF8FFAFFABE2Bull, 0x5555D515000039E7ull}},
    {512, 32, 320, {0xFF9FF9FCA006CC1Eull, 0x1555555500007BCFull}},
    {256, 128, 4112, {0xFFCFCAFE0E56F617ull, 0x704080005ACBF7DEull}},
    {256, 128, 4112, {0xFFCFCAFE0E56F617ull, 0x704080005ACBF7DEull}},
    {128, 64, 832, {0xF4FEEFE2FE2FFAB5ull, 0x545657550821632Cull}},
    {128, 64, 480, {0x3FF47FCCFD83EA1Cull, 0x5C555555002094B2ull}},
    {128, 128, 9888, {0x600A8039824E08FFull, 0x585755550000EF7Dull}},
    {128, 128, 1216, {0xFFFFFF3FF17FC30Bull, 0x150D03007BCFF7DEull}},
    {256, 64, 864, {0x24D036DB6DB6E90Full, 0x000000000000FFFFull}},
    {256, 64, 2336, {0xE71F75EF39B0E115ull, 0x000000000000FFFFull}},
    {256, 64, 368, {0xB3F80F191DB6BA09ull, 0xB0D8565500204208ull}},
    {256, 64, 192, {0xD81D85DB2DB0EF04ull, 0x54565755000039E7ull}},
    {128, 64, kNoKey, {0, 0}},  // DFD2E20C369382E3: not in the game files
    {128, 64, kNoKey, {0, 0}},  // 61284CC6B6CE51B0: not in the game files
    {128, 64, 1920, {0x7FF7FF47F13FB000ull, 0x090901035AEBFFDFull}},
    {64, 64, 800, {0x00501F0A90F902FFull, 0x7060C0000193F7BFull}},
};

// The controller's pictures (sheet 1) and the tip screen's diagram (2): tools/svr/make_prompt_art.py.
struct Art { const uint8_t* px; int w, h; };
Art Controller(int sheet) {
  static const auto load = [](std::span<const uint8_t> png) {
    Art a{};
    int n = 0;
    a.px = stbi_load_from_memory(png.data(), int(png.size()), &a.w, &a.h, &n, 4);
    return a;
  };
  if (sheet == 1) {
    static const Art art = [] {
      static constexpr uint8_t kPng[] = {
#include "art/nx_controller.inc"
      };
      return load(kPng);
    }();
    return art;
  }
  static const Art art = [] {
    static constexpr uint8_t kPng[] = {
#include "art/nx_tip_pad.inc"
    };
    return load(kPng);
  }();
  return art;
}

const uint8_t* Sheet() {
  static const uint8_t* sheet = [] {
    static constexpr uint8_t kPng[] = {
#include "art/nx_buttons.inc"
    };
    int w = 0, h = 0, n = 0;
    uint8_t* p = stbi_load_from_memory(kPng, int(sizeof kPng), &w, &h, &n, 4);
    return w == kCell * kColumns && h == kCell * 2 ? p : nullptr;
  }();
  return sheet;
}

// The drawn part of a cell.
struct Box { int x0, y0, x1, y1; };
Box Drawn(int column, int row) {
  static Box boxes[kColumns][2];
  static std::once_flag once;
  std::call_once(once, [] {
    for (int c = 0; c < kColumns; ++c)
      for (int r = 0; r < 2; ++r) {
        Box b{kCell, kCell, 0, 0};
        for (int y = 0; y < kCell; ++y)
          for (int x = 0; x < kCell; ++x)
            if (Sheet()[((r * kCell + y) * kCell * kColumns + c * kCell + x) * 4 + 3] > 24)
              b = {std::min(b.x0, x), std::min(b.y0, y), std::max(b.x1, x + 1), std::max(b.y1, y + 1)};
        boxes[c][r] = b;
      }
  });
  return boxes[column][row];
}

struct Image {
  uint32_t w, h;
  std::vector<uint8_t> px;  // RGBA8
  uint8_t* At(uint32_t x, uint32_t y) { return px.data() + (size_t(y) * w + x) * 4; }
};

void Draw(Image& img, const Stamp& s, bool by_position) {
  int column = s.button;
  if (by_position && column <= Y)
    column ^= 1;  // A <-> B, X <-> Y
  const int row = s.how == kOver || s.button == LStick || s.button == RStick ? 1 : 0;
  const Box b = Drawn(column, row);
  const float bw = float(b.x1 - b.x0), bh = float(b.y1 - b.y0);
  float sx = s.w / bw, sy = s.h / bh;
  if (s.how == kClear)
    sx = sy = std::min(sx, sy);
  const float x0 = s.x + (s.w - bw * sx) / 2, y0 = s.y + (s.h - bh * sy) / 2;
  const int n = std::clamp(int(std::ceil(1.5f / std::min(sx, sy))), 2, 16);
  for (uint32_t y = s.y; y < uint32_t(s.y + s.h) && y < img.h; ++y)
    for (uint32_t x = s.x; x < uint32_t(s.x + s.w) && x < img.w; ++x) {
      uint8_t* out = img.At(x, y);
      if (s.how != kOver)
        std::memset(out, 0, 4);
      float sum[4] = {};
      for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
          const float u = (x + (i + .5f) / n - x0) / sx, v = (y + (j + .5f) / n - y0) / sy;
          if (u < 0 || v < 0 || u >= bw || v >= bh)
            continue;
          const uint8_t* p =
              Sheet() + ((size_t(row * kCell + b.y0) + size_t(v)) * kCell * kColumns + column * kCell + b.x0 + size_t(u)) * 4;
          for (int c = 0; c < 3; ++c)
            sum[c] += float(p[c]) * p[3];
          sum[3] += p[3];
        }
      if (sum[3] <= 0)
        continue;
      const float k = sum[3] / float(n * n) / 255.f, a = out[3] / 255.f, whole = k + a * (1 - k);
      for (int c = 0; c < 3; ++c)
        out[c] = uint8_t(std::lround((sum[c] / sum[3] * k + out[c] * a * (1 - k)) / whole));
      out[3] = uint8_t(std::lround(whole * 255));
    }
}

void DecodeBlock(const uint8_t* s, uint8_t out[16][4]) {
  int a[8] = {s[0], s[1]};
  for (int i = 1; i < 7; ++i)
    a[i + 1] = a[0] > a[1] ? ((7 - i) * a[0] + i * a[1]) / 7 : i < 5 ? ((5 - i) * a[0] + i * a[1]) / 5 : i == 5 ? 0 : 255;
  uint64_t bits = 0;
  std::memcpy(&bits, s + 2, 6);
  uint16_t c[2];
  uint32_t index;
  std::memcpy(c, s + 8, 4), std::memcpy(&index, s + 12, 4);
  int col[4][3];
  for (int k = 0; k < 2; ++k)
    col[k][0] = (c[k] >> 11) * 255 / 31, col[k][1] = (c[k] >> 5 & 63) * 255 / 63, col[k][2] = (c[k] & 31) * 255 / 31;
  for (int k = 0; k < 3; ++k)
    col[2][k] = (2 * col[0][k] + col[1][k]) / 3, col[3][k] = (col[0][k] + 2 * col[1][k]) / 3;
  for (int p = 0; p < 16; ++p) {
    for (int k = 0; k < 3; ++k)
      out[p][k] = uint8_t(col[index >> (2 * p) & 3][k]);
    out[p][3] = uint8_t(a[bits >> (3 * p) & 7]);
  }
}

// One block: the alpha range in eight steps; the colour line between the two visible texels furthest apart.
void EncodeBlock(const uint8_t in[16][4], uint8_t* s) {
  int hi = 0, lo = 255;
  for (int p = 0; p < 16; ++p)
    hi = std::max<int>(hi, in[p][3]), lo = std::min<int>(lo, in[p][3]);
  uint64_t bits = 0;
  if (hi > lo)
    for (int p = 0; p < 16; ++p) {
      const int step = ((hi - in[p][3]) * 7 + (hi - lo) / 2) / (hi - lo);  // 0 at hi ... 7 at lo
      bits |= uint64_t(step == 0 ? 0 : step == 7 ? 1 : step + 1) << (3 * p);
    }
  s[0] = uint8_t(hi), s[1] = uint8_t(lo);
  std::memcpy(s + 2, &bits, 6);
  int e0 = -1, e1 = -1, far = -1;
  for (int p = 0; p < 16; ++p)
    for (int q = p; q < 16; ++q) {
      if (in[p][3] < 8 || in[q][3] < 8)
        continue;
      int d = 0;
      for (int k = 0; k < 3; ++k)
        d += (in[p][k] - in[q][k]) * (in[p][k] - in[q][k]);
      if (d > far)
        far = d, e0 = p, e1 = q;
    }
  std::memset(s + 8, 0, 8);
  if (e0 < 0)
    return;
  const auto pack = [](const uint8_t* c) {
    return uint16_t((c[0] * 31 + 127) / 255 << 11 | (c[1] * 63 + 127) / 255 << 5 | (c[2] * 31 + 127) / 255);
  };
  uint16_t c[2] = {pack(in[e0]), pack(in[e1])};
  if (c[0] < c[1])
    std::swap(c[0], c[1]);
  std::memcpy(s + 8, c, 4);
  uint8_t probe[16], pal[16][4];
  std::memcpy(probe, s, 16);
  const uint32_t ramp = 0xE4;  // texels 0 to 3: the palette's four colours
  std::memcpy(probe + 12, &ramp, 4);
  DecodeBlock(probe, pal);
  uint32_t index = 0;
  for (int p = 0; p < 16; ++p) {
    int best = 0, least = 1 << 30;
    for (int i = 0; i < 4 && in[p][3]; ++i) {
      int d = 0;
      for (int k = 0; k < 3; ++k)
        d += (in[p][k] - pal[i][k]) * (in[p][k] - pal[i][k]);
      if (d < least)
        least = d, best = i;
    }
    index |= uint32_t(best) << (2 * p);
  }
  std::memcpy(s + 12, &index, 4);
}

// Whether prompts of play show the Switch buttons by position.
bool PlayByPosition() { return REXCVAR_GET(input_xbox_layout); }
bool MenuByPosition() { return !REXCVAR_GET(svr_menu_letters) && PlayByPosition(); }

// A picture's redrawn rows, kept: a font page changes sides at every pause.
struct Patch { uint32_t row; uint32_t at; std::vector<uint8_t> bytes; };

}  // namespace

bool PadPromptSize(uint32_t width, uint32_t height, bool dxt5) {
  static const bool on = REXCVAR_GET(svr_switch_prompts);
  if (!on)
    return false;
  if (!dxt5)
    return height == 128 && (width == 128 || width == 256);
  return std::ranges::any_of(kPictures, [&](const Picture& p) { return p.width == width && p.height == height; });
}

PromptKind PadPromptDraw(uint32_t width, uint32_t height, bool dxt5, uint8_t* data, uint32_t pitch) {
  if (!data || !PadPromptSize(width, height, dxt5))
    return PromptKind::kNone;
  const uint32_t rows = dxt5 ? height / 4 : height, row_bytes = width * 4;
  if (dxt5) {  // one block of each first: hashing every texture of these sizes cost 1 % of a match
    const bool known = std::ranges::any_of(kPageKeys, [&](const PageKey& k) {
      return k.width == width && k.height == height && (k.at == kNoKey ||
             !std::memcmp(data + size_t(k.at / row_bytes) * pitch + k.at % row_bytes, k.block, 16));
    });
    if (!known)
      return PromptKind::kNone;
  }
  // (Texels: as the DDS holds them, B G R A, or the console's A R G B.)
  uint64_t hash = 0xCBF29CE484222325ull, turned = hash;
  for (uint32_t r = 0; r < rows; ++r)
    for (uint32_t i = 0; i < row_bytes; ++i) {
      const uint8_t* row = data + size_t(r) * pitch;
      hash = (hash ^ row[i]) * 0x100000001B3ull;
      if (!dxt5)
        turned = (turned ^ row[i ^ 3]) * 0x100000001B3ull;
    }
  const auto pic = std::ranges::find_if(kPictures, [&](const Picture& p) {
    return p.width == width && p.height == height && (p.hash == hash || (!dxt5 && p.hash == turned));
  });
  if (pic == std::end(kPictures) || !Sheet())
    return PromptKind::kNone;
  const bool swapped = !dxt5 && pic->hash != hash;

  const bool menu = pic->where == Picture::kMenu || (pic->where == Picture::kFont && InMenu());
  const bool by_position = menu ? MenuByPosition() : PlayByPosition();
  static std::mutex mutex;
  static std::map<std::pair<uint64_t, bool>, std::vector<Patch>> made;
  std::lock_guard lock(mutex);
  auto [it, fresh] = made.try_emplace({hash, by_position});
  if (fresh) {
    REXLOG_INFO("[svr] button picture {}x{} {:016X}: Switch buttons {}", width, height, hash,
                by_position ? "by position" : "by letter");
    const uint32_t unit = dxt5 ? 4 : 1, bytes = dxt5 ? 16 : 4;  // texels and bytes of a block
    Image img{width, height, std::vector<uint8_t>(size_t(width) * height * 4)};
    const auto each = [&](const Stamp& s, auto&& fn) {
      for (uint32_t by = s.y / unit; by * unit < uint32_t(s.y + s.h) && by < rows; ++by)
        fn(by, s.x / unit, std::min<uint32_t>((s.x + s.w + unit - 1) / unit, width / unit));
    };
    for (uint32_t by = 0; by < rows; ++by)
      for (uint32_t bx = 0; bx < width / unit; ++bx) {
        const uint8_t* src = data + size_t(by) * pitch + bx * bytes;
        if (dxt5) {
          uint8_t t[16][4];
          DecodeBlock(src, t);
          for (int p = 0; p < 16; ++p)
            std::memcpy(img.At(bx * 4 + p % 4, by * 4 + p / 4), t[p], 4);
        } else {
          uint8_t* d = img.At(bx, by);
          for (int k = 0; k < 4; ++k)
            d[k == 3 ? 3 : 2 - k] = src[swapped ? 3 - k : k];
        }
      }
    const Picture::Whole& whole = pic->whole;
    const Art art = whole.sheet && by_position ? Controller(whole.sheet) : Art{};
    const Stamp all{whole.x, whole.y, whole.w, whole.h, A};
    const std::span<const Stamp> stamps = art.px ? std::span<const Stamp>(&all, 1) : pic->stamps;
    if (art.px) {
      for (int y = 0; y < whole.h; ++y)
        std::memcpy(img.At(whole.x, whole.y + y), art.px + (size_t(whole.sy + y) * art.w + whole.sx) * 4, size_t(whole.w) * 4);
    } else {
      for (const Stamp& s : stamps)
        Draw(img, s, by_position);
    }
    for (const Stamp& s : stamps)
      each(s, [&](uint32_t by, uint32_t x0, uint32_t x1) {
        Patch patch{by, x0 * bytes, std::vector<uint8_t>(size_t(x1 - x0) * bytes)};
        for (uint32_t bx = x0; bx < x1; ++bx) {
          uint8_t* dst = patch.bytes.data() + size_t(bx - x0) * bytes;
          if (dxt5) {
            uint8_t t[16][4];
            for (int p = 0; p < 16; ++p)
              std::memcpy(t[p], img.At(bx * 4 + p % 4, by * 4 + p / 4), 4);
            EncodeBlock(t, dst);
          } else {
            const uint8_t* c = img.At(bx, by);
            for (int k = 0; k < 4; ++k)
              dst[swapped ? 3 - k : k] = c[k == 3 ? 3 : 2 - k];
          }
        }
        it->second.push_back(std::move(patch));
      });
  }
  for (const Patch& p : it->second)
    std::memcpy(data + size_t(p.row) * pitch + p.at, p.bytes.data(), p.bytes.size());
  return pic->where != Picture::kFont ? PromptKind::kFixed : menu ? PromptKind::kMenu : PromptKind::kPlay;
}

PromptKind PadOutlineDraw(uint32_t width, uint32_t height, bool expanded, uint8_t* data, uint32_t pitch) {
  if (!data || !PadPromptSize(width, height, false) || !PlayByPosition())
    return PromptKind::kNone;
  const auto nibble = [](uint8_t v) { return uint8_t((v * 15 + 127) / 255); };
  uint64_t hash = 0xCBF29CE484222325ull;
  for (uint32_t y = 0; y < height; ++y)
    for (uint32_t x = 0; x < width; ++x) {
      const uint8_t* t = data + size_t(y) * pitch + x * (expanded ? 4 : 2);
      const uint8_t two[2] = {expanded ? uint8_t(t[0] >> 4 | (t[1] & 0xF0)) : t[0], expanded ? uint8_t(t[2] >> 4 | (t[3] & 0xF0)) : t[1]};
      hash = (hash ^ two[0]) * 0x100000001B3ull, hash = (hash ^ two[1]) * 0x100000001B3ull;
    }
  const auto pic = std::ranges::find_if(
      kPictures, [&](const Picture& p) { return p.width == width && p.height == height && p.hash == hash && p.whole.sheet == 1; });
  const Art art = pic != std::end(kPictures) ? Controller(1) : Art{};
  if (!art.px)
    return PromptKind::kNone;
  REXLOG_INFO("[svr] controller outline {}x{} {:016X} redrawn", width, height, hash);
  for (uint32_t y = 0; y < height; ++y)
    for (uint32_t x = 0; x < width; ++x) {
      const uint8_t* c = art.px + ((size_t(pic->whole.sy) + y) * art.w + pic->whole.sx + x) * 4;
      uint8_t* t = data + size_t(y) * pitch + x * (expanded ? 4 : 2);
      if (expanded)  // (grey: the colours' order does not matter)
        for (int k = 0; k < 4; ++k)
          t[k] = uint8_t(nibble(c[k]) * 17);
      else
        t[0] = uint8_t(nibble(c[2]) | nibble(c[1]) << 4), t[1] = uint8_t(nibble(c[0]) | nibble(c[3]) << 4);
    }
  return PromptKind::kFixed;
}

bool PadPromptStale(PromptKind kind) {
  return (kind == PromptKind::kMenu && !InMenu()) || (kind == PromptKind::kPlay && InMenu());
}

}  // namespace svr

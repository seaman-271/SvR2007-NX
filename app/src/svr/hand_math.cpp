// SvR 2007's two heaviest loops written by hand (2026-12-26): the wrestlers' skinning (sub_8213E400, 8213E5B8, 8213E878 and
// 8213EC40: one to four bones a vertex) and a pyro spark's frame (sub_822C7FC8). The same mathematics as the game's code;
// the sums are made in another order, so a value can differ in its last bits. svr_hand_math_check compares both forms.
#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/system/xmemory.h>

REXCVAR_DEFINE_BOOL(svr_hand_math, true, "SVR2007", "The skinning and the sparks by hand-written code, not the game's own")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_INT32(svr_hand_math_check, 0, "SVR2007",
                     "Test: this many calls of each hand-written loop are also made by the game's code and compared")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace {
typedef float F4 __attribute__((vector_size(16)));
typedef uint8_t B16 __attribute__((vector_size(16)));

inline F4 Swap(F4 v) {
  return F4(__builtin_shufflevector(B16(v), B16(v), 3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12));
}
inline F4 LoadBe(const uint8_t* p) {
  F4 v;
  std::memcpy(&v, p, 16);
  return Swap(v);
}
inline void StoreBe(uint8_t* p, F4 v) {
  v = Swap(v);
  std::memcpy(p, &v, 16);
}
inline uint32_t U32(const uint8_t* p) {
  uint32_t v;
  std::memcpy(&v, p, 4);
  return __builtin_bswap32(v);
}
inline float F32(const uint8_t* p) { return std::bit_cast<float>(U32(p)); }
inline void Put32(uint8_t* p, uint32_t v) {
  v = __builtin_bswap32(v);
  std::memcpy(p, &v, 4);
}
inline void PutF(uint8_t* p, float v) { Put32(p, std::bit_cast<uint32_t>(v)); }
inline F4 Splat(float f) { return F4{f, f, f, f}; }

// vpkd3d128's half: towards zero, no infinities.
inline uint32_t Half(uint32_t bits) {
  const uint32_t a = bits & 0x7FFFFFFFu, sign = (bits >> 16) & 0x8000u;
  if (a - 0x38800000u < 0x477FE000u - 0x38800000u) [[likely]]
    return sign | ((a - 0x38000000u) >> 13);
  if (a >= 0x477FE000u)
    return sign | 0x7FFFu;
  const uint32_t e = a >> 23;
  return sign | (0x71u - e > 31u ? 0u : (0x400u + ((a & 0x7FE000u) >> 13)) >> (0x71u - e));
}

struct Bone {
  F4 r[4];
};

// 'bones' influences a vertex: {u8 matrix, pad[3], float weight} each, the last one's weight what is left of 1; 255: none.
// Vertices of 28 bytes (position, normal), texture coordinates of 8; 32 bytes out (position, normal, -1, two halves).
template <int bones>
void Skin(uint8_t* base, uint32_t desc_va, uint32_t palette_va, uint32_t out_va) {
  const uint8_t* desc = base + desc_va;
  const int32_t count = int32_t(U32(desc));
  if (count <= 0)
    return;
  const uint8_t* in = base + U32(base + U32(desc + 104));
  const uint8_t* weights = base + U32(desc + 108);
  const uint8_t* uv = base + U32(desc + 112);
  const uint8_t* palette = base + palette_va;
  uint8_t* out = base + out_va;
  // The matrices in the host's byte order, each converted at its first use.
  Bone cache[256];
  uint64_t have[4] = {};
  const auto bone = [&](uint32_t i) -> const Bone& {
    if (!(have[i >> 6] >> (i & 63) & 1)) [[unlikely]] {
      have[i >> 6] |= uint64_t(1) << (i & 63);
      for (int r = 0; r < 4; ++r)
        cache[i].r[r] = LoadBe(palette + i * 64 + r * 16);
    }
    return cache[i];
  };
  for (int32_t n = 0; n < count; ++n, in += 28, weights += bones * 8, uv += 8, out += 32) {
    F4 a, b, c, d;
    if constexpr (bones == 1) {
      const Bone& m = bone(weights[0]);
      a = m.r[0], b = m.r[1], c = m.r[2], d = m.r[3];
    } else {
      a = b = c = d = F4{};
      float left = 1.0f;
      for (int k = 0; k < bones; ++k) {
        const uint32_t i = weights[k * 8];
        if (i == 255)
          continue;
        const float w = k == bones - 1 ? left : F32(weights + k * 8 + 4);
        left -= w;
        const Bone& m = bone(i);
        const F4 s = Splat(w);
        a += m.r[0] * s, b += m.r[1] * s, c += m.r[2] * s, d += m.r[3] * s;
      }
    }
    const F4 p = LoadBe(in);  // x y z nx
    const F4 q = LoadBe(in + 12);
    const F4 position = a * Splat(p[0]) + b * Splat(p[1]) + c * Splat(p[2]) + d;
    const F4 normal = a * Splat(q[0]) + b * Splat(q[1]) + c * Splat(q[2]);
    StoreBe(out, F4{position[0], position[1], position[2], normal[0]});
    const uint32_t tail[4] = {
        __builtin_bswap32(std::bit_cast<uint32_t>(float(normal[1]))), __builtin_bswap32(std::bit_cast<uint32_t>(float(normal[2]))),
        0xFFFFFFFFu, __builtin_bswap32(Half(U32(uv)) << 16 | Half(U32(uv + 4)))};
    std::memcpy(out + 16, tail, 16);
  }
  rex::memory::MarkStoreCards(out_va, uint32_t(count) * 32);  // the renderer's cached copies of the vertices
}

struct M4 {
  F4 r[4];
};
inline M4 Load(const uint8_t* p) { return {{LoadBe(p), LoadBe(p + 16), LoadBe(p + 32), LoadBe(p + 48)}}; }

// A rotation about z on the left of 'm', and a scale of its rows.
inline M4 RollScale(const M4& m, float roll, float sx, float sy, float sz) {
  const float s = std::sin(roll), c = std::cos(roll);
  M4 o;
  o.r[0] = m.r[0] * Splat(c * sx) + m.r[1] * Splat(s * sx);
  o.r[1] = m.r[1] * Splat(c * sy) - m.r[0] * Splat(s * sy);
  o.r[2] = m.r[2] * Splat(sz);
  o.r[3] = m.r[3];
  return o;
}

// sub_822C7CE8(r3, 0, r5): the matrix the spark is drawn with, at +64.
void SparkMatrix(uint8_t* s, bool faces_camera) {
  uint8_t* out = s + 64;
  if (faces_camera) {  // roll and one size; the position in the last row
    const float roll = F32(s + 208), size = F32(s + 200), sn = std::sin(roll) * size, cs = std::cos(roll) * size;
    StoreBe(out, F4{cs, sn, 0, 0});
    StoreBe(out + 16, F4{-sn, cs, 0, 0});
    StoreBe(out + 32, F4{0, 0, size, 0});
    std::memcpy(out + 48, s + 128, 16);
    return;
  }
  const float size = F32(s + 200), stretch = F32(s + 204);
  const M4 o = RollScale(Load(s), F32(s + 208), stretch * size, size, size);
  for (int i = 0; i < 3; ++i)
    StoreBe(out + i * 16, o.r[i]);
  std::memcpy(out + 48, s + 128, 16);
  PutF(out + 60, 1.0f);
}

void Spark(uint8_t* s, uint32_t r4, uint32_t r5) {
  uint32_t age = U32(s + 196);
  if (age < U32(s + 192))
    Put32(s + 196, ++age);
  else
    Put32(s + 192, 0);
  if (!U32(s + 192))
    return;
  const float v[3] = {F32(s + 144), F32(s + 148), F32(s + 152)};
  for (int i = 0; i < 3; ++i)
    PutF(s + 128 + i * 4, F32(s + 128 + i * 4) + v[i]);
  if (U32(s + 220) && !r5) {
    // sub_822C7E78: the x axis along the velocity. The game takes two arc tangents and the sines and cosines of both; those are
    // the velocity's own ratios.
    const float flat = std::sqrt(v[0] * v[0] + v[2] * v[2]), all = std::sqrt(flat * flat + v[1] * v[1]);
    const float cy = flat > 0 ? v[0] / flat : 1.0f, sy = flat > 0 ? -v[2] / flat : 0.0f;
    const float cp = all > 0 ? flat / all : 1.0f, sp = all > 0 ? v[1] / all : 0.0f;
    StoreBe(s, F4{cp * cy, sp, -cp * sy, 0});
    StoreBe(s + 16, F4{-sp * cy, cp, sp * sy, 0});
    StoreBe(s + 32, F4{sy, 0, cy, 0});
    StoreBe(s + 48, F4{0, 0, 0, 1});
    SparkMatrix(s, false);
    if (U32(s + 196) == 1)
      std::memcpy(s + 176, s + 128, 16);
    return;
  }
  constexpr float kPi = 3.1415927410125732f, kTwoPi = 6.2831854820251465f;
  float roll = F32(s + 212) + F32(s + 208);
  if (roll < -kPi)
    roll += kTwoPi;
  else if (roll > kPi)
    roll -= kTwoPi;
  PutF(s + 208, roll);
  SparkMatrix(s, r5 != 0);
}

bool On() {
  static const bool on = REXCVAR_GET(svr_hand_math);
  return on;
}

// The test: 'words' big-endian floats of both forms; the largest difference against the size of the values.
struct Check {
  const char* name;
  std::atomic<int64_t> calls{0}, words{0}, off{0};
  std::atomic<float> worst{0};
  bool Take() {
    static const int32_t limit = REXCVAR_GET(svr_hand_math_check);
    return limit && calls.load(std::memory_order_relaxed) < limit && ++calls <= limit;
  }
  void Compare(const uint8_t* game, const uint8_t* ours, size_t bytes, size_t stride, uint32_t exact_from, float scale) {
    for (size_t i = 0; i < bytes; i += 4) {
      const uint32_t a = U32(game + i), b = U32(ours + i);
      ++words;
      if (a == b)
        continue;
      const float x = std::bit_cast<float>(a), y = std::bit_cast<float>(b), d = std::fabs(x - y);
      if (i % stride >= exact_from || !(d <= scale * std::max(1.0f, std::fabs(x)))) {
        if (off++ < 6)
          REXLOG_ERROR("[svr] hand math {}: DIFFERENCE at +{} (of {}): game {} ({:08X}), ours {} ({:08X})", name, i % stride, i, x,
                       a, y, b);
      } else if (d > worst) {
        worst = d;
      }
    }
    if (const int64_t n = calls; n % 2000 == 0)
      REXLOG_INFO("[svr] hand math {}: {} calls compared, {} words, {} differ, the largest accepted {}", name, n, words.load(),
                  off.load(), worst.load());
  }
};
Check g_check_skin[4] = {{"skin 1"}, {"skin 2"}, {"skin 3"}, {"skin 4"}}, g_check_spark{"spark"};

template <int bones, typename Original>
void SkinHook(PPCContext& ctx, uint8_t* base, Original original) {
  if (!On())
    return original(ctx, base);
  const uint32_t desc = ctx.r4.u32, palette = ctx.r5.u32, out = ctx.r6.u32;
  if (g_check_skin[bones - 1].Take()) [[unlikely]] {
    const size_t bytes = size_t(std::max<int32_t>(0, int32_t(U32(base + desc)))) * 32;
    original(ctx, base);
    const std::vector<uint8_t> game(base + out, base + out + bytes);
    Skin<bones>(base, desc, palette, out);
    g_check_skin[bones - 1].Compare(game.data(), base + out, bytes, 32, 24, 1e-4f);
    return;
  }
  Skin<bones>(base, desc, palette, out);
}
}  // namespace

REX_EXTERN(__imp__sub_8213E400);
REX_HOOK_RAW(sub_8213E400) { SkinHook<1>(ctx, base, __imp__sub_8213E400); }
REX_EXTERN(__imp__sub_8213E5B8);
REX_HOOK_RAW(sub_8213E5B8) { SkinHook<2>(ctx, base, __imp__sub_8213E5B8); }
REX_EXTERN(__imp__sub_8213E878);
REX_HOOK_RAW(sub_8213E878) { SkinHook<3>(ctx, base, __imp__sub_8213E878); }
REX_EXTERN(__imp__sub_8213EC40);
REX_HOOK_RAW(sub_8213EC40) { SkinHook<4>(ctx, base, __imp__sub_8213EC40); }

REX_EXTERN(__imp__sub_822C7FC8);
REX_HOOK_RAW(sub_822C7FC8) {
  uint8_t* s = base + ctx.r3.u32;
  const uint32_t r4 = ctx.r4.u32, r5 = ctx.r5.u32;
  if (!On() || (r4 != 0 && r5 != 0)) {  // r4 set: two more matrices behind (not seen in play)
    __imp__sub_822C7FC8(ctx, base);
    return;
  }
  if (g_check_spark.Take()) [[unlikely]] {
    uint8_t before[224], game[224];
    std::memcpy(before, s, 224);
    __imp__sub_822C7FC8(ctx, base);
    std::memcpy(game, s, 224);
    std::memcpy(s, before, 224);
    Spark(s, r4, r5);
    g_check_spark.Compare(game, s, 224, 224, 224, 2e-4f);
    return;
  }
  Spark(s, r4, r5);
}

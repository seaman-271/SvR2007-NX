// WWE SmackDown vs. Raw 2007: no picture from halfway between two shots at 60 fps.
//
// The recorded cameras (entrances, the celebration after a match) hold one key per 1/30 s and the game goes from key to key in
// straight lines; a cut is two far apart keys. At 60 fps a key lasts two steps, and at the first one the camera was halfway
// between the two shots: one frame from inside the ring, a wall, or a white close-up of the mat. (The game has a guard for its
// 25/50 fps mode only.) At a cut the camera is at the new shot from that step on, as the lights and shadows already are; anything
// slower is interpolated as before.
#include <cmath>
#include <cstdint>
#include <cstring>

#include <rex/hook.h>
#include <rex/types.h>

REX_EXTERN(__imp__sub_8225FB18);
REX_EXTERN(__imp__sub_8225FF70);

namespace {

// The camera's way from one key to the next (sub_8225F750), inside the camera.
constexpr uint32_t kFrom = 400, kTo = 416;               // positions
constexpr uint32_t kLasts = 480, kElapsed = 484;         // steps
constexpr uint32_t kToTurn = 560, kFromTurn = 624;       // rotations: 4x4, rows of 16 bytes
constexpr uint32_t kView = 160, kToView = 164;           // field of view: now, and at the next key
constexpr uint32_t kStep = 0x8295D1A4 + 48;              // steps a frame: 1 at 60 fps, 2 at 30

constexpr float kCutDistance = 8.0f;  // a wrestler is about 18 high
constexpr float kCutCosine = 0.94f;   // 20 degrees; the fastest moves are under 4 and 2 degrees, the cuts over 32

// The main thread's only.
bool g_cut = false;
float g_view = 0;

float LoadF(const uint8_t* base, uint32_t va) {
  const uint8_t* p = base + va;
  const uint32_t w = uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
  float f;
  std::memcpy(&f, &w, 4);
  return f;
}

void StoreF(uint8_t* base, uint32_t va, float f) {
  uint32_t w;
  std::memcpy(&w, &f, 4);
  uint8_t* p = base + va;
  p[0] = uint8_t(w >> 24), p[1] = uint8_t(w >> 16), p[2] = uint8_t(w >> 8), p[3] = uint8_t(w);
}

bool IsCut(const uint8_t* base, uint32_t camera) {
  float d = 0, trace = 0;
  for (uint32_t i = 0; i < 12; i += 4) {
    const float e = LoadF(base, camera + kTo + i) - LoadF(base, camera + kFrom + i);
    d += e * e;
    for (uint32_t row = 0; row < 48; row += 16)
      trace += LoadF(base, camera + kFromTurn + row + i) * LoadF(base, camera + kToTurn + row + i);
  }
  return d > kCutDistance * kCutDistance || (trace - 1) * 0.5f < kCutCosine;
}

}  // namespace

// Moves the camera along (called through the class's table): the way is elapsed / lasts, 1 = the next key itself.
REX_HOOK_RAW(sub_8225FB18) {
  const uint32_t camera = ctx.r3.u32;
  const float step = LoadF(base, kStep), elapsed = LoadF(base, camera + kElapsed) + step;
  g_cut = LoadF(base, camera + kLasts) == 2.0f && elapsed < 2.0f && IsCut(base, camera);
  if (!g_cut) return __imp__sub_8225FB18(ctx, base);
  StoreF(base, camera + kElapsed, 2.0f - step);
  __imp__sub_8225FB18(ctx, base);
  StoreF(base, camera + kElapsed, elapsed);
  g_view = LoadF(base, camera + kView);
  StoreF(base, camera + kView, LoadF(base, camera + kToView));
}

// The recorded camera's step. It takes the picture's field of view from kView at its end: the new shot's at a cut.
REX_HOOK_RAW(sub_8225FF70) {
  const uint32_t camera = ctx.r3.u32;
  g_cut = false;
  __imp__sub_8225FF70(ctx, base);
  if (g_cut) StoreF(base, camera + kView, g_view);
}

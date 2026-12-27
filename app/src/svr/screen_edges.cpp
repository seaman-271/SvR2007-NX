// svr2007-nx (2026-12-26): the game's menus leave thin strips at the screen's edges: its 2D is laid out for a television that
// cuts the borders. The layer that darkens the screen behind a window (the locker room's Help Menu) is drawn from x 1.14 to
// y 712.4, and the pause menu's panel from x 1.92 with a picture whose last line fades out at y 720. Both get their corners
// moved past the edge. In a file of its own: queued.cpp keeps its lines and functions, which the PGO profile is matched by.
#include <bit>
#include <cstdint>
#include <cstring>

namespace svr {
namespace {
float Get(const uint8_t *at) {
  uint32_t v;
  std::memcpy(&v, at, 4);
  return std::bit_cast<float>(__builtin_bswap32(v));
}
void Put(uint8_t *at, float f) {
  const uint32_t v = __builtin_bswap32(std::bit_cast<uint32_t>(f));
  std::memcpy(at, &v, 4);
}
}  // namespace

// v: the four big endian vertices of an immediate quad (x, y, z in 1280x720 pixels[, u, v]).
void SealScreenEdges(uint8_t *v, uint32_t stride) {
  if (stride != 12 && stride != 20) return;
  uint8_t *at[4] = {v, v + stride, v + 2 * stride, v + 3 * stride};
  const float x0 = Get(at[0]), y0 = Get(at[0] + 4), x1 = Get(at[2]), y1 = Get(at[2] + 4);
  if (!(x0 < 16.0f && y0 < 16.0f && y1 > 704.0f)) return;
  // upright, from the top left corner round to the bottom left
  if (Get(at[1]) != x1 || Get(at[1] + 4) != y0 || Get(at[3]) != x0 || Get(at[3] + 4) != y1) return;
  float left = x0, top = y0, right = x1, bottom = y1;
  if (stride == 12) {  // one colour over the whole screen
    if (!(x1 > 1264.0f)) return;
    if (left > -1.0f) left = -1.0f;
    if (top > -1.0f) top = -1.0f;
    if (right < 1281.0f) right = 1281.0f;
    if (bottom < 721.0f) bottom = 721.0f;
  } else {  // the pause menu's panel, 576 wide, also while it slides in
    if (!(x0 < 4.0f && x1 - x0 > 575.0f && x1 - x0 < 577.0f && y0 <= 0.0f && y1 > 719.0f && y1 < 721.0f)) return;
    if (left > 0.0f) left = -1.0f;
    bottom = 722.0f;
  }
  Put(at[0], left), Put(at[0] + 4, top);
  Put(at[1], right), Put(at[1] + 4, top);
  Put(at[2], right), Put(at[2] + 4, bottom);
  Put(at[3], left), Put(at[3] + 4, bottom);
}
}  // namespace svr

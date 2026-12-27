// WWE SmackDown vs. Raw 2007: the glow of the arena's lights, steady.
//
// The halos (sub_82348DD0) and lens flares (sub_8234A6D8) get stronger and weaker over 10 calls: they count their calls and use
// the distance of (count + address / 16) from a multiple of 10, 0 to 5. It goes by steps: 3 times a second at the console's 30,
// 6 at 60. The halos cover the whole picture where there is fog, which then blinks. The count is held where the distance is 3.
#include <cstdint>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/types.h>

REXCVAR_DEFINE_BOOL(svr_steady_glow, true, "Game",
                    "The glow of the arena's lights (and the fog in it) keeps one strength; false: it flickers, as in the game");

REX_EXTERN(__imp__sub_82348DD0);
REX_EXTERN(__imp__sub_8234A6D8);

namespace {
void Hold(uint8_t* base, uint32_t object, uint32_t count_at) {
  if (!REXCVAR_GET(svr_steady_glow)) return;
  const uint32_t own = uint32_t(int32_t(object) >> 4) & 255;
  const uint32_t count = (13 - own % 10) % 10;
  uint8_t* p = base + object + count_at;
  p[0] = p[1] = p[2] = 0;
  p[3] = uint8_t(count);
}
}  // namespace

REX_HOOK_RAW(sub_82348DD0) {
  Hold(base, ctx.r3.u32, 148);
  __imp__sub_82348DD0(ctx, base);
}

REX_HOOK_RAW(sub_8234A6D8) {
  Hold(base, ctx.r3.u32, 208);
  __imp__sub_8234A6D8(ctx, base);
}

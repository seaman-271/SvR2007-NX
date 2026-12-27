// WWE SmackDown vs. Raw 2007: the crowd's camera flashes, at the console's pace and without lighting the ring and the crowd.
//
// Each step of the game sub_82264BA0 (r3: the flashes, +10884: the steps left) puts a white light (0.7) into the light sets of
// four groups while steps are left, takes it out at 0 and counts on down; in a celebration a new flash may start below -2.
// - The sets of the ring (groups 2 and 3 share it) and of the crowd (1): the light took the white mat and the crowd's signs over
//   the glow's cut-off in the celebration after a match, where the glow's strength is 5.0 (0.2 in a match), and they went blue
//   and white for a frame. These sets keep their own light. The wrestlers (0) are lit, and the cameras sparkle, as in the game.
// - The count goes by steps: at 60 a second the flashes came twice as often as at the console's 30. It goes down at most 30
//   times a second here.
#include <chrono>
#include <cstdint>
#include <cstring>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/types.h>

REXCVAR_DEFINE_BOOL(svr_flash_light, false, "Game",
                    "The crowd's camera flashes light the ring and the crowd too, as in the game: after a match the mat and "
                    "the signs flash blue and white. false: only the wrestlers are lit");

REX_EXTERN(__imp__sub_82264BA0);

namespace {

constexpr uint32_t kLightSets = 0x8293CE48;  // -> the arena's light sets (sub_821BD670 finds a group's)
constexpr uint32_t kLeftAlone[2] = {1, 2};  // groups: the crowd, the ring
constexpr uint32_t kStepsLeft = 10884;
constexpr auto kStep = std::chrono::milliseconds(25);  // under the console's 33 ms: a 30 fps game is as it was

uint32_t Load32(const uint8_t* base, uint32_t va) {
  const uint8_t* p = base + va;
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}

// As sub_821BD670: 0 when there is none.
uint32_t LightSet(const uint8_t* base, uint32_t group) {
  const uint32_t sets = Load32(base, kLightSets);
  if (!sets) return 0;
  if (Load32(base, sets + 296)) return Load32(base, sets + 292);
  if (int32_t(group) >= int32_t(Load32(base, sets + 68))) return 0;
  const uint32_t other = Load32(base, Load32(base, sets + 64) + group * 4);
  return other == 0xFFFFFFFFu ? Load32(base, Load32(base, sets + 56) + group * 4)
                              : Load32(base, Load32(base, sets + 80) + other * 4);
}

}  // namespace

REX_HOOK_RAW(sub_82264BA0) {
  using Clock = std::chrono::steady_clock;
  static Clock::time_point last{};  // the main thread's only
  const uint32_t flashes = ctx.r3.u32;
  const int32_t left = int32_t(Load32(base, flashes + kStepsLeft));
  uint8_t held[2][80];  // the four lights and the fifth colour the game writes
  uint32_t set[2] = {};
  if (left > 0 && !REXCVAR_GET(svr_flash_light))
    for (int i = 0; i < 2; ++i) set[i] = LightSet(base, kLeftAlone[i]);
  for (int i = 0; i < 2; ++i)
    if (set[i]) {
      std::memcpy(held[i], base + set[i] + 128, 64);
      std::memcpy(held[i] + 64, base + set[i] + 320, 16);
    }
  uint8_t count[4];
  std::memcpy(count, base + flashes + kStepsLeft, 4);
  __imp__sub_82264BA0(ctx, base);
  for (int i = 0; i < 2; ++i)
    if (set[i]) {
      std::memcpy(base + set[i] + 128, held[i], 64);
      std::memcpy(base + set[i] + 320, held[i] + 64, 16);
    }
  // Too soon after the last one: this step does not count. With 2 left the game keeps the lights it is about to replace, once.
  if (const auto now = Clock::now(); now - last >= kStep || left == 2 || left < -2)
    last = now;
  else
    std::memcpy(base + flashes + kStepsLeft, count, 4);
}

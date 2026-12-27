// SvR 2007: the game's screen stays 1280x720 (the base's file widened Nuts & Bolts' screen by hooks at its addresses).
#include "renut_engine/gpu/guest/widescreen.h"

namespace renut::gpu {
uint32_t GuestScreenWidth() { return 1280; }
}  // namespace renut::gpu

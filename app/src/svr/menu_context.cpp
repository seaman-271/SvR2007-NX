// Whether a menu has the controls (Switch A confirms, B cancels there; matches go by position), and the storage question.
#include <atomic>
#include <cstdint>

#include <rex/cvar.h>
#include <rex/input/menu_context.h>
#include <rex/logging.h>
#include <rex/ppc.h>
#include <rex/runtime.h>
#include <rex/system/xmemory.h>

#include "pad_prompts.h"

REXCVAR_DECLARE(bool, svr_menu_letters);
REXCVAR_DEFINE_BOOL(svr_skip_storage_question, true, "Game",
                    "Don't ask for a storage device at the start: the default one is taken");

namespace {
// The game's mode (in its settings block 0x82933AA8, +0x958): 1 menus, 7 an entrance, 2 a match. And the pause menu's flag,
// which the match's code reads throughout. Found by comparing the globals in each state (tools/svr/state_diff.py).
constexpr uint32_t kMode = 0x82934400, kPaused = 0x82948908;
// 0 from the arena's first picture to the match's decision (sub_8219F718, sub_821A2C68, sub_821A4858), else 1.
constexpr uint32_t kNotFighting = 0x82948928;
// The match's clock in frames: counts from the bell (sub_8219D318), 0 before it: the arena, the tip screen, the ring.
constexpr uint32_t kClock = 0x829489C8;
std::atomic<bool> g_menu{true};
}  // namespace

bool svr::InMenu() { return g_menu.load(std::memory_order_relaxed); }

void SvrContinueButton(bool confirms);  // switch_words.cpp

// Once a frame (SvrPaceSwap).
void SvrMenuContextTick() {
  auto* rt = rex::Runtime::instance();
  if (!rt || !rt->memory())
    return;
  const uint8_t* mode = rt->memory()->TranslateVirtual<const uint8_t*>(kMode);
  const uint8_t* paused = rt->memory()->TranslateVirtual<const uint8_t*>(kPaused);
  const uint8_t* idle = rt->memory()->TranslateVirtual<const uint8_t*>(kNotFighting);
  const uint8_t* clock = rt->memory()->TranslateVirtual<const uint8_t*>(kClock);
  const bool waiting = idle[3] || !(clock[0] | clock[1] | clock[2] | clock[3]);
  const uint32_t now = uint32_t(mode[2]) << 8 | mode[3];
  const bool menu = (now != 2 && now != 7) || paused[3] != 0;
  static uint32_t last = ~0u;
  if (const uint32_t state = now << 2 | (waiting ? 2 : 0) | menu; state != last) {
    last = state;
    REXLOG_INFO("[svr] mode {}: {} buttons", now, menu ? "menu" : now == 7 || waiting ? "play (A continues too)" : "play");
  }
  g_menu.store(menu, std::memory_order_relaxed);
  // The tip screen before a match explains play, so its letters are play's; A continues there as well as B. An entrance only
  // asks to be skipped (the Xbox's A or START): both skip it.
  using rex::input::FaceButtons;
  const FaceButtons face = !REXCVAR_GET(svr_menu_letters) ? FaceButtons::kPlay
                           : menu                         ? FaceButtons::kMenu
                           : now == 7 || waiting          ? FaceButtons::kConfirm
                                                          : FaceButtons::kPlay;
  SvrContinueButton(now == 2 && face == FaceButtons::kConfirm);
  rex::input::g_face_buttons.store(face, std::memory_order_relaxed);
}

// The start-up sequence's step 7 asks "Do you want to select a storage device?" (message 51040); step 8 goes to 9 on Yes,
// a notice ("A storage device has not been selected") shown while 10 and 11 take the device (XamShowDeviceSelectorUI answers
// with the default one, no screen). Straight to 10.
REX_EXTERN(__imp__sub_821B2EF8);
REX_HOOK_RAW(sub_821B2EF8) {
  if (!REXCVAR_GET(svr_skip_storage_question)) {
    __imp__sub_821B2EF8(ctx, base);
    return;
  }
  uint8_t* step = base + ctx.r3.u32 + 48;  // big endian
  step[0] = step[1] = step[2] = 0, step[3] = 10;
  REXLOG_INFO("[svr] storage question skipped: the default device");
}

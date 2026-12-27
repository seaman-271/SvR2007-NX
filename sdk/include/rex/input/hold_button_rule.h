/**
 * svr2007-nx (2026-12-26): one button held opens the game menu (input_menu_combo with a single button), and a tap still
 * reaches the game. While it is down the game does not see it; let go before hold_ms it is given to the game for tap_ms;
 * once held that long it is the menu's until it is let go.
 */
#pragma once
#include <cstdint>

namespace rex::input {
struct HoldButton {
  bool down = false;
  bool fired = false;
  int64_t since_ms = 0;
  int64_t tap_until_ms = 0;
};

// The buttons the game gets; s.fired: the menu's shortcut is held.
inline uint64_t ApplyHoldButton(HoldButton& s, uint64_t held, uint64_t button, int64_t now_ms, int64_t hold_ms,
                                int64_t tap_ms = 70) {
  const bool down = (held & button) == button;
  if (down && !s.down) {
    s.since_ms = now_ms;
    s.fired = false;
    s.tap_until_ms = 0;
  }
  if (down && now_ms - s.since_ms >= hold_ms) s.fired = true;
  if (!down) {
    if (s.down && !s.fired) s.tap_until_ms = now_ms + tap_ms;
    s.fired = false;
  }
  s.down = down;
  held &= ~button;
  return !down && now_ms < s.tap_until_ms ? held | button : held;
}
}  // namespace rex::input

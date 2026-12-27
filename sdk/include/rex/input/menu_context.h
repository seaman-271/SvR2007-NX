// svr2007-nx: set by the game's code: how the Switch's face buttons press the Xbox's. Each player's change waits until none
// of A, B, X and Y is held.
#pragma once
#include <atomic>
namespace rex::input {
enum class FaceButtons : int {
  kPlay,     // as input_xbox_layout says
  kMenu,     // by letter: A is A
  kConfirm,  // a screen that only asks to go on, among play's prompts: A and B both press the Xbox's A
};
inline std::atomic<FaceButtons> g_face_buttons{FaceButtons::kPlay};
}

// The game's button pictures with Switch buttons (svr_switch_prompts), and whether a menu has the controls.
#pragma once
#include <cstdint>

namespace svr {

// How a picture's buttons follow the game: not a button picture; the same everywhere; or another drawing in menus
// (A is A) and in play (by position: the Xbox's A is the Switch's B).
enum class PromptKind : uint8_t { kNone, kFixed, kMenu, kPlay };

// Whether a texture of this size may be a button picture (cheap; the bytes decide).
bool PadPromptSize(uint32_t width, uint32_t height, bool dxt5);

// 'data': the texture's only level, as the GPU reads it (DXT5 blocks, or 8-bit BGRA / ARGB texels), 'pitch' bytes a row
// of blocks or texels. When it is one of the button pictures, its buttons are redrawn in place.
PromptKind PadPromptDraw(uint32_t width, uint32_t height, bool dxt5, uint8_t* data, uint32_t pitch);

// The outlines of the controller's pictures: 16-bit texels (4 bits each, alpha on top), copied as they are (two bytes) or
// expanded to four ('expanded'). Redrawn in place as the Pro Controller's.
PromptKind PadOutlineDraw(uint32_t width, uint32_t height, bool expanded, uint8_t* data, uint32_t pitch);

// Whether a picture drawn as 'kind' is out of date now.
bool PadPromptStale(PromptKind kind);

// Whether a menu has the controls now: outside a match, or the match paused. Set once a frame by SvrMenuContextTick.
bool InMenu();

}  // namespace svr

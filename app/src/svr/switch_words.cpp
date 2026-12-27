// The game's texts name the Switch, not the Xbox 360 (svr_switch_words), START is the PLUS Button and BACK or SELECT the
// MINUS Button (svr_switch_prompts), and the tip screen's "Continue" names the button that continues. The texts are tables in
// pac/misc.pac: {u32 255, u32 count}, count x {offset, length, id, kind}, little endian, then the UTF-8 strings, each table on
// a 2 KB boundary with zeros after it (tools/svr/text_tables.py). A table is written again as it is read, longer texts using
// those zeros; the files are not touched.
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <rex/cvar.h>
#include <rex/filesystem/entry.h>
#include <rex/filesystem/read_filter.h>
#include <rex/input/menu_context.h>
#include <rex/logging.h>

#ifdef __SWITCH__
constexpr bool kOnSwitch = true;
#else
constexpr bool kOnSwitch = false;
#endif
REXCVAR_DEFINE_BOOL(svr_switch_words, kOnSwitch, "Game",
                    "The texts say Nintendo Switch and Nintendo Switch Online (false: Xbox 360 and Xbox Live)");
REXCVAR_DECLARE(bool, svr_switch_prompts);
REXCVAR_DECLARE(bool, input_xbox_layout);

namespace {
constexpr uint32_t kBlock = 0x800;

struct Word { std::string_view from, to; };
constexpr Word kWords[] = {  // in this order
    {"Xbox 360 Hard Drive", "microSD Card"},
    {"Disco rigido Xbox 360", "Scheda microSD"},
    {"Memory Unit Xbox 360", "Memoria Nintendo Switch"},
    {"Xbox 360 Memory Unit", "Nintendo Switch Memory"},
    {"Xbox 360 console", "Nintendo Switch"},
    {"console Xbox 360", "console Nintendo Switch"},
    {"Xbox Live Gold", "Nintendo Switch Online"},
    {"an Xbox Live", "a Nintendo Switch Online"},
    {"Xbox LIVE", "Nintendo Switch Online"},
    {"Xbox Live", "Nintendo Switch Online"},
    {"Xbox 360", "Nintendo Switch"},
    {"cbtain", "obtain"},
};

void Replace(std::string& text, std::string_view from, std::string_view to) {
  for (size_t at = 0; (at = text.find(from, at)) != text.npos; at += to.size())
    text.replace(at, from.size(), to);
}

// "Press  START button", "PRESS START BUTTON", "Premi il tasto START (avvio)": the word in capitals is always the button.
// Never longer than it was.
std::string PlusButton(std::string text) {
  const auto letter = [&](size_t i) { return i < text.size() && ((text[i] | 32) >= 'a' && (text[i] | 32) <= 'z'); };
  bool found = false;
  for (size_t at = 0; (at = text.find("START", at)) != text.npos; ++at) {
    if ((at && letter(at - 1)) || letter(at + 5))
      continue;
    text.replace(at, 5, "PLUS");
    found = true;
  }
  if (found) {
    Replace(text, "PLUS (avvio)", "PLUS");
    Replace(text, "Press  PLUS", "Press PLUS");
    Replace(text, "PLUS  Button", "PLUS Button");
    Replace(text, "PLUS button", "PLUS Button");
  }
  return text;
}

// The Xbox's Back button. (Other texts with these words are not the button: "A Select  B Back", "ARENA SELECT".)
constexpr Word kMinus[] = {
    {"Press the SELECT button", "Press the MINUS Button"},
    {"Press the BACK button", "Press the MINUS Button"},
    {"Premi il tasto SELECT", "Premi il tasto MINUS"},
    {"Premi BACK", "Premi MINUS"},
};

uint32_t Le(const uint8_t* p) {
  uint32_t v;
  std::memcpy(&v, p, 4);
  return v;
}

// The button before "Continue": in one text (868), or a text of its own beside the word (3105: the tip screen before a
// match). U+E009 is the Xbox's A.
constexpr uint32_t kButtonText = 3105;
constexpr uint8_t kContinue[] = {0xEE, 0x80, 0x89, 'C', 'o', 'n', 't', 'i', 'n', 'u', 'e', 0};
std::atomic<uint8_t*> g_continue[8];

std::atomic<uint8_t> g_button{0x89};  // the button it shows now

void NoteContinue(uint8_t* text) {
  text[2] = g_button.load();  // (the page copies its text as soon as it is read)
  static std::atomic<uint32_t> next{0};
  for (auto& slot : g_continue)
    if (slot.load() == text)
      return;
  g_continue[next++ % std::size(g_continue)] = text;
}

// One table at 'p'; 'room': the bytes from there to the read's end. False: no table.
bool Table(uint8_t* p, size_t room) {
  if (room < 24 || Le(p) != 255)
    return false;
  const uint32_t count = Le(p + 4), strings = 8 + count * 16;
  if (count < 8 || count > 20000 || strings >= room)
    return false;
  uint32_t end = strings;
  for (uint32_t i = 0; i < count; ++i) {
    const uint8_t* r = p + 8 + i * 16;
    if (Le(r) != end || !Le(r + 4) || Le(r + 4) > room - end)
      return false;
    end += Le(r + 4);
  }
  const bool words = REXCVAR_GET(svr_switch_words), plus = REXCVAR_GET(svr_switch_prompts);
  if (words || plus) {
    size_t limit = std::min<size_t>(room, (end + kBlock - 1) & ~size_t(kBlock - 1));
    for (size_t i = end; i < limit; ++i)
      if (p[i])
        limit = i;
    // All of it, or, should the longer names not fit, only what grows no text.
    for (const bool longer : {true, false}) {
      std::string out;
      std::vector<uint32_t> lengths(count);
      uint32_t changed = 0;
      for (uint32_t i = 0; i < count; ++i) {
        const uint8_t* r = p + 8 + i * 16;
        std::string text(reinterpret_cast<const char*>(p + Le(r)), Le(r + 4));
        if (plus && text.find("START") != text.npos)
          text = PlusButton(std::move(text)), ++changed;
        if (plus && (text.starts_with("Press the ") || text.starts_with("Premi "))) {
          const std::string before = text;
          for (const Word& w : kMinus)
            Replace(text, w.from, w.to);
          changed += text != before;
        }
        if (words && text.find("Xbox") != text.npos) {
          std::string now = text;
          for (const Word& w : kWords)
            for (size_t at = 0; (at = now.find(w.from, at)) != now.npos; at += w.to.size())
              now.replace(at, w.from.size(), w.to);
          if (longer || now.size() <= text.size())
            changed += now != text, text = std::move(now);
        }
        lengths[i] = uint32_t(text.size());
        out += text;
      }
      if (strings + out.size() > limit)
        continue;
      if (changed) {
        std::memcpy(p + strings, out.data(), out.size());
        std::memset(p + strings + out.size(), 0, limit - strings - out.size());
        for (uint32_t i = 0, at = strings; i < count; at += lengths[i++]) {
          std::memcpy(p + 8 + i * 16, &at, 4);
          std::memcpy(p + 12 + i * 16, &lengths[i], 4);
        }
        REXLOG_INFO("[svr] texts: {} of {} name the Switch or its buttons{}", changed, count, longer ? "" : " (the short ones)");
      }
      break;
    }
  }
  for (uint32_t i = 0; i < count; ++i) {
    const uint8_t* r = p + 8 + i * 16;
    if ((Le(r + 4) == sizeof kContinue && !std::memcmp(p + Le(r), kContinue, sizeof kContinue)) ||
        (Le(r + 8) == kButtonText && Le(r + 4) == 4 && !std::memcmp(p + Le(r), kContinue, 3)))
      NoteContinue(p + Le(r));
  }
  return true;
}

void Filter(rex::filesystem::Entry& entry, uint64_t offset, std::span<uint8_t> data) {
  const std::string& name = entry.name();
  if (name.size() != 8 || (name[0] | 32) != 'm' || (name[4] != '.') || strcasecmp(name.c_str(), "misc.pac"))
    return;
  for (size_t at = (kBlock - offset % kBlock) % kBlock; at + 24 < data.size(); at += kBlock)
    Table(data.data() + at, data.size() - at);
}
const bool g_set = (rex::filesystem::SetReadFilter(&Filter), true);
}  // namespace

// Once a frame (SvrMenuContextTick). Play's pictures are drawn by position: the Xbox's B is the Switch's A there. While A
// continues (kConfirm), the tip screen's text asks for that picture.
void SvrContinueButton(bool confirms) {
  const uint8_t want = confirms && REXCVAR_GET(svr_switch_prompts) && REXCVAR_GET(input_xbox_layout) ? 0x88 : 0x89;
  g_button.store(want);
  for (auto& slot : g_continue)
    if (uint8_t* text = slot.load(std::memory_order_relaxed);
        text && text[2] != want && text[0] == 0xEE && text[1] == 0x80 && (text[2] == 0x88 || text[2] == 0x89) &&
        (!text[3] || !std::memcmp(text + 3, kContinue + 3, sizeof kContinue - 3)))
      text[2] = want;
}

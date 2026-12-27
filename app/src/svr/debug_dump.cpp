// Test aid: svr_debug_dump = "SECONDS,SECONDS,...": the game's globals (0x82740000 to 0x829A0000), as stored, written to
// svr_debug_dump_dir/globals_SECONDS.bin at those times after the first controller read. Off (empty) by default.
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

#include <rex/cvar.h>
#include <rex/runtime.h>
#include <rex/system/xmemory.h>

REXCVAR_DEFINE_STRING(svr_debug_dump, "", "Game", "Test aid: seconds at which the game's globals are written to files");
REXCVAR_DEFINE_STRING(svr_debug_dump_dir, ".", "Game", "Test aid: where svr_debug_dump writes");

REXCVAR_DEFINE_STRING(svr_debug_capture, "", "Game",
                      "Test aid: a file; whenever it is there it is removed and a frame capture taken (s4ep2_frame_capture)");
namespace renut::gpu {
void S4CaptureRequest(int delay_ms, const char* why);  // render/draw.cpp
}

void SvrDebugDumpTick() {
  static const std::string capture = REXCVAR_GET(svr_debug_capture);
  if (!capture.empty() && std::remove(capture.c_str()) == 0) renut::gpu::S4CaptureRequest(0, "svr_debug_capture");
  static const auto start = std::chrono::steady_clock::now();
  static std::vector<int> times = [] {
    std::vector<int> t;
    std::stringstream in(REXCVAR_GET(svr_debug_dump));
    for (std::string s; std::getline(in, s, ',');) t.push_back(std::atoi(s.c_str()));
    return t;
  }();
  static size_t next = 0;
  if (next >= times.size() || std::chrono::steady_clock::now() - start < std::chrono::seconds(times[next])) return;
  auto* rt = rex::Runtime::instance();
  const auto* p = rt->memory()->TranslateVirtual<const uint8_t*>(0x82740000u);
  char name[32];
  std::snprintf(name, sizeof name, "/globals_%03d.bin", times[next++]);
  if (FILE* f = std::fopen((REXCVAR_GET(svr_debug_dump_dir) + name).c_str(), "wb")) {
    std::fwrite(p, 1, 0x260000, f);
    std::fclose(f);
  }
}

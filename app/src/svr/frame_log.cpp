// The dynamic resolution's budget by the game's frame rate, and a light log of the frame times (svr_frame_log): one line a
// second in memory, written to logs/rex/svr_frames.csv every 20 s, by a
// thread of the lowest priority. The full log (log_level) costs frames; this one does not.
#include <dirent.h>
#include <sys/stat.h>

#include <algorithm>
#include <ctime>
#include <utility>
#include <vector>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>

#ifdef __SWITCH__
#include <switch.h>
#endif

#include <rex/cvar.h>

#include "../renut_engine/perf/frame_stats.h"
#include "pad_prompts.h"

REXCVAR_DEFINE_BOOL(svr_frame_log, false, "Game",
                    "Frame times to logs/rex/svr_frames.csv, a line a second: the game's rate, frames a second, the "
                    "longest frame, and the milliseconds a frame of the game thread, the render thread and the GPU");

extern std::atomic<uint32_t> g_svr_unseen_steps;  // svr_game.cpp
extern std::atomic<uint64_t> g_svr_main_us;
extern std::atomic<uint64_t> g_svr_main_cpu_us;  // without its waits
extern std::atomic<uint64_t> g_svr_movie_us;     // movie_close.cpp

extern "C" const char* RexSwitchLogDir(void) __attribute__((weak));

namespace renut::gpu {
extern std::atomic<double> g_dynamic_budget_ms;
int32_t DynamicLinesNow();
}  // namespace renut::gpu

namespace {
std::mutex g_mutex;
std::string g_lines;
#ifdef __SWITCH__
constexpr int kFlushSeconds[2] = {5, 20};
#else
constexpr int kFlushSeconds[2] = {2, 2};  // test runs are ended without notice
#endif

// Of the crash reports (rex_crash*.log, rex_stderr*.log) only the newest stays.
void KeepNewestCrashLog() {
  const std::string dir = RexSwitchLogDir ? RexSwitchLogDir() : "";
  DIR* d = opendir(dir.empty() ? "." : dir.c_str());
  if (!d) return;
  std::vector<std::pair<time_t, std::string>> found;
  while (const dirent* e = readdir(d)) {
    const std::string name = e->d_name;
    if ((name.rfind("rex_crash", 0) != 0 && name.rfind("rex_stderr", 0) != 0) || !name.ends_with(".log")) continue;
    struct stat st {};
    if (stat((dir + name).c_str(), &st) == 0) found.push_back({st.st_mtime, dir + name});
  }
  closedir(d);
  std::sort(found.begin(), found.end());
  for (size_t i = 0; i + 1 < found.size(); ++i) std::remove(found[i].second.c_str());
}

void Writer() {
  // At most three logs: svr_frames.csv (this run), svr_frames_1.csv (the one before) and the last crash's.
  const std::string base = std::string(RexSwitchLogDir ? RexSwitchLogDir() : "") + "svr_frames", path = base + ".csv";
  bool first = true;
  for (;;) {
    std::this_thread::sleep_for(std::chrono::seconds(kFlushSeconds[first ? 0 : 1]));
    std::string lines;
    {
      std::lock_guard lock(g_mutex);
      lines.swap(g_lines);
    }
    if (first) {  // (a rename does not replace a file on the card)
      std::remove((base + "_2.csv").c_str());
      std::remove((base + "_1.csv").c_str());
      std::rename(path.c_str(), (base + "_1.csv").c_str());
      KeepNewestCrashLog();
    }
    if (FILE* f = std::fopen(path.c_str(), first ? "w" : "a")) {
      if (first)
        std::fputs("second,menu,target_fps,fps,frame_ms,worst_ms,game_ms,render_ms,gpu_ms,lines,shown,main_ms,movie_ms,main_cpu_ms\n", f);
      std::fwrite(lines.data(), 1, lines.size(), f);
      std::fclose(f);
    }
    first = false;
  }
}

// The Switch: a libnx thread. std::thread::detach throws there ("Function not implemented"), which ended the game at its
// first frame (the user's console, 2026-12-26); tools/svr/package.sh refuses a build that calls it.
void StartWriter() {
#ifdef __SWITCH__
  static ::Thread thread;
  if (R_SUCCEEDED(::threadCreate(&thread, [](void*) { Writer(); }, nullptr, nullptr, 64 * 1024, 0x3B, -2)))
    ::threadStart(&thread);  // (no log if it cannot be made)
#else
  std::thread(Writer).detach();
#endif
}
}  // namespace

// Once a frame (SvrPaceSwap).
void SvrFrameLogTick(uint32_t target_fps) {
  if (target_fps)  // a frame's length less what the present and the display's phase need
    renut::gpu::g_dynamic_budget_ms.store(target_fps <= 30 ? 31.0 : 15.4, std::memory_order_relaxed);
  if (!REXCVAR_GET(svr_frame_log))
    return;
  using Clock = std::chrono::steady_clock;
  static const Clock::time_point start = [] {
    StartWriter();
    return Clock::now();
  }();
  static int64_t last = -1;
  const int64_t second = std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - start).count();
  if (second == last)
    return;
  last = second;
  const auto s = renut::frame_stats::Get();
  const double steps = s.fps > 1 ? s.fps : 1;
  const uint32_t unseen = g_svr_unseen_steps.exchange(0, std::memory_order_relaxed);
  const double main_ms = double(g_svr_main_us.exchange(0, std::memory_order_relaxed)) / 1000.0 / steps;
  const double main_cpu_ms = double(g_svr_main_cpu_us.exchange(0, std::memory_order_relaxed)) / 1000.0 / steps;
  const double movie_ms = double(g_svr_movie_us.exchange(0, std::memory_order_relaxed)) / 1000.0 / steps;
  char line[200];
  std::snprintf(line, sizeof line, "%lld,%d,%u,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%.1f,%.1f,%.1f,%.1f\n", static_cast<long long>(second),
                svr::InMenu() ? 1 : 0, target_fps, s.fps, s.frame_ms, s.worst_ms, s.cpu_ms, s.render_thread_ms, s.gpu_ms,
                renut::gpu::DynamicLinesNow(),
                s.fps > unseen ? s.fps - unseen : 0.0, main_ms, movie_ms, main_cpu_ms);
  std::lock_guard lock(g_mutex);
  g_lines += line;
}

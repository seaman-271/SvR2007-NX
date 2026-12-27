// WWE SmackDown vs. Raw 2007: the game's own hooks (app/config/renut_hooks.toml), taken from the SvR 2007 recomp
// (https://github.com/nefariousjosiah/WWE-SVR2007-RECOMP: src/fps_hooks.cpp, loading_hooks.cpp, movie_loader.cpp,
// unlock_all.cpp, skip_intros.cpp, language.cpp, gpu_wait.cpp), where every address below was found and explained.
// Changed for the Switch: the game keeps its own 30 fps mode in entrances unless svr_60fps is set, and the frame limiter is
// the base's (src/katamari_keys.cpp renutFrameLimit), told the game's current rate at every Swap.
#include <ctime>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <thread>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc.h>
#include <rex/runtime.h>
#include <rex/system/xmemory.h>
#include <rex/thread.h>
#include <rex/types.h>

REXCVAR_DEFINE_BOOL(svr_60fps, false, "Game",
                    "Keep the game's 60 fps mode in entrances instead of its own 30 fps there, as matches have (the game's "
                    "timing follows the mode; needs a console that holds 60)");
REXCVAR_DEFINE_INT32(svr_load_slice_ms, 12, "Game",
                     "Milliseconds the loader may work per loading-screen frame (0 keeps the game's budget)")
    .range(0, 15);
REXCVAR_DEFINE_BOOL(svr_pace_outside_lock, true, "Game",
                    "Outside matches the frame limiter waits after the game releases its device lock, so loading gets the "
                    "device while the render thread waits");
REXCVAR_DEFINE_BOOL(svr_fast_loader_poll, true, "Game",
                    "The loader thread looks for more work after 1 ms instead of 16 ms while it has work");
REXCVAR_DEFINE_BOOL(svr_unlock_all, false, "Game",
                    "Every superstar, arena, attire, move and other unlockable is available; the save is not changed, but "
                    "rewards earned meanwhile are not recorded");
REXCVAR_DEFINE_BOOL(svr_skip_intros, false, "Game",
                    "Skip the legal screen's wait, the logo movie and the opening movie at startup");
REXCVAR_DEFINE_BOOL(svr_keep_speed, true, "Game",
                    "In matches and entrances the game keeps its speed when the console cannot draw every frame: a frame "
                    "that is late by a whole step has the next step played without its picture. false: the game slows down "
                    "with the frame rate, as on the Xbox 360");
REXCVAR_DEFINE_INT32(svr_skip_test, 0, "Game", "Test: every Nth step in matches and entrances goes without its picture (0: off)")
    .range(0, 60);
REXCVAR_DECLARE(uint32_t, user_language);

void renutSetPresentationInterval(uint32_t interval);  // src/katamari_keys.cpp
void renutFrameLimit();
void SvrDebugDumpTick();  // debug_dump.cpp
void SvrMenuContextTick();  // menu_context.cpp
void SvrFrameLogTick(uint32_t target_fps);  // frame_log.cpp

// The step being recorded on the game's render thread goes without its picture: no draw, clear, resolve or present
// (d3d/hooks/draw.cpp Active, device.cpp Swap). Changes only at the end of a Swap, on that thread.
std::atomic<bool> g_svr_step_unseen{false};
std::atomic<uint32_t> g_svr_unseen_steps{0};    // for the frame log
std::atomic<uint64_t> g_svr_main_cpu_us{0};     // the same without the time it waited
std::atomic<uint64_t> g_svr_main_us{0};         // the main thread's work, for the frame log

namespace {

using Clock = std::chrono::steady_clock;

uint8_t* GuestAt(uint32_t va) {
  auto* rt = rex::Runtime::instance();
  return rt && rt->memory() ? rt->memory()->TranslateVirtual<uint8_t*>(va) : nullptr;
}
uint32_t LoadBe32(const uint8_t* p) {
  return p ? uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3] : 0;
}
void StoreBe32(uint8_t* p, uint32_t v) {
  p[0] = uint8_t(v >> 24), p[1] = uint8_t(v >> 16), p[2] = uint8_t(v >> 8), p[3] = uint8_t(v);
}

// The frame-rate mode's struct (sub_824297D8, sub_82429A30, sub_82429AA8): +8 the target fps (60, 50, 30, 25).
constexpr uint32_t kFrameRateMode = 0x8295D1A4;

std::atomic<bool> g_gameplay{false};
void SetGameplay(bool on) {
  if (g_gameplay.exchange(on, std::memory_order_relaxed) != on)
    REXLOG_INFO("[svr] {} gameplay", on ? "entering" : "leaving");
}
bool InGameplay() { return g_gameplay.load(std::memory_order_relaxed); }

// An entrance or a match on the screen. (The game's change to 30 fps, SetGameplay, comes with an entrance only.)
bool Playing() {
  static const uint8_t* mode = GuestAt(0x82934400);  // 7 an entrance, 2 a match
  const uint32_t now = LoadBe32(mode);
  return InGameplay() || now == 2 || now == 7;
}

// The game advances one fixed step (1/60 s) a frame, so a late frame is a slower game. This keeps count of how far the
// game is behind the clock, lets it run ahead of the limiter until it has caught up, and once it is a whole step behind
// has a step played without its picture (never two in a row). Hitches (loading) are not made up for.
class SpeedKeeper {
 public:
  void Release(uint32_t target) {
    const bool on = REXCVAR_GET(svr_keep_speed) && target == 60 && Playing();
    const double step = 1000.0 / 60.0;
    if (!on) {
      behind_ = 0, calm_ = kCalmSteps;
      Unseen(false);
      renutFrameLimit();
      last_ = Clock::now();
      return;
    }
    if (behind_ + Ms(Clock::now() - last_) - step < 1.0)
      renutFrameLimit();
    const Clock::time_point now = Clock::now();
    const double took = Ms(now - last_);
    last_ = now;
    if (took > kHitchMs)
      behind_ = 0, calm_ = kCalmSteps;
    else  // (the small term: a display a little slower than 60.00 Hz is not a debt)
      behind_ = std::clamp(behind_ + took - step - 0.05, 0.0, 3 * step);
    if (calm_ > 0)
      --calm_;
    const int test = REXCVAR_GET(svr_skip_test);
    const bool was = g_svr_step_unseen.load(std::memory_order_relaxed);
    Unseen(!was && !calm_ && (behind_ >= step || (test > 0 && ++count_ % test == 0)));
  }

 private:
  static constexpr double kHitchMs = 60.0;
  static constexpr int kCalmSteps = 30;
  static double Ms(Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }
  static void Unseen(bool on) {
    g_svr_step_unseen.store(on, std::memory_order_relaxed);
    if (on)
      g_svr_unseen_steps.fetch_add(1, std::memory_order_relaxed);
  }
  Clock::time_point last_ = Clock::now();
  double behind_ = 0;
  int calm_ = kCalmSteps, count_ = 0;
};
SpeedKeeper g_speed;  // the game's render thread

// Set by a Swap whose limiter wait is left to SvrRenderLockReleasedHook; both run on the render thread.
thread_local bool t_pace_pending = false;

}  // namespace

bool SvrInGameplay() { return Playing(); }

// Test aid: a slow renderer in matches and entrances (the render thread, before a present).
REXCVAR_DEFINE_INT32(svr_slow_test, 0, "Game", "Test: milliseconds the render thread sleeps a frame in matches and entrances")
    .range(0, 200);
REXCVAR_DEFINE_INT32(svr_slow_main_test, 0, "Game", "Test: milliseconds the main thread sleeps a step in matches and entrances")
    .range(0, 200);
void SvrSlowTest() {
  if (const int ms = REXCVAR_GET(svr_slow_test); ms > 0 && Playing())
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// ---- Frame rate -----------------------------------------------------------------------------------------------------

void SvrSetFrameRateHook(PPCRegister& r3) {
  if (REXCVAR_GET(svr_60fps) && (r3.u32 == 30 || r3.u32 == 25))
    r3.u64 = r3.u32 == 30 ? 60 : 50;
}

// "Drop to 30 (25) fps": gameplay starts. true leaves the function out.
bool SvrSkip30ModeHook() {
  SetGameplay(true);
  return REXCVAR_GET(svr_60fps);
}

// "Back to 60 (50) fps": gameplay ended.
void SvrBack60ModeHook() { SetGameplay(false); }

// The cutscene captions' times are 30 fps frames, turned into 60ths with the current target: right only at 30 (25).
static void CaptionFps(PPCRegister& fps) {
  if (fps.u32 >= 50)
    fps.u64 = fps.u32 / 2;
}
void SvrCaptionFpsShowHook(PPCRegister& r30) { CaptionFps(r30); }
void SvrCaptionFpsHideHook(PPCRegister& r31) { CaptionFps(r31); }

// In the game's own swap function, which Renut's Swap replaces: only the original's path (no renderer) gets here.
void SvrFrameSwapHook() {}

// The end of Renut's Swap (d3d/hooks/device.cpp), in place of a bare renutFrameLimit(): the limiter follows the game's mode
// (the original waited one or two refreshes there), and outside gameplay its wait moves behind the device lock.
void SvrPaceSwap() {
  SvrDebugDumpTick();
  SvrMenuContextTick();
  const uint32_t target = LoadBe32(GuestAt(kFrameRateMode + 8));
  SvrFrameLogTick(target);
  static std::atomic<uint32_t> last{0};
  if (target && last.exchange(target, std::memory_order_relaxed) != target)
    renutSetPresentationInterval(target <= 30 ? 2 : 1);
  if (REXCVAR_GET(svr_pace_outside_lock) && !Playing()) {
    g_svr_step_unseen.store(false, std::memory_order_relaxed);
    if (t_pace_pending)  // a Swap outside the render loop: nobody took the last wait
      renutFrameLimit();
    t_pace_pending = true;
    return;
  }
  t_pace_pending = false;
  g_speed.Release(target);
}

// This thread's time on a core so far, in microseconds.
#ifdef __SWITCH__
extern "C" uint32_t svcGetInfo(uint64_t* out, uint32_t id0, uint32_t handle, uint64_t id1);
static uint64_t ThreadCpuUs() {
  uint64_t ticks = 0;  // (25: ThreadTickCount, 19.2 MHz; 0xFFFF8000: this thread)
  return svcGetInfo(&ticks, 25, 0xFFFF8000u, ~0ull) == 0 ? ticks * 10 / 192 : 0;
}
#else
static uint64_t ThreadCpuUs() {
  timespec t{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
  return uint64_t(t.tv_sec) * 1000000 + uint64_t(t.tv_nsec) / 1000;
}
#endif

// The main thread's step (sub_821CBFC0's loop calls nothing else but the hand-over to the render thread).
REX_EXTERN(__imp__sub_82417278);
REX_HOOK_RAW(sub_82417278) {
  const Clock::time_point start = Clock::now();
  const uint64_t cpu = ThreadCpuUs();
  __imp__sub_82417278(ctx, base);
  g_svr_main_cpu_us.fetch_add(ThreadCpuUs() - cpu, std::memory_order_relaxed);
  if (const int ms = REXCVAR_GET(svr_slow_main_test); ms > 0 && Playing()) [[unlikely]]
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
  g_svr_main_us.fetch_add(uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start).count()),
                          std::memory_order_relaxed);
}

// ---- Loading --------------------------------------------------------------------------------------------------------

// The render loop (sub_82445240) just released the device lock.
void SvrRenderLockReleasedHook() {
  if (t_pace_pending) {
    t_pace_pending = false;
    renutFrameLimit();
  }
}

// The loader's budget for one loading-screen frame, in hundredths of a second; never lowered.
void SvrLoaderBudgetHook(PPCRegister& f13) {
  const int slice = REXCVAR_GET(svr_load_slice_ms);
  if (slice > 0 && !InGameplay())
    f13.f64 = std::max(f13.f64, slice / 10.0);
}

static thread_local bool t_loader_had_work = false;
void SvrLoaderSleepHook(PPCRegister& r3) {
  if (t_loader_had_work && REXCVAR_GET(svr_fast_loader_poll) && !InGameplay())
    r3.u64 = 1;
  t_loader_had_work = false;
}
void SvrLoaderWorkHook() { t_loader_had_work = true; }

// The Bink player's background loader starts its loop over: it ran flat out while a movie's buffer was under half full.
void SvrMovieLoaderTurnHook() {
  thread_local Clock::time_point last{};
  thread_local int turns = 0;
  if (Clock::now() - last > std::chrono::milliseconds(5))
    turns = 0;
  if (++turns > 4)
    rex::thread::Sleep(std::chrono::microseconds(1000));
  last = Clock::now();
}

// ---- Options --------------------------------------------------------------------------------------------------------

// sub_8253BEA0 answered whether item r31 is unlocked (r3). The item table: 395 entries of 12 bytes, +4 non-zero when the
// item can be unlocked.
void SvrUnlockAllHook(PPCRegister& r3, PPCRegister& r31) {
  if (!REXCVAR_GET(svr_unlock_all) || r3.u32 || r31.u32 >= 395)
    return;
  const uint8_t* entry = GuestAt(0x82966270 + r31.u32 * 12);
  if (entry && entry[4])
    r3.u64 = 1;
}

// Wide screens need the recomp's own renderer (it widens the targets and refits the 2D): 16:9 here.
void SvrCameraAspectHook(PPCRegister&, PPCRegister&) {}

// The legal screen counts to 300 frames; the sequencer's scene 3 (logos) becomes 5 (title screen).
void SvrSkipIntrosLegalHook(PPCRegister& r11) {
  if (REXCVAR_GET(svr_skip_intros) && r11.s32 <= 300)
    r11.u64 = 301;
}
void SvrSkipIntrosMoviesHook(PPCRegister& r11) {
  if (REXCVAR_GET(svr_skip_intros) && r11.u32 == 3)
    r11.u64 = 5;
}

// The game's text is English (1) or Italian (3); its setup maps the console's language, then sets English regardless.
static bool ItalianPicked() { return REXCVAR_GET(user_language) == 6; }
REX_EXTERN(__imp__sub_821B9650);
REX_HOOK_RAW(sub_821B9650) {
  __imp__sub_821B9650(ctx, base);
  if (ItalianPicked())
    if (uint8_t* language = GuestAt(0x82934454))
      StoreBe32(language, 3);
}
REX_EXTERN(__imp__sub_821B8ED8);
REX_HOOK_RAW(sub_821B8ED8) {
  if (ctx.r3.u32 == 1 && ItalianPicked())
    ctx.r3.u64 = 3;
  __imp__sub_821B8ED8(ctx, base);
}

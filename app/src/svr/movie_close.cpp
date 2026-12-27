// WWE SmackDown vs. Raw 2007: a movie is not closed while its "next frame" job still runs.
//
// The render thread runs a playing movie's commands (sub_824474F8: r3 the command, +16 the movie, +24 its state: 0 opened,
// 1 next frame, 2 next frame and notify, 3 close). State 2 decodes the frame there but leaves BinkNextFrame to a job
// thread (sub_8243F688 posts sub_8243EA90 with the movie's slot + 176). State 3 calls BinkClose, which clears the Bink,
// without waiting for that job: a job that came late read a cleared Bink and called its null read function (one PC start
// in about thirty, 2026-12-26, with the game at a 240 Hz display's rate). Close waits for the movie's job here.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <unordered_map>

#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/types.h>

REX_EXTERN(__imp__sub_824474F8);
REX_EXTERN(__imp__sub_8243EA90);

std::atomic<uint64_t> g_svr_movie_us{0};  // the decodes' time, for the frame log

namespace {

constexpr uint32_t kJobSlots = 0x82964A70;  // -> the table sub_8243F688 looks the movie's slot (+276) up in
constexpr auto kLongestWait = std::chrono::milliseconds(500);  // never a hang: past it, close as the game did

std::mutex g_mutex;
std::condition_variable g_done;
std::unordered_map<uint32_t, int> g_pending;  // a job's argument -> its jobs posted and not finished

uint32_t Load32(const uint8_t* base, uint32_t va) {
  const uint8_t* p = base + va;
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}

// The argument the movie's job gets; 0: no slot (the game posts no job then).
uint32_t JobArgument(const uint8_t* base, uint32_t movie) {
  const uint32_t table = Load32(base, kJobSlots);
  const uint32_t slot = table ? Load32(base, table + (Load32(base, movie + 276) + 8) * 4) : 0;
  return slot ? slot + 176 : 0;
}

uint64_t NowUs() {
  return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch())
                      .count());
}

}  // namespace

REX_HOOK_RAW(sub_824474F8) {
  const uint32_t command = ctx.r3.u32;
  const uint32_t movie = Load32(base, command + 16);
  const uint32_t state = Load32(base, command + 24);
  if (movie && Load32(base, movie + 252) && (state == 2 || state == 3)) {
    if (const uint32_t job = JobArgument(base, movie)) {
      std::unique_lock lock(g_mutex);
      if (state == 2) {
        ++g_pending[job];
      } else if (g_pending.contains(job)) {
        const bool done = g_done.wait_for(lock, kLongestWait, [&] { return !g_pending.contains(job); });
        REXLOG_INFO("[svr] movie {:08X}: close {} its next-frame job", movie, done ? "waited for" : "gave up waiting for");
        g_pending.erase(job);
      }
    }
  }
  const uint64_t start = NowUs();
  __imp__sub_824474F8(ctx, base);
  g_svr_movie_us.fetch_add(NowUs() - start, std::memory_order_relaxed);
}

// The job: BinkNextFrame on the movie at [r3], then [r3 + 4] = 4.
REX_HOOK_RAW(sub_8243EA90) {
  const uint32_t job = ctx.r3.u32;
  __imp__sub_8243EA90(ctx, base);
  {
    std::lock_guard lock(g_mutex);
    if (auto it = g_pending.find(job); it != g_pending.end() && --it->second <= 0)
      g_pending.erase(it);
  }
  g_done.notify_all();
}

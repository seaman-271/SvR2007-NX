// Redraws every picture of out/prompts (find_prompts.py) and writes DDS files. usage: prompt_test IN_DIR OUT_DIR menu|play
#include <filesystem>
#include <fstream>
#include <iterator>
#include <cstdio>
#include "../../app/src/svr/pad_prompts.h"
static bool g_menu; bool svr::InMenu() { return g_menu; }
#include "../../app/src/svr/pad_prompts.cpp"
bool FLAG_stub = true;
int main(int, char** v) {
  g_menu = v[3][0] == 'm'; int n = 0;
  for (auto& f : std::filesystem::directory_iterator(v[1])) {
    if (f.path().extension() != ".dds") continue;
    std::ifstream in(f.path(), std::ios::binary); std::vector<char> d((std::istreambuf_iterator<char>(in)), {});
    uint32_t h, w; std::memcpy(&h, &d[12], 4); std::memcpy(&w, &d[16], 4); bool dxt5 = !std::memcmp(&d[84], "DXT5", 4);
    const bool half = d[88] == 16 && !dxt5; auto* px = reinterpret_cast<uint8_t*>(&d[128]);
    auto k = half ? svr::PadOutlineDraw(w, h, false, px, w * 2) : svr::PadPromptDraw(w, h, dxt5, px, w * 4);
    if (k == svr::PromptKind::kNone) { std::printf("not matched: %s\n", f.path().filename().c_str()); continue; }
    ++n; std::ofstream(std::filesystem::path(v[2]) / f.path().filename(), std::ios::binary).write(d.data(), d.size());
  }
  std::printf("%d redrawn\n", n);
}

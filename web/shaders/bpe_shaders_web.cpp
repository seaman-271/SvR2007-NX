// SPDX-License-Identifier: GPL-3.0-or-later
// tools/svr/bpe_shaders.cpp for the installer page: the shader containers of one of the game's files, also inside Yuke's "BPE "
// blocks. scan(bytes, size) -> how many new ones; get(i, &size) -> the container.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <emscripten.h>
#include <set>
#include <string>
#include <vector>
using V = std::vector<uint8_t>;
static uint32_t Be(const uint8_t* p) { return uint32_t(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint32_t Le(const uint8_t* p) { return uint32_t(p[3]) << 24 | p[2] << 16 | p[1] << 8 | p[0]; }
static bool Unpack(const uint8_t* p, size_t n, size_t want, V& out) {
  out.clear(); out.reserve(want);
  size_t i = 0; uint8_t left[256], right[256], stack[512];
  while (i < n && out.size() < want) {
    for (int k = 0; k < 256; ++k) left[k] = uint8_t(k);
    int c = 0;
    for (int count = p[i++];;) {
      if (count > 127) { c += count - 127; count = 0; }
      if (c == 256) break;
      for (int k = 0; k <= count; ++k, ++c) {
        if (c > 255 || i >= n) return false;
        left[c] = p[i++];
        if (c != left[c]) { if (i >= n) return false; right[c] = p[i++]; }
      }
      if (c == 256) break;
      if (i >= n) return false;
      count = p[i++];
    }
    if (i + 2 > n) return false;
    int size = p[i] | p[i + 1] << 8; i += 2;
    for (int sp = 0;;) {
      uint8_t v;
      if (sp) v = stack[--sp];
      else { if (!size--) break; if (i >= n) return false; v = p[i++]; }
      if (v == left[v]) { if (out.size() >= want) return false; out.push_back(v); }
      else { if (sp > 509) return false; stack[sp++] = right[v]; stack[sp++] = left[v]; }
    }
  }
  return out.size() == want;
}
static std::set<std::string> g_seen; static std::vector<std::string> g_found; static size_t g_blocks, g_bad;
static int Scan(const uint8_t* d, size_t n, int depth) {
  int found = 0;
  for (size_t o = 0; o + 0x24 < n; ++o) {
    if (d[o] == 0x10 && d[o + 1] == 0x2A && (d[o + 2] == 0x0E || d[o + 2] == 0x11) && d[o + 3] < 2) {
      const uint32_t v = Be(d + o + 4), ph = Be(d + o + 8), a = Be(d + o + 12), b = Be(d + o + 16), c = Be(d + o + 20);
      if (v >= 0x18 && v < 0x10000 && ph && ph < 0x100000 && o + v + ph <= n && a < v && b < v && c < v) {
        std::string s((const char*)d + o, v + ph);
        if (g_seen.insert(s).second) g_found.push_back(s);
        ++found;
      }
    } else if (d[o] == 'B' && !memcmp(d + o, "BPE ", 4) && depth < 4) {
      const uint32_t packed = Le(d + o + 8), raw = Le(d + o + 12);
      if (packed && raw && raw < (256u << 20) && o + 16 + packed <= n) {
        V u; ++g_blocks;
        if (Unpack(d + o + 16, packed, raw, u)) { found += Scan(u.data(), u.size(), depth + 1); o += 15 + packed; }
        else ++g_bad;
      }
    }
  }
  return found;
}
extern "C" {
EMSCRIPTEN_KEEPALIVE int scan(const uint8_t* d, size_t n) { const size_t k = g_found.size(); Scan(d, n, 0); return int(g_found.size() - k); }
EMSCRIPTEN_KEEPALIVE const char* get(int i, uint32_t* n) { *n = uint32_t(g_found[i].size()); return g_found[i].data(); }
EMSCRIPTEN_KEEPALIVE int bad() { return int(g_bad); }
}

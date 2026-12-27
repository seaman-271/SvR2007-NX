// SvR 2007 port: compiles one HLSL file with dxcompiler.dll under Wine, for the shader translator on Linux
// (app/thirdparty/reblue-XenosRecomp/XenosRecomp/dxc_compiler.cpp, SVR_DXC_WINE).
//   dxch.exe <in.hlsl> <out.bin> <arguments as the translator gives them, one per argument>
// Freestanding: kernel32 only. Built by tools/svr/dxc_wine/build.sh.
typedef unsigned long long u64; typedef unsigned int u32; typedef int HR; typedef unsigned short wc;
extern "C" {
__declspec(dllimport) void* LoadLibraryW(const wc*); __declspec(dllimport) void* GetProcAddress(void*, const char*);
__declspec(dllimport) wc* GetCommandLineW(); __declspec(dllimport) void ExitProcess(u32);
__declspec(dllimport) void* CreateFileW(const wc*, u32, u32, void*, u32, u32, void*);
__declspec(dllimport) int ReadFile(void*, void*, u32, u32*, void*); __declspec(dllimport) int WriteFile(void*, const void*, u32, u32*, void*);
__declspec(dllimport) u32 GetFileSize(void*, u32*); __declspec(dllimport) void* GetStdHandle(u32);
__declspec(dllimport) void* VirtualAlloc(void*, u64, u32, u32); __declspec(dllimport) int CloseHandle(void*);
int _fltused = 0;
}
struct Guid { u32 a; unsigned short b, c; unsigned char d[8]; };
static const Guid kClsidCompiler = {0x73e22d93, 0xe6ce, 0x47f3, {0xb5, 0xbf, 0xf0, 0x66, 0x4f, 0x39, 0xc1, 0xb0}};
static const Guid kIidCompiler3 = {0x228B4687, 0x5A6A, 0x4730, {0x90, 0x0C, 0x97, 0x02, 0xB2, 0x20, 0x3F, 0x54}};
static const Guid kIidResult = {0x58346CDA, 0xDDE7, 0x4497, {0x94, 0x61, 0x6F, 0x87, 0xAF, 0x5E, 0x06, 0x59}};
static const Guid kIidBlob = {0x8BA5FB08, 0x5195, 0x40e2, {0xAC, 0x58, 0x0D, 0x98, 0x9C, 0x3A, 0x01, 0x02}};
struct Unk { virtual HR QI(const Guid&, void**) = 0; virtual u32 AddRef() = 0; virtual u32 Release() = 0; };
struct Blob : Unk { virtual void* Ptr() = 0; virtual u64 Size() = 0; };
struct Buffer { const void* p; u64 n; u32 enc; };
struct Result : Unk { virtual HR GetStatus(HR*) = 0; virtual HR GetResult(Blob**) = 0; virtual HR GetErrorBuffer(Blob**) = 0;
  virtual int HasOutput(int) = 0; virtual HR GetOutput(int, const Guid&, void**, void**) = 0; };
struct Compiler3 : Unk { virtual HR Compile(const Buffer*, const wc**, u32, void*, const Guid&, void**) = 0; };
static void Say(const void* p, u64 n) { u32 w; WriteFile(GetStdHandle(u32(-12)), p, u32(n), &w, nullptr); }
static void Die(const char* s) { u64 n = 0; while (s[n]) ++n; Say(s, n); ExitProcess(2); }
extern "C" void Start() {
  static wc* argv[64]; u32 argc = 0; wc* c = GetCommandLineW();
  while (*c && argc < 64) {
    while (*c == ' ') ++c;
    if (!*c) break;
    const bool q = *c == '"'; if (q) ++c;
    argv[argc++] = c;
    while (*c && *c != (q ? '"' : ' ')) ++c;
    if (*c) *c++ = 0;
  }
  if (argc < 4) Die("dxch: in out args...\n");
  void* f = CreateFileW(argv[1], 0x80000000u, 1, nullptr, 3, 0, nullptr);
  if (f == (void*)-1) Die("dxch: no input\n");
  const u32 n = GetFileSize(f, nullptr); u32 got = 0;
  char* text = (char*)VirtualAlloc(nullptr, n + 16, 0x3000, 4);
  if (!ReadFile(f, text, n, &got, nullptr) || got != n) Die("dxch: read\n");
  static const wc dll[] = {'d','x','c','o','m','p','i','l','e','r','.','d','l','l',0};
  void* m = LoadLibraryW(dll); if (!m) Die("dxch: no dxcompiler.dll\n");
  auto make = (HR (*)(const Guid&, const Guid&, void**))GetProcAddress(m, "DxcCreateInstance");
  Compiler3* k = nullptr; if (!make || make(kClsidCompiler, kIidCompiler3, (void**)&k) < 0) Die("dxch: no IDxcCompiler3\n");
  Buffer b = {text, n, 0}; Result* r = nullptr;
  if (k->Compile(&b, (const wc**)argv + 3, argc - 3, nullptr, kIidResult, (void**)&r) < 0 || !r) Die("dxch: Compile\n");
  HR status = -1; r->GetStatus(&status); Blob* o = nullptr;
  if (r->GetErrorBuffer(&o) >= 0 && o && o->Size() > 1) Say(o->Ptr(), o->Size() - 1);
  if (status < 0) ExitProcess(1);
  o = nullptr; if (r->GetOutput(1, kIidBlob, (void**)&o, nullptr) < 0 || !o) Die("dxch: no object\n");
  f = CreateFileW(argv[2], 0x40000000u, 0, nullptr, 2, 0x80, nullptr); u32 w = 0;
  if (!WriteFile(f, o->Ptr(), u32(o->Size()), &w, nullptr) || w != o->Size()) Die("dxch: write\n");
  CloseHandle(f); ExitProcess(0);
}

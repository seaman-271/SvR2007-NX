#include "dxc_compiler.h"

#ifdef SVR_DXC_WINE
// SvR 2007 port, on Linux without a native DXC: each compile runs dxcompiler.dll under Wine (tools/svr/dxc_wine).
// SVR_DXC_HELPER: dxch.exe's path; SVR_DXC_TMP: a folder for the intermediate files.
#include <atomic>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
namespace {
struct FileBlob final : IDxcBlob {
    std::vector<uint8_t> data;
    std::atomic<ULONG> refs{1};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) override { return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override { const ULONG n = --refs; if (!n) delete this; return n; }
    LPVOID STDMETHODCALLTYPE GetBufferPointer() override { return data.data(); }
    SIZE_T STDMETHODCALLTYPE GetBufferSize() override { return data.size(); }
};
IDxcBlob* RunWine(const std::string& source, const wchar_t* const* args, uint32_t count) {
    static std::atomic<uint32_t> serial{0};
    const char* helper = std::getenv("SVR_DXC_HELPER");
    const char* tmp = std::getenv("SVR_DXC_TMP");
    if (!helper || !tmp) { fputs("SVR_DXC_HELPER / SVR_DXC_TMP not set\n", stderr); std::exit(3); }
    const std::string stem = std::string(tmp) + "/" + std::to_string(getpid()) + "_" + std::to_string(serial++);
    const std::string in = stem + ".hlsl", out = stem + ".bin";
    if (FILE* f = fopen(in.c_str(), "wb")) { fwrite(source.data(), 1, source.size(), f); fclose(f); }
    std::vector<std::string> words{"wine", helper, "Z:" + in, "Z:" + out};
    for (uint32_t i = 0; i < count; ++i) { std::string a; for (const wchar_t* c = args[i]; *c; ++c) a += char(*c); words.push_back(a); }
    std::vector<char*> argv; for (auto& w : words) argv.push_back(w.data()); argv.push_back(nullptr);
    pid_t pid; int status = -1;
    if (posix_spawnp(&pid, "wine", nullptr, nullptr, argv.data(), environ) == 0) waitpid(pid, &status, 0);
    FileBlob* blob = nullptr;
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
        if (FILE* f = fopen(out.c_str(), "rb")) {
            blob = new FileBlob; fseek(f, 0, SEEK_END); blob->data.resize(ftell(f)); fseek(f, 0, SEEK_SET);
            if (fread(blob->data.data(), 1, blob->data.size(), f) != blob->data.size()) { delete blob; blob = nullptr; }
            fclose(f);
        }
    if (blob) unlink(in.c_str()); else fprintf(stderr, "DXC (Wine) failed: %s\n", in.c_str());
    unlink(out.c_str());
    return blob;
}
}  // namespace
#endif

DxcCompiler::DxcCompiler()
{
#ifndef SVR_DXC_WINE
    HRESULT hr = DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&dxcCompiler));
    assert(SUCCEEDED(hr));
#endif
}

DxcCompiler::~DxcCompiler()
{
    if (dxcCompiler) dxcCompiler->Release();
}

IDxcBlob* DxcCompiler::compile(const std::string& shaderSource, bool compilePixelShader, bool compileLibrary, bool compileSpirv,
                               bool deko3d)
{
    DxcBuffer source{};
    source.Ptr = shaderSource.c_str();
    source.Size = shaderSource.size();

    const wchar_t* args[32]{};
    uint32_t argCount = 0;

    const wchar_t* target = nullptr;
    if (compileLibrary)
    {
        assert(!compileSpirv);
        target = L"-T lib_6_3";
    }
    else
    {
        if (compilePixelShader)
            target = L"-T ps_6_0";
        else
            target = L"-T vs_6_0";
    }

    args[argCount++] = target;
    args[argCount++] = L"-HV 2021";
    args[argCount++] = L"-all-resources-bound";

    if (compileSpirv)
    {
        args[argCount++] = L"-spirv";
        args[argCount++] = L"-fvk-use-dx-layout";

        // banjo-nx: deko3d 0.5.0 with its upper-left origin maps D3D's clip space (y up) to the top row as it is.
        if (!compilePixelShader && !deko3d)
            args[argCount++] = L"-fvk-invert-y";
        if (deko3d)
            args[argCount++] = L"-DBANJO_DEKO3D";
    }
    else
    {
        args[argCount++] = L"-Wno-ignored-attributes";
        args[argCount++] = L"-Qstrip_reflect";
    }

    args[argCount++] = L"-Qstrip_debug";

    // Keep the HLSL preprocessor in step with how this tool was built so
    // shader_common.h selects the matching constant layout.
#ifdef REBLUE_RECOMP
    args[argCount++] = L"-DREBLUE_RECOMP";
#elif defined(RENUT_RECOMP)
    args[argCount++] = L"-DRENUT_RECOMP";
#elif defined(UNLEASHED_RECOMP)
    args[argCount++] = L"-DUNLEASHED_RECOMP";
#endif

#ifdef SVR_DXC_WINE
    return RunWine(shaderSource, args, argCount);
#else
    IDxcResult* result = nullptr;
    HRESULT hr = dxcCompiler->Compile(&source, args, argCount, nullptr, IID_PPV_ARGS(&result));

    IDxcBlob* object = nullptr;
    if (SUCCEEDED(hr))
    {
        assert(result != nullptr);

        HRESULT status;
        hr = result->GetStatus(&status);
        assert(SUCCEEDED(hr));

        if (FAILED(status))
        {
            if (result->HasOutput(DXC_OUT_ERRORS))
            {
                IDxcBlobUtf8* errors = nullptr;
                hr = result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&errors), nullptr);
                assert(SUCCEEDED(hr) && errors != nullptr);

                fputs(errors->GetStringPointer(), stderr);

                errors->Release();
            }
        }
        else
        {
            hr = result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&object), nullptr);
            assert(SUCCEEDED(hr) && object != nullptr);
        }

        result->Release();
    }
    else
    {
        assert(result == nullptr);
    }

    return object;
#endif
}

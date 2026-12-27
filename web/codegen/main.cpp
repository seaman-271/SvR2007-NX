// The code generator of the web installer: what `rexglue codegen` does for a project with one executable, without the runtime
// (it cannot start in a browser). The caller gives it the decoded image (web/lib/xex.js) and app/config/image_view.txt.
// Usage: codegen <renut_manifest.toml> <image.bin> <image_view.txt>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <vector>

#include <rex/codegen/analyze.h>
#include <rex/codegen/binary_view.h>
#include <rex/codegen/codegen_context.h>
#include <rex/codegen/codegen_writer.h>
#include <rex/codegen/manifest.h>
#include <rex/system/export_resolver.h>

// what the SDK's core has in files that need an operating system
namespace rex::filesystem { FILE* OpenFile(const std::filesystem::path& p, const std::string_view mode) { return std::fopen(p.c_str(), std::string(mode).c_str()); } }
namespace rex::syscount { void Census(unsigned, uint64_t) {} }
namespace rex::platform::env { std::optional<std::string> get(std::string_view name) { const char* v = std::getenv(std::string(name).c_str()); return v ? std::optional<std::string>(v) : std::nullopt; } }

using namespace rex::codegen;
using rex::runtime::Export;

static std::string Read(const char* path) {
  std::ifstream in(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), {}};
}

int main(int argc, char** argv) {
  if (argc != 4) return 2;
  auto manifest = ManifestConfig::Load(argv[1]);
  if (!manifest) { std::fprintf(stderr, "codegen: bad manifest\n"); return 1; }
  const std::string image = Read(argv[2]), description = Read(argv[3]);

  std::istringstream view(description);
  auto binary = BinaryView::fromImage(view, {reinterpret_cast<const uint8_t*>(image.data()), image.size()});

  // the imports' names: "E library@ordinal function? name"
  std::list<Export> exports;
  std::map<std::string, std::vector<Export*>> tables;
  std::istringstream lines(description);
  for (std::string line; std::getline(lines, line);) {
    if (line.rfind("E ", 0) != 0) continue;
    std::istringstream in(line.substr(2));
    std::string symbol, name;
    int function = 0;
    in >> symbol >> function >> name;
    const auto at = symbol.find('@');
    const auto ordinal = static_cast<uint16_t>(std::stoul(symbol.substr(at + 1)));
    auto& table = tables[symbol.substr(0, at)];
    if (table.size() <= ordinal) table.resize(ordinal + 1u);
    exports.emplace_back(ordinal, function ? Export::Type::kFunction : Export::Type::kVariable, name.c_str());
    table[ordinal] = &exports.back();
  }
  rex::runtime::ExportResolver resolver;
  for (auto& [library, table] : tables) resolver.RegisterTable(library, &table);

  auto ctx = CodegenContext::Create(std::move(binary), std::move(manifest->entrypoint.recompiler));
  ctx.setResolver(&resolver);
  ctx.setConfigDir(manifest->manifestDir);
  auto& state = ctx.analysisState();
  state.format = "xex";
  state.loadAddress = ctx.binary().baseAddress();
  state.entryPoint = ctx.binary().entryPoint();
  state.imageSize = ctx.binary().imageSize();
  ctx.setHasDllModules(false);
  if (ctx.Config().isDll.has_value()) ctx.setDllModule(*ctx.Config().isDll);

  if (auto result = Analyze(ctx); !result) {
    std::fprintf(stderr, "codegen: %s\n", result.error().message.c_str());
    return 1;
  }
  CodegenWriter writer(ctx, nullptr);
  if (!writer.write(false)) { std::fprintf(stderr, "codegen: writing failed\n"); return 1; }
  std::printf("codegen: %zu files\n", writer.writtenFiles().size());
  return 0;
}

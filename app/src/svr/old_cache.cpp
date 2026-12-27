// Version 1.0.0 let the game copy 2 GB of its own .pac files to <user data>/cache/cache0, the console's cache partition, while
// playing (the hitches of a long session). It no longer does (stfs_create_device_utility), and the copies are never read
// again: removed at the start, once. Only .pac files there are touched, and the folders left empty.
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <system_error>

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/logging.h>
#include <rex/string.h>

REXCVAR_DECLARE(bool, stfs_create_device_utility);

namespace {

struct Removed {
  uint32_t files = 0;
  uint64_t bytes = 0;
};

void RemoveCopies(const std::filesystem::path& dir, Removed& out, int depth) {
  std::error_code ec;
  for (const rex::filesystem::FileInfo& info : rex::filesystem::ListFiles(dir)) {
    const std::filesystem::path path = dir / info.name;
    if (info.type == rex::filesystem::FileInfo::Type::kDirectory) {
      if (depth < 4)
        RemoveCopies(path, out, depth + 1);
    } else if (rex::string::utf8_equal_case(rex::path_to_utf8(info.name.extension()), ".pac") &&
               std::filesystem::remove(path, ec)) {
      ++out.files;
      out.bytes += info.total_size;
    }
  }
  std::filesystem::remove(dir, ec);  // (only when it is empty)
}

}  // namespace

void SvrRemoveOldCache(const std::filesystem::path& user_data) {
  if (REXCVAR_GET(stfs_create_device_utility))
    return;
  const std::filesystem::path dir = user_data / "cache" / "cache0";
  std::error_code ec;
  if (!std::filesystem::is_directory(dir, ec))
    return;
  const auto start = std::chrono::steady_clock::now();
  Removed removed;
  RemoveCopies(dir, removed, 0);
  REXLOG_INFO("[svr] the old copies of the game's files removed from {}: {} files, {} MB, {} ms", rex::path_to_utf8(dir),
              removed.files, removed.bytes >> 20,
              std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
}

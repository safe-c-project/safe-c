// <filesystem> queries: paths and file_status in, owned values out, errors
// thrown or put in an std::error_code (#176).
#include <filesystem>
#include <system_error>

struct FileMeta {
  bool is_sym = false;
  bool newer = false;
  std::filesystem::path resolved;
};

FileMeta inspect_paths(const std::filesystem::path &a,
                       const std::filesystem::path &b) {
  std::error_code ec;
  const std::filesystem::file_status st = std::filesystem::status(a, ec);
  const std::filesystem::file_status lst = std::filesystem::symlink_status(a, ec);
  const auto ta = std::filesystem::last_write_time(a, ec);
  const auto tb = std::filesystem::last_write_time(b, ec);
  const bool sym_path = std::filesystem::is_symlink(a, ec);
  const bool sym_stat = std::filesystem::is_symlink(lst);
  const auto target = std::filesystem::read_symlink(a, ec);
  const auto canon = std::filesystem::canonical(a, ec);
  const auto wcanon = std::filesystem::weakly_canonical(a, ec);
  const auto rel = std::filesystem::relative(a, b, ec);
  (void)st;
  (void)target;
  (void)canon;
  (void)wcanon;
  return FileMeta{sym_path || sym_stat, ta > tb, rel};
}

// The throwing overloads.
FileMeta inspect_or_throw(const std::filesystem::path &a,
                          const std::filesystem::path &b) {
  const std::filesystem::file_status st = std::filesystem::status(a);
  const std::filesystem::file_status lst = std::filesystem::symlink_status(a);
  const bool newer =
      std::filesystem::last_write_time(a) > std::filesystem::last_write_time(b);
  const bool sym = std::filesystem::is_symlink(a);
  const auto target = std::filesystem::read_symlink(a);
  const auto canon = std::filesystem::canonical(a);
  const auto wcanon = std::filesystem::weakly_canonical(a);
  (void)st;
  (void)lst;
  (void)target;
  (void)canon;
  (void)wcanon;
  return FileMeta{sym, newer, std::filesystem::relative(a, b)};
}

int main() {
  const std::filesystem::path p("/tmp");
  return inspect_paths(p, p).resolved.empty() ? 1 : 0;
}

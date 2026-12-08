// <chrono> calendar values and integer duration_cast (issue #141).
// run:
#include <chrono>
std::chrono::sys_days calendar_roundtrip() {
    const std::chrono::year_month_day ymd = std::chrono::year{2026} / std::chrono::month{1} / std::chrono::day{15};
    if (!ymd.ok()) return std::chrono::sys_days{};
    const auto sd = std::chrono::sys_days{ymd};
    const std::chrono::year_month_day back{sd};
    return std::chrono::sys_days{back};
}
std::chrono::seconds truncate_ms_to_s(std::chrono::milliseconds ms) { return std::chrono::duration_cast<std::chrono::seconds>(ms); }

int main() {
  // duration_cast truncates toward zero: -1500ms is -1s.
  if (truncate_ms_to_s(std::chrono::milliseconds{-1500}).count() != -1)
    return 1;
  return calendar_roundtrip() == std::chrono::sys_days{std::chrono::days{20468}} ? 0 : 1;
}

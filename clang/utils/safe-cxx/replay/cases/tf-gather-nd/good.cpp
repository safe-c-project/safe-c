// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/security/advisories/GHSA-pxrw-j2fv-hx3h
// fix: check the position
#include <cstdio>
#include <span>
#include <vector>

std::vector<int> gather(const std::vector<int> &params, const std::vector<int> &starts, std::size_t slice) {
  std::vector<int> out;
  for (int start : starts) {
    if (start < 0 || static_cast<std::size_t>(start) * slice + slice > params.size()) continue;
    for (int v : std::span<const int>(params).subspan(static_cast<std::size_t>(start) * slice).first(slice)) out.push_back(v);
  }
  return out;
}

int main() {
  std::vector<int> params(12, 3), starts;
  starts.push_back(1);
  starts.push_back(4);
  std::printf("%zu\n", gather(params, starts, 3).size());
}

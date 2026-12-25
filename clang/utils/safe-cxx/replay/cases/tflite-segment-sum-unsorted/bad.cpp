// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/204945b19e44b57906c9344c0d00120eeeae178a
// cause: CVE-2020-15214: the size of the output comes from the last segment id, and an earlier id is larger
#include <cstdio>
#include <optional>
#include <vector>

std::size_t output_rows(const std::vector<int> &segment_ids) {
  return segment_ids.empty() ? 0 : static_cast<std::size_t>(segment_ids.back()) + 1;
}

bool sorted_from_zero(const std::vector<int> &segment_ids) {
  int previous = 0;
  for (int id : segment_ids) {
    if (id < previous) return false;
    previous = id;
  }
  return true;
}

std::optional<std::vector<float>> segment_sum(const std::vector<float> &data, const std::vector<int> &segment_ids) {
  if (segment_ids.size() != data.size()) return std::nullopt;
  for (int id : segment_ids)
    if (id < 0) return std::nullopt;
  std::vector<float> output(output_rows(segment_ids));
  for (std::size_t i = 0; i < data.size(); i++) output[static_cast<std::size_t>(segment_ids[i])] += data[i];
  return output;
}

int main() {
  std::vector<float> data(5, 2.0f);
  std::vector<int> sorted = {0, 0, 1, 1, 2};
  std::vector<int> crafted = {0, 1, 9, 1, 0};
  std::printf("%d %d\n", sorted_from_zero(sorted), sorted_from_zero(crafted));
  std::printf("%d\n", segment_sum(data, sorted).has_value());
  std::printf("%d\n", segment_sum(data, crafted).has_value());
}

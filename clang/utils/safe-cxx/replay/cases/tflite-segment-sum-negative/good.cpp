// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/204945b19e44b57906c9344c0d00120eeeae178a
// fix: CVE-2020-15212: require the ids to start at zero and grow by at most one
#include <cstdio>
#include <optional>
#include <vector>

struct Matrix {
  std::size_t cols = 0;
  std::vector<float> values;
};

std::optional<Matrix> segment_sum(const Matrix &data, const std::vector<int> &segment_ids) {
  if (segment_ids.empty()) return std::nullopt;
  int previous = 0;
  for (int id : segment_ids) {
    if (id < previous || id > previous + 1) return std::nullopt;
    previous = id;
  }
  if (segment_ids.front() != 0) return std::nullopt;
  Matrix output;
  output.cols = data.cols;
  output.values.resize(static_cast<std::size_t>(segment_ids.back() + 1) * data.cols);
  for (std::size_t row = 0; row < segment_ids.size(); row++)
    for (std::size_t col = 0; col < data.cols; col++) {
      const std::size_t out = static_cast<std::size_t>(segment_ids[row]) * data.cols + col;
      output.values[out] += data.values.at(row * data.cols + col);
    }
  return output;
}

int main() {
  Matrix data;
  data.cols = 2;
  data.values.resize(8, 1);
  std::printf("%d\n", segment_sum(data, std::vector<int>{0, 0, 1, 2}).has_value());
  std::printf("%d\n", segment_sum(data, std::vector<int>{-1, 0, 0, 1}).has_value());
}

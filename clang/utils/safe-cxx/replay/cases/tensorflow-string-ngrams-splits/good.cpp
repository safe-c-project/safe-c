// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/0462de5b544ed4731aa2fb23946ac22c01856b80
// fix: CVE-2020-15205: check every split value
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

std::vector<std::string> string_ngrams(const std::vector<std::string> &data, const std::vector<long> &splits, std::size_t width) {
  for (long s : splits)
    if (s < 0 || s > static_cast<long>(data.size())) throw std::runtime_error("Invalid split value");
  std::vector<std::string> ngrams;
  for (std::size_t i = 1; i < splits.size(); i++) {
    const std::size_t begin = static_cast<std::size_t>(splits[i - 1]);
    const std::size_t end = static_cast<std::size_t>(splits[i]);
    for (std::size_t at = begin; at + width <= end; at++) {
      std::string ngram;
      for (std::size_t w = 0; w < width; w++) {
        if (data[at + w].empty()) continue;
        ngram += data[at + w];
      }
      ngrams.push_back(ngram);
    }
  }
  return ngrams;
}

int main() {
  std::vector<std::string> data;
  for (char c = 'a'; c < 'g'; c++) data.push_back(std::string(2, c));
  try {
    std::printf("%zu\n", string_ngrams(data, std::vector<long>{0, 6}, 2).size());
    std::printf("%zu\n", string_ngrams(data, std::vector<long>{0, 8}, 2).size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}

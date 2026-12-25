// project: Envoy
// ref: https://github.com/envoyproxy/envoy/security/advisories/GHSA-7q3f-gwg7-j8g4
// fix: size the slice for the metric
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

class Flusher {
public:
  void write(const std::string &metric) {
    if (used_ + metric.size() > slice_.size()) {
      ++flushes_;
      slice_ = std::vector<char>(std::max(kSliceSize, metric.size()), '\0');
      used_ = 0;
    }
    for (std::size_t i = 0; i < metric.size(); ++i) slice_[used_ + i] = metric[i];
    used_ += metric.size();
  }
  int flushes() const { return flushes_; }

private:
  static constexpr std::size_t kSliceSize = 64;
  std::vector<char> slice_ = std::vector<char>(kSliceSize, '\0');
  std::size_t used_ = 0;
  int flushes_ = 0;
};

int main() {
  Flusher f;
  f.write(std::string("cluster.grpc.requests:1|c\n"));
  std::string path(200, 'p');
  f.write(path + ":1|c\n");
  std::printf("%d\n", f.flushes());
}

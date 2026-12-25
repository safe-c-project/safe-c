// project: OpenCV
// ref: https://github.com/opencv/opencv/commit/d1615ba11a93062b1429fce9f0f638d1572d3418
// cause: CVE-2019-19624: a small image has no pyramid level at the finest scale, and the flow is read from a level that was not made
#include <algorithm>
#include <cstdio>
#include <vector>

struct Level {
  int width = 0;
  std::vector<float> flow;
};

struct DisOpticalFlow {
  int finest_scale = 2;
  int patch_size = 8;

  std::vector<float> calc(int width) {
    int coarsest_scale = 0;
    while ((width >> (coarsest_scale + 1)) >= patch_size) coarsest_scale++;
    std::vector<Level> pyramid(static_cast<std::size_t>(coarsest_scale + 1));
    for (int i = coarsest_scale; i >= finest_scale; i--) {
      Level &level = pyramid[static_cast<std::size_t>(i)];
      level.width = width >> i;
      level.flow.resize(static_cast<std::size_t>(level.width), 0.5f);
    }
    std::vector<float> out;
    for (float v : pyramid[static_cast<std::size_t>(finest_scale)].flow) out.push_back(v * 2);
    return out;
  }
};

int main() {
  DisOpticalFlow flow;
  std::printf("%zu\n", flow.calc(256).size());
  DisOpticalFlow small;
  std::printf("%zu\n", small.calc(12).size());
}

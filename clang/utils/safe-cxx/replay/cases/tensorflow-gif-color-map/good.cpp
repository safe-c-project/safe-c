// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/e41cb124cd0b325821af85cdacd9d8a12e206418
// fix: CVE-2019-9635: report the missing map
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct ColorMap {
  std::vector<std::array<std::uint8_t, 3>> colors;
};
struct Frame {
  std::unique_ptr<const ColorMap> _Nullable color_map;
  std::vector<std::uint8_t> raster;
};
struct GifFile {
  std::unique_ptr<const ColorMap> _Nullable color_map;
  std::vector<Frame> frames;
};

std::vector<std::uint8_t> decode_frame(const GifFile &gif, std::size_t k, std::string &error) {
  std::vector<std::uint8_t> out;
  const Frame &frame = gif.frames.at(k);
  const std::unique_ptr<const ColorMap> _Nullable &map = frame.color_map ? frame.color_map : gif.color_map;
  if (!map) {
    error = std::string("missing color map for frame");
    return out;
  }
  for (std::uint8_t index : frame.raster) {
    if (index >= map->colors.size()) continue;
    for (std::uint8_t v : map->colors[index]) out.push_back(v);
  }
  return out;
}

int main() {
  GifFile gif;
  gif.frames.resize(1);
  gif.frames[0].raster.resize(16, 1);
  std::string error;
  std::printf("%zu\n", decode_frame(gif, 0, error).size());
  std::printf("%s\n", error.c_str());
}

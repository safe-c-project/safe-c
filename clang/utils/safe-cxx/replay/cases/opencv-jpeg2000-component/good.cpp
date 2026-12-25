// project: OpenCV
// ref: https://github.com/opencv/opencv/pull/10566/commits/435a3e337bd9d4e11af61cf8b8afca067bf1a8aa
// fix: CVE-2018-5268: check that every component matches the image
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

struct Component {
  std::size_t x_start = 0;
  std::size_t x_end = 0;
  std::vector<int> samples;
};

struct Jpeg2KDecoder {
  std::size_t width = 0;
  std::vector<Component> components;

  void read_component(std::vector<std::uint8_t> &row, std::size_t channel) const {
    const Component &c = components[channel];
    for (std::size_t x = c.x_start; x < c.x_end; x++)
      row[x * components.size() + channel] = static_cast<std::uint8_t>(c.samples[x - c.x_start]);
  }

  std::vector<std::uint8_t> read_row() const {
    for (const Component &c : components)
      if (c.x_start != 0 || c.x_end != width) throw std::runtime_error("component size is not supported");
    std::vector<std::uint8_t> row(width * components.size());
    for (std::size_t i = 0; i < components.size(); i++) read_component(row, i);
    return row;
  }
};

int main() {
  Jpeg2KDecoder decoder;
  decoder.width = 8;
  decoder.components.resize(2);
  for (Component &c : decoder.components) {
    c.x_end = 8;
    c.samples.resize(24, 5);
  }
  decoder.components[1].x_end = 20;
  try {
    std::printf("%zu\n", decoder.read_row().size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}

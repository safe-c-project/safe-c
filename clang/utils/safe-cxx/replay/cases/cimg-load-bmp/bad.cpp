// project: CImg
// ref: https://github.com/dtschump/CImg/commit/ac8003393569aba51048c9d67e1491559877b1d1
// cause: CVE-2019-13568: the pixel buffer is sized from the width and height, and the larger size field of the file is read into it
#include <cstdint>
#include <cstdio>
#include <vector>

struct BmpHeader {
  std::size_t buffer_size = 0;
  std::size_t width = 0;
  std::size_t height = 0;
};

std::size_t file_read(std::vector<std::uint8_t> &out, std::size_t count, const std::vector<std::uint8_t> &file) {
  std::size_t n = 0;
  for (; n < count && n < file.size(); n++) out[n] = file[n];
  return n;
}

std::vector<std::uint8_t> load_bmp(const BmpHeader &header, const std::vector<std::uint8_t> &file) {
  const std::size_t row_bytes = header.width * 3;
  const std::size_t align_bytes = (4 - row_bytes % 4) % 4;
  std::vector<std::uint8_t> buffer(header.height * (row_bytes + align_bytes));
  file_read(buffer, header.buffer_size, file);
  std::vector<std::uint8_t> blue;
  for (std::size_t y = 0; y < header.height; y++) {
    const std::size_t at = y * (row_bytes + align_bytes);
    if (at < buffer.size()) blue.push_back(buffer[at]);
  }
  return blue;
}

int main() {
  BmpHeader header;
  header.buffer_size = 900;
  header.width = 5;
  header.height = 4;
  std::vector<std::uint8_t> file(1000, 7);
  std::printf("%zu\n", load_bmp(header, file).size());
}

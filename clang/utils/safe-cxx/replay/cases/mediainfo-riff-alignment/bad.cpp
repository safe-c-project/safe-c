// project: MediaInfoLib
// ref: https://github.com/MediaArea/MediaInfoLib/pull/1111
// cause: CVE-2019-11372: an odd chunk at the end of the file is rounded up past the end, and the tag test reads there
#include <cstdint>
#include <cstdio>
#include <vector>

struct Riff {
  std::vector<std::uint8_t> file;
  std::size_t offset = 0;

  void next_chunk() {
    std::size_t complete = 8 + file[offset + 4];
    if (complete % 2) complete++; // always 2-byte aligned
    offset += complete;
  }

  bool synched_test() const {
    if (offset == file.size()) return true;
    // An ID3 or APE tag may follow the chunks.
    return file[offset] != 'I' && file[offset] != 'A';
  }
};

int main() {
  Riff riff;
  riff.file.resize(41, 0);
  riff.file[4] = 8;   // the first chunk has 16 bytes
  riff.file[20] = 17; // the last one has 25 bytes and ends the file
  int chunks = 0;
  while (riff.offset < riff.file.size()) {
    riff.next_chunk();
    chunks += riff.synched_test();
  }
  std::printf("%d\n", chunks);
}

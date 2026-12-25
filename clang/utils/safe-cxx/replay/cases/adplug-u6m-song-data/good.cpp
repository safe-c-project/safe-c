// project: AdPlug
// ref: https://github.com/adplug/adplug/commit/1a282a486a8e33fef3e15998bf6408d3515dc07e
// fix: CVE-2019-15151: free it in one place, modelled as a vector that owns it
#include <cstdint>
#include <cstdio>
#include <vector>

bool lzw_decompress(const std::vector<std::uint8_t> &source, std::uint8_t &first) {
  if (source.size() < 4 || source[0] != 0) return false;
  first = source[1];
  return true;
}

class U6mPlayer {
public:
  bool load(const std::vector<std::uint8_t> &file, std::size_t decompressed_size) {
    song_data = std::vector<std::uint8_t>(decompressed_size);
    if (song_data.empty() || !lzw_decompress(file, song_data[0])) return false;
    songs++;
    return true;
  }
  int count() const { return songs; }

private:
  int songs = 0;
  std::vector<std::uint8_t> song_data;
};

int main() {
  U6mPlayer player;
  std::vector<std::uint8_t> file(32, 1); // not an LZW stream
  std::printf("%d\n", player.load(file, 64));
  std::printf("%d\n", player.count());
}

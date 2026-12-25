// project: AdPlug
// ref: https://github.com/adplug/adplug/commit/1a282a486a8e33fef3e15998bf6408d3515dc07e
// cause: CVE-2019-15151: a failed load frees the song data and the destructor frees it again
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
  ~U6mPlayer() { delete[] song_data; }
  bool load(const std::vector<std::uint8_t> &file, std::size_t decompressed_size) {
    song_data = new std::uint8_t[decompressed_size];
    if (!lzw_decompress(file, song_data[0])) {
      delete[] song_data;
      return false;
    }
    songs++;
    return true;
  }
  int count() const { return songs; }

private:
  int songs = 0;
  std::uint8_t *song_data = nullptr;
};

int main() {
  U6mPlayer player;
  std::vector<std::uint8_t> file(32, 1); // not an LZW stream
  std::printf("%d\n", player.load(file, 64));
  std::printf("%d\n", player.count());
}

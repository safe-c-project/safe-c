// project: libtorrent
// ref: https://github.com/arvidn/libtorrent/commit/10f290ad4d2b63cd3f7abb6a424fbed2db6cb1bc
// cause: a const reference binds to a member of a struct returned by value through an accessor
#include <cstdio>
#include <string>

class InfoHashes {
public:
  InfoHashes(std::string v1, std::string v2) : v1_(std::move(v1)), v2_(std::move(v2)) {}
  const std::string &v1() const { return v1_; }
  const std::string &v2() const { return v2_; }

private:
  std::string v1_, v2_;
};

class TorrentHandle {
public:
  InfoHashes info_hashes() const {
    return InfoHashes(std::string("da39a3ee5e6b4b0d3255bfef95601890afd80709"),
                      std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934c"));
  }
};

std::string make_magnet_uri(const TorrentHandle &handle) {
  std::string ret("magnet:?xt=urn:btih:");
  const std::string &ih = handle.info_hashes().v1();
  ret += ih;
  return ret;
}

int main() {
  TorrentHandle h;
  std::printf("%s\n", make_magnet_uri(h).c_str());
}

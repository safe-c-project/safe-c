// project: TigerVNC
// ref: https://github.com/TigerVNC/tigervnc/pull/438
// fix: CVE-2017-7393: clear the pointer after the free, modelled as a vector that owns the data
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

class Connection {
public:
  void fence(const std::string &data) {
    fence_len = data.size();
    fence_data.assign(data.begin(), data.end());
  }
  std::size_t pending() const { return fence_len; }

private:
  std::size_t fence_len = 0;
  std::vector<char> fence_data;
};

int main() {
  Connection client;
  client.fence(std::string("0123456789abcdef"));
  std::printf("%zu\n", client.pending());
  // The client asks for a fence without data.
  client.fence(std::string());
  client.fence(std::string("again"));
  std::printf("%zu\n", client.pending());
}

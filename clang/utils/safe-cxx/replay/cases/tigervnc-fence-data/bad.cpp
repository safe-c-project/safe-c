// project: TigerVNC
// ref: https://github.com/TigerVNC/tigervnc/pull/438
// cause: CVE-2017-7393: an empty fence frees the old data and keeps the pointer, so the next fence frees it again
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

class Connection {
public:
  ~Connection() { delete[] fence_data; }
  void fence(const std::string &data) {
    fence_len = data.size();
    delete[] fence_data;
    if (fence_len > 0) {
      fence_data = new char[fence_len];
      std::copy(data.begin(), data.end(), fence_data);
    }
  }
  std::size_t pending() const { return fence_len; }

private:
  std::size_t fence_len = 0;
  char *fence_data = nullptr;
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

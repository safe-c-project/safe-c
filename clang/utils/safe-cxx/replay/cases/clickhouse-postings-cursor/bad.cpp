// project: ClickHouse
// ref: https://github.com/ClickHouse/ClickHouse/commit/adb56cb72ea475161b6c63d94ebef56cb6048420
// cause: a cursor kept by the reader holds a reference to posting info owned by a granule that goes out of scope
#include <cstdio>
#include <memory>
#include <optional>
#include <vector>

struct PostingsInfo {
  std::vector<int> offsets;
};
class Cursor {
public:
  explicit Cursor(const PostingsInfo &info) : info_(info) {}
  int total() const {
    int n = 0;
    for (int o : info_.offsets) n += o;
    return n;
  }

private:
  const PostingsInfo &info_;
};

int main() {
  std::vector<Cursor> cursors;
  for (int granule = 1; granule < 3; ++granule) {
    PostingsInfo info;
    for (int i = 0; i < 16; ++i) info.offsets.push_back(i * granule);
    cursors.push_back(Cursor(info));
  }
  int total = 0;
  for (const Cursor &c : cursors) total += c.total();
  std::printf("%d\n", total);
}

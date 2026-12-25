// project: OpenTTD
// ref: https://github.com/OpenTTD/OpenTTD/commit/cb12a59eed0370ca00eca909b65a34d1c578ebee
// cause: a helper object keeps a const reference to a projection passed as a temporary
#include <cstdio>
#include <functional>
#include <vector>

struct History {
  int production = 0;
  int transported = 0;
};

class Filler {
public:
  Filler(std::vector<int> &data, const std::function<int(const History &)> &proj) : data_(data), proj_(proj) {}
  void fill(const History &h) { data_.push_back(proj_(h)); }

private:
  std::vector<int> &data_;
  const std::function<int(const History &)> &proj_;
};

int main() {
  std::vector<int> produced;
  Filler filler(produced, [](const History &h) { return h.production; });
  filler.fill(History{10, 5});
  filler.fill(History{12, 7});
  std::printf("%d\n", produced[0] + produced[1]);
}

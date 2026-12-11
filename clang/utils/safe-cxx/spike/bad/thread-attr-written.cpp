// expect: [[clang::safe_cxx_thread]] in checked code
// A class may not claim to be Sync in checked code: the claim would be
// unchecked.
#include <thread>
#include <vector>
struct [[clang::safe_cxx_thread(sync)]] Shared {
  std::vector<int> v;
};
int main() {
  Shared s;
  std::jthread t([&s] { s.v.push_back(1); });
  s.v.push_back(2);
  return 0;
}

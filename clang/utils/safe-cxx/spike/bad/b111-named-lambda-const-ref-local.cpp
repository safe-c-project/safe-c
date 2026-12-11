// expect: 'f' points into 'vec', which a later call may move or free before 'f' is used
#include <string>
#include <vector>
int main() {
  std::vector<std::string> vec{"abc"};
  const std::string &s = vec[0];
  auto f = [&] { return (int)s.size(); };
  vec.clear();
  return f();
}

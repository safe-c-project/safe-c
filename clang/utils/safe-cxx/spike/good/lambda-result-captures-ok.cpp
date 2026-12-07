// A named lambda's result that borrows a capture is fine while the captured object is unchanged; a result by value is free.
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<int> v(4, 7);
  std::string s(40, 'x');
  auto f = [&]() -> int & { return v[0]; };
  auto g = [&] { return std::string_view(s); };
  auto h = [&] { return v.size(); };
  int &r = f();
  std::string_view sv = g();
  int t = r + sv[0];
  std::size_t n = h();
  v.push_back(1);
  return (t > 0 && n == 4) ? 0 : 1;
}

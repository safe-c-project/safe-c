// expect: a field holding a raw pointer, reference or view
#include <tuple>
#include <vector>
struct S {
  std::tuple<int &> t;
};
S mk(std::vector<int> &v) { return S{std::tie(v[0])}; }
int main() {
  std::vector<int> v{1};
  S s = mk(v);
  v.resize(1000);
  return std::get<0>(s.t);
}

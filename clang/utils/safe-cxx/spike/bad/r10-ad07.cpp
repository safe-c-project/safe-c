// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
#include <utility>
#include <vector>
#define CAT(a, b) a##b
#define LB CAT(cla, ng)::lifetimebound
struct [[gsl::Pointer]] V {
  std::vector<int> &v;
  explicit V(std::vector<int> &x [[LB]]) : v(x) {}
  void operator=(int) const {
    v.clear();
    v.shrink_to_fit();
  }
};
int main() {
  std::vector<int> v{1, 2, 3};
  V a(v);
  auto it = v.begin();
  a = 5;
  return *it;
}

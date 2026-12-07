// expect: a destructor in a view class
#include <vector>
#define CAT(a, b) a##b
#define LB CAT(cla, ng)::lifetimebound
struct [[gsl::Pointer]] V {
  std::vector<int> &v;
  explicit V(std::vector<int> &x [[LB]]) : v(x) {}
  ~V() {
    v.clear();
    v.shrink_to_fit();
  }
};
int main() {
  std::vector<int> v{1, 2, 3};
  auto it = v.begin();
  {
    V a(v);
    it = v.begin();
  }
  return *it;
}

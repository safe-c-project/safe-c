// *p on a const unique_ptr used only as a const object (#198).
#include <memory>
#include <vector>

struct Node {
  virtual ~Node() = default;
  int val() const { return 1; }
};

struct Derived : Node {
  int extra() const { return 2; }
};

int via_star(const std::unique_ptr<Node>& p) {
  return (*p).val();
}

const Node& bind_const_ref(const std::unique_ptr<Node>& p) {
  return *p;
}

int downcast_const_ref(const std::unique_ptr<Node>& p) {
  return dynamic_cast<const Derived&>(*p).extra();
}

const Node& from_const_vec(const std::vector<std::unique_ptr<Node>>& v) {
  return *v.at(0);
}
int main() { return 0; }

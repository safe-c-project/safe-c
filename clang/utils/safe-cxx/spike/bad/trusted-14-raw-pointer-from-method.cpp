// expect: a raw pointer, view, mutable or union field of an __unsafe class in a checked member
// A method of an __unsafe class may not hand checked code a raw pointer to
// another one.
#include <memory>
class __unsafe Node {
 public:
  int v_ = 9;
};
class __unsafe Owner {
 public:
  Owner() : n_(std::make_unique<Node>()) {}
  Node* Head() const { return n_.get(); }

 private:
  std::unique_ptr<Node> n_;
};
int Read(const Node& x) { return x.v_; }
int main() {
  auto o = std::make_unique<Owner>();
  Node* n = o->Head();
  o.reset();
  return Read(*n);
}

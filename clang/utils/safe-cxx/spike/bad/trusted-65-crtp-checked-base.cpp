// expect: a base of an __unsafe class that is not __unsafe
// A CRTP base must be __unsafe too.
template <class D> struct Counted {
  int count = 0;
};
class __unsafe Node : public Counted<Node> {};
int main() {
  Node n;
  return n.count;
}

// expect: a conversion operator to a reference, pointer or view
// Through a conversion operator one object can bind a parameter of another
// type: here a Log& that is part of the Holder.
#include <vector>
struct Log {
  std::vector<int> v;
};
struct Holder {
  Log log;
  operator Log&() { return log; }
};
void swap(Holder& h, Log& l) {
  for (int x : h.log.v)
    l.v.push_back(x);
}
Holder& same(Holder& h) { return h; }
int main() {
  Holder h{{{1, 2, 3}}};
  swap(h, same(h));
  return (int)h.log.v.size();
}

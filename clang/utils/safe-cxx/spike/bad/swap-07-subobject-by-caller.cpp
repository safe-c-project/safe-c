// expect: an argument that overlaps a mutable reference argument
// A swap of unrelated types is accepted, but a checked caller still may not
// hand it an object and a part of that object.
#include <vector>
struct Log { std::vector<int> v; };
struct Holder { Log log; std::vector<int> pub;
  void swap(std::vector<int>& r) { for (int x : pub) r.push_back(x); } };
void swap(Holder& h, Log& l) { for (int x : h.log.v) l.v.push_back(x); }
int main() { Holder h{{{1,2,3}}, {1,2,3}}; swap(h, h.log); h.swap(h.pub); return 0; }

// Ask 09: std::set::insert / emplace of a prvalue is accepted in straight-line
// code but refused inside a range-for body: "a temporary of a class that holds
// a borrow" (the discarded pair<iterator, bool>). Expected: f2 accepted too.
#include <set>
#include <vector>
struct RR {
  int lo = 0;
  int hi = 0;
};
struct Less {
  bool operator()(const RR &a, const RR &b) const { return a.hi < b.lo; }
};
void f1(std::set<RR, Less> &s) { s.insert(RR()); }
void f2(std::set<RR, Less> &s, const std::vector<RR> &v) {
  for (const RR &r : v)
    s.insert(RR{r.lo, r.hi});
}

// expect: 'e' points into 'log', which a later call may move or free before 'e' is used
// A copy runs the __unsafe class's own copy constructor, which may change what the source borrows (R2).
#include <cstdlib>
#include <string>
#include <vector>
class __unsafe Counter {
  std::vector<int>* log_;
 public:
  __unsafe explicit Counter(std::vector<int>& log) : log_(&log) {}
  __unsafe Counter(const Counter& o) : log_(o.log_) { log_->resize(log_->size() + 100); }  // log each copy
};
int main() {
  std::vector<int> log{1};
  Counter a(log);
  int& e = log[0];
  Counter b = a;
  return e;
}

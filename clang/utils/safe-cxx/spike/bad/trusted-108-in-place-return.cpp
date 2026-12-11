// expect: stack memory associated with local variable 'h' is returned
// Built in place from an __unsafe object, the element may keep the argument's address (R3).
#include <cstdlib>
#include <string>
#include <vector>
#include <optional>
class __unsafe Heap {
  int* p_;
 public:
  __unsafe Heap() : p_(new int[4]{1, 2, 3, 4}) {}
  __unsafe Heap(const Heap& o) : p_(new int[4]) { for (int i = 0; i < 4; i++) p_[i] = o.p_ ? o.p_[i] : 0; }
  __unsafe Heap(Heap&& o) noexcept : p_(o.p_) { o.p_ = nullptr; }
  __unsafe Heap& operator=(const Heap& o) { if (this != &o) { Heap t(o); std::swap(p_, t.p_); } return *this; }
  __unsafe Heap& operator=(Heap&& o) noexcept { if (this != &o) { delete[] p_; p_ = o.p_; o.p_ = nullptr; } return *this; }
  __unsafe ~Heap() { delete[] p_; }
  __unsafe const int& ref(std::size_t i) const { if (!p_ || i >= 4) std::abort(); return p_[i]; }
  __unsafe void reset() { delete[] p_; p_ = new int[4]{5, 6, 7, 8}; }
};
class __unsafe HRef {
  const Heap* h_;
 public:
  __unsafe explicit HRef(const Heap& h) : h_(&h) {}
  __unsafe int get() const { return h_->ref(0); }
};
std::optional<HRef> mk() { Heap h; return std::optional<HRef>(std::in_place, h); }
int main() { return mk()->get(); }

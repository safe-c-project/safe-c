// run:
// A trusted class's checked members use a std::unique_ptr or std::vector
// field of trusted objects as they would a local of that type: calls through
// it (const and not), assignment, moves in and out, growth, iteration and
// element access. The shapes come from LevelDB's IteratorWrapper (holds
// std::unique_ptr<Iterator>) and MergingIterator (a vector of wrappers).
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

class __unsafe Iter {
 public:
  virtual ~Iter() = default;
  virtual bool Valid() const = 0;
  virtual void Next() = 0;
  virtual std::string_view Key() const = 0;
};

class __unsafe Counter : public Iter {
 public:
  explicit Counter(int n) : n_(n) {}
  bool Valid() const override { return i_ < n_; }
  void Next() override { i_++; }
  std::string_view Key() const override { return "k"; }

 private:
  int n_ = 0;
  int i_ = 0;
};

// Ask 01: a trusted class holding another through std::unique_ptr.
// [[gsl::Owner]]: it stores no borrow (T14), so a vector of it is not raw.
class __unsafe [[gsl::Owner]] Wrapper {
 public:
  explicit Wrapper(int n) : it_(std::make_unique<Counter>(n)) {}
  bool Valid() const { return it_ && it_->Valid(); }
  void Next() { it_->Next(); }
  size_t KeySize() const { return it_->Key().size(); }
  void Set(int n) { it_ = std::make_unique<Counter>(n); }
  void Clear() { it_ = nullptr; }
  std::unique_ptr<Iter> _Nullable Release() { return std::move(it_); }

 private:
  std::unique_ptr<Iter> it_;
};

// Ask 02: a trusted class holding a std::vector of trusted objects.
class __unsafe Merger {
 public:
  void Add(int n) { children_.emplace_back(n); }
  int CountValid() const {
    int c = 0;
    for (const Wrapper& w : children_)
      if (w.Valid()) c++;
    return c;
  }
  void Step() {
    for (Wrapper& w : children_)
      if (w.Valid()) w.Next();
  }
  size_t FirstKeySize() const {
    return children_.empty() ? 0 : children_[0].KeySize();
  }
  void Drop() { children_.clear(); }

 private:
  std::vector<Wrapper> children_;
};

int main() {
  Merger m;
  m.Add(1);
  m.Add(2);
  if (m.CountValid() != 2 || m.FirstKeySize() != 1) return 1;
  m.Step();
  if (m.CountValid() != 1) return 2;
  m.Step();
  if (m.CountValid() != 0) return 3;
  m.Drop();
  Wrapper w(1);
  {
    // The result may borrow what w borrows (T9): drop it before w changes.
    std::unique_ptr<Iter> back = w.Release();
    if (w.Valid() || !back) return 4;
  }
  w.Set(1);
  if (!w.Valid()) return 5;
  w.Clear();
  return w.Valid() ? 6 : 0;
}

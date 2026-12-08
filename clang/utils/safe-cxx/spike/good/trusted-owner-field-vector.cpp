// A trusted class's checked member iterates its std::vector field of another
// trusted class (one without a destructor), as it could a local (T4). From
// LevelDB's MergingIterator, which holds a vector of IteratorWrapper.
#include <vector>

class __unsafe Child {
 public:
  bool Valid() const { return valid_; }

 private:
  bool valid_ = false;
};

class __unsafe Merger {
 public:
  int CountValid() const {
    int n = 0;
    for (const Child& c : children_) {
      if (c.Valid()) n++;
    }
    return n;
  }

 private:
  std::vector<Child> children_;
};

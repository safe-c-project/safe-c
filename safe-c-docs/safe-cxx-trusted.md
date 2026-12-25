# Safe C++ trusted code

`__unsafe` turns off checking for one function or class that you vouch for. Its callers are still checked.

| Write | Not checked | Still checked |
|---|---|---|
| `__unsafe` on a function | its body | its signature and every caller |
| `class __unsafe` (experimental) | what its fields may be: raw pointers, views, unions | every member not annotated `__unsafe`, and every use of the class |

Audit only the `__unsafe` functions and members, plus the destructor, copies and moves of a trusted class.

## A trusted function

```cpp
#include <cstring>
#include <string>

// Unchecked: memcmp reads a.size() bytes of both, and the sizes are equal.
__unsafe bool same_bytes(const std::string &a, const std::string &b) {
  return a.size() == b.size() && std::memcmp(a.data(), b.data(), a.size()) == 0;
}
```

Without `__unsafe`:

```text
error: 'memcmp' is not on the Safe C++ library list; the checker does not know what it keeps, changes or frees [SCX0028]
```

- Write `__unsafe` on the first declaration.
- If it returns a reference, pointer or view, say what that borrows with `[[clang::lifetimebound]]`.
- A view class's constructor can't be `__unsafe`. Call an `__unsafe` helper from its initializer list.

## A trusted class

```cpp
#include <cstddef>
#include <string>

class __unsafe Reader {
 public:
  __unsafe explicit Reader(const std::string &s) : p_(s.data()), n_(s.size()) {}
  __unsafe char at(std::size_t i) const { return i < n_ ? p_[i] : 0; }
  std::size_t size() const { return n_; }  // checked: n_ is a plain number

 private:
  const char *p_;
  std::size_t n_ = 0;
};
```

The checker can't see into `p_`, so it assumes a `Reader` borrows everything it was built from:

```cpp
char f(std::string &s) {
  Reader r(s);
  s.clear();
  return r.at(0);
}
```

```text
error: 'r' points into 's', which a later call may move or free before 'r' is used [SCX0004]
```

| Rule | Why |
|---|---|
| A checked member can't use a raw field (`p_`) | only an `__unsafe` member knows if it is valid |
| The object, and what a member returns, may borrow any argument | the checker can't see what was kept |
| A non-const call ends borrows into the object and into what it borrows | it may have freed or moved them |
| Two arguments of a call can overlap only if both are const references | one could change what the other reads |
| With a raw pointer field and a destructor, you must write, default or delete every copy and move | the default copy frees twice |
| Its bases must be trusted classes, and a checked class can't derive from it | a conversion would lose what it borrows |
| A checked class that holds one is a view: its constructor fixes what it borrows | otherwise the borrow would be hidden in a field |
| It can't be shared with or sent to another thread | nothing says it is safe to |

## What you promise

1. A result borrows only the object, what the object borrows, or the arguments.
2. A const member doesn't change anything its callers can see.
3. What the raw fields point to stays valid while it is borrowed.
4. A copy borrows what the original borrows, never the original itself.

A common mistake is a raw field that points into another field (`p_ = d_.data()`): any member that resizes `d_` breaks
promise 3. Store an index instead.

[Every rule in full](../safe-c-notes/trusted-classes.md), for reviewers.

// safe::ref_counted<Count> and safe::atomic_ref_counted<Count>: a holder of one
// share of a reference count that a library keeps inside its own objects
// (a Python object, a COM interface, an intrusive_ptr target).
//
// The copy, move, assignment and destructor are written once here, so a
// binding can't forget a retain or release twice. The binding supplies only
// Count, a struct that names the object type and has two static functions:
//
//   struct PyCount {
//     using object = PyObject;
//     static void retain(PyObject *o) noexcept { Py_IncRef(o); }
//     static void release(PyObject *o) noexcept { Py_DecRef(o); }
//   };
//   using PyRef = safe::ref_counted<PyCount>;
//
// Count is the trusted part: it is reviewed like an __unsafe body, and it
// belongs in the binding's own header.
//
// What checked code can do with a holder: copy, move, assign, return, keep in
// a container, and test whether it is empty. It gets no reference or pointer
// to the object: two holders may share one object, so a reference handed to
// checked code could be written through while another is read. The raw
// pointer is reached only through safe::ref_counted_access, from unchecked code.
//
// Threads: ref_counted stays on the thread that made it (Rust's Rc).
// atomic_ref_counted may move to another thread (Rust's Arc). Use it only for
// a Count whose retain and release may be called from any thread with no
// precondition, such as COM's AddRef and Release; choosing it is a promise
// about Count that the checker cannot check. An atomic counter is not enough:
// CPython's is atomic in the free-threaded build, but the calling thread must
// still be attached to the interpreter, so a Python binding uses ref_counted.
// The two thread rules are stated in safecxx-std.apinotes, the one place the
// checker reads them from.
#ifndef SAFE_CXX_STD_REF_COUNTED_HPP
#define SAFE_CXX_STD_REF_COUNTED_HPP

#include <safe/config.hpp>

#include <utility>

namespace safe {

struct ref_counted_access;

namespace detail {

// One implementation for both thread rules; Tag only makes them two types.
// The object type comes from Count and is not a template argument of the
// holder: a holder has a share of an object, it does not contain one, so what
// the object's fields point to is not something the holder borrows.
template <class Count, class Tag> class [[clang::trusted_interface]] ref_counted_base {
public:
  ref_counted_base() noexcept = default;
  ref_counted_base(const ref_counted_base &o) noexcept : p_(o.p_) {
    if (p_)
      Count::retain(p_);
  }
  ref_counted_base(ref_counted_base &&o) noexcept : p_(std::exchange(o.p_, nullptr)) {}
  // By value, so that assigning a holder to itself retains before it releases.
  ref_counted_base &operator=(ref_counted_base o) noexcept {
    std::swap(p_, o.p_);
    return *this;
  }
  ~ref_counted_base() {
    if (p_)
      Count::release(p_);
  }

  bool empty() const noexcept { return p_ == nullptr; }
  explicit operator bool() const noexcept { return p_ != nullptr; }
  // Whether two holders share one object.
  friend bool operator==(const ref_counted_base &a, const ref_counted_base &b) noexcept { return a.p_ == b.p_; }

private:
  friend struct ::safe::ref_counted_access;
  typename Count::object *p_ = nullptr;
};

} // namespace detail

template <class Count>
class [[clang::trusted_interface]] ref_counted final
    : public detail::ref_counted_base<Count, struct one_thread_tag> {
  using detail::ref_counted_base<Count, struct one_thread_tag>::ref_counted_base;
};

template <class Count>
class [[clang::trusted_interface]] atomic_ref_counted final
    : public detail::ref_counted_base<Count, struct any_thread_tag> {
  using detail::ref_counted_base<Count, struct any_thread_tag>::ref_counted_base;
};

// For the binding's own unchecked code: the only way to the raw pointer.
// Checked code may not call these (they take or return a raw pointer).
struct ref_counted_access {
  // Takes over a share the caller already holds (a "new reference").
  template <class H> static H adopt(decltype(H().p_) p) noexcept {
    H h;
    h.p_ = p;
    return h;
  }
  // The object, still owned by h.
  template <class H> static auto get(const H &h) noexcept { return h.p_; }
  // Gives the share to the caller and leaves h empty.
  template <class H> static auto release(H &h) noexcept { return std::exchange(h.p_, nullptr); }
};

} // namespace safe

#endif

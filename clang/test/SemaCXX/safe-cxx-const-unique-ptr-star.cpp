// *p on a const std::unique_ptr<T> is allowed where it is used only as a
// const T, the way p->f() is with f const: a const method, a field read,
// binding or casting to a const reference, a const reference argument.
// Anything that could change the object stays refused (#198).

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs/safe-cxx-smart-ptr -verify %s

#include <memory>

struct Node {
  int x = 0;
  virtual ~Node() = default;
  int val() const { return x; }
  void mutate() { x = 1; }
  const Node &as_const() const { return *this; }
};
struct Derived : Node {
  int extra() const { return 2; }
};

int read(const Node &n) { return n.x; }
void take(Node &n) { n.mutate(); }

int via_star(const std::unique_ptr<Node> &p) { return (*p).val(); }
const Node &bind_const_ref(const std::unique_ptr<Node> &p) { return *p; }
int downcast_const_ref(const std::unique_ptr<Node> &p) {
  return dynamic_cast<const Derived &>(*p).extra();
}
int local_const_ref(const std::unique_ptr<Node> &p) {
  const Node &r = *p;
  return r.val();
}
int field_read(const std::unique_ptr<Node> &p) { return (*p).x; }
int const_arg(const std::unique_ptr<Node> &p) { return read(*p); }
int via_arrow(const std::unique_ptr<Node> &p) { return p->val(); }
const Node &via_helper(const std::unique_ptr<Node> &p) { return p->as_const(); }
const Node &const_pointee(const std::unique_ptr<const Node> &p) { return *p; }

Node &mut_ref(const std::unique_ptr<Node> &p) {
  return *p; // expected-error {{reaching a non-const object through a const std::unique_ptr is not allowed in Safe C++}}
}
void mut_call(const std::unique_ptr<Node> &p) {
  (*p).mutate(); // expected-error {{reaching a non-const object through a const std::unique_ptr is not allowed in Safe C++}}
}
Node move_out(const std::unique_ptr<Node> &p) {
  return std::move(*p); // expected-error {{reaching a non-const object through a const std::unique_ptr is not allowed in Safe C++}}
}
void mut_arg(const std::unique_ptr<Node> &p) {
  take(*p); // expected-error {{reaching a non-const object through a const std::unique_ptr is not allowed in Safe C++}}
}
void mut_field(const std::unique_ptr<Node> &p) {
  (*p).x = 3; // expected-error {{reaching a non-const object through a const std::unique_ptr is not allowed in Safe C++}}
}
void mut_bind(const std::unique_ptr<Node> &p) {
  Node &r = *p; // expected-error {{reaching a non-const object through a const std::unique_ptr is not allowed in Safe C++}}
  r.mutate();
}
void mut_cast(const std::unique_ptr<Node> &p) {
  static_cast<Node &>(*p).mutate(); // expected-error {{reaching a non-const object through a const std::unique_ptr is not allowed in Safe C++}}
}
void mut_assign(const std::unique_ptr<Node> &p) {
  *p = Node{}; // expected-error {{reaching a non-const object through a const std::unique_ptr is not allowed in Safe C++}}
}

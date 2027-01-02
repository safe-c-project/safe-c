// <safe/ref_counted.hpp>: a holder of one share of a reference count that a
// library keeps in its own objects. Checked code copies, moves and stores a
// holder, and never reaches the raw pointer. ref_counted stays on its thread;
// atomic_ref_counted may move to another.
//
// REQUIRES: system-darwin
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang -std=c++20 -fsyntax-only -fsafe-cxx -ferror-limit=0 -isystem %S/../../../safe-cxx-std -isystem %t/sys -Xclang -verify -Xclang -verify-ignore-unexpected=note %t/use.cpp
// RUN: %clang -std=c++20 -fsyntax-only -fsafe-cxx -ferror-limit=0 -isystem %S/../../../safe-cxx-std -isystem %t/sys -Xclang -verify=good %t/good.cpp

//--- sys/lib.h
#pragma once
#include <safe/ref_counted.hpp>
struct Obj;
void obj_retain(Obj *);
void obj_release(Obj *);
// An object with pointer fields: a holder has a share of it and does not
// contain it, so these are not borrows of the holder.
struct Node { Node *next; int *data; };
void node_retain(Node *);
void node_release(Node *);
struct ObjCount {
  using object = Obj;
  static void retain(Obj *o) noexcept { obj_retain(o); }
  static void release(Obj *o) noexcept { obj_release(o); }
};
struct NodeCount {
  using object = Node;
  static void retain(Node *o) noexcept { node_retain(o); }
  static void release(Node *o) noexcept { node_release(o); }
};
using Ref = safe::ref_counted<ObjCount>;
using AtomicRef = safe::atomic_ref_counted<ObjCount>;
using NodeRef = safe::ref_counted<NodeCount>;
[[clang::trusted_interface]] inline Ref make() { return safe::ref_counted_access::adopt<Ref>(nullptr); }
// A holder keeps its object alive by its share, so one that a library
// function returns borrows none of the function's reference arguments. A
// library class the checker knows nothing about still may.
#include <string>
[[clang::trusted_interface]] Ref load(const std::string &path);
struct Unknown { int x = 0; ~Unknown(); };
[[clang::trusted_interface]] Unknown unknown(const std::string &path);

//--- good.cpp
// good-no-diagnostics
#include <lib.h>
#include <thread>
#include <utility>
#include <vector>
Ref copy(const Ref &r) { return r; }
Ref loaded() { Ref r = load("a temporary string"); return r; }
Ref outlives(Ref r) { { std::string s = "x"; r = load(s); } return r; }
Ref second(const std::vector<Ref> &v) { return v.size() > 1 ? v[1] : Ref(); }
void keep(std::vector<Ref> &v, Ref r) { v.push_back(std::move(r)); }
int locals() {
  Ref a = make();
  Ref b = a;
  Ref c = std::move(a);
  b = c;
  b = std::move(c);
  return b ? 1 : 0;
}
bool same(const Ref &a, const Ref &b) { return a == b; }
bool none(const Ref &a) { return a.empty(); }
NodeRef node_copy(const NodeRef &r) { return r; }
void node_keep(std::vector<NodeRef> &v, NodeRef r) { v.push_back(std::move(r)); }
void to_thread(AtomicRef r) { std::jthread t([r = std::move(r)] {}); }
void copy_to_thread(const AtomicRef &r) {
  AtomicRef s = r;
  std::jthread t([s = std::move(s)] {});
}
void many_to_thread(std::vector<AtomicRef> v) { std::jthread t([v = std::move(v)] {}); }

//--- use.cpp
#include <lib.h>
#include <thread>
#include <utility>
#include <vector>
// The raw pointer is out of reach of checked code, in both directions.
Obj *raw(const Ref &r) {
  return safe::ref_counted_access::get(r); // expected-error {{'get' is not on the Safe C++ library list}}
}
Obj *give_up(Ref &r) {
  return safe::ref_counted_access::release(r); // expected-error {{'release' is not on the Safe C++ library list}}
}
Ref forge(Obj *p) {
  return safe::ref_counted_access::adopt<Ref>(p); // expected-error {{'adopt' is not on the Safe C++ library list}}
}
// A plain holder stays on its thread, by itself or in a container.
void to_thread(Ref r) {
  std::jthread t([r = std::move(r)] {}); // expected-error {{is handed to a thread that does not own it}}
}
void many_to_thread(std::vector<Ref> v) {
  std::jthread t([v = std::move(v)] {}); // expected-error {{is handed to a thread that does not own it}}
}
// Assigning a holder to itself is two views of one object.
void self(Ref &r) {
  r = r; // expected-error {{overlaps another argument}}
}
void unknown_class() {
  Unknown u = unknown("a temporary string"); // expected-error {{temporary object does not live long enough}} expected-error {{this variable's destructor may read a borrow}}
}

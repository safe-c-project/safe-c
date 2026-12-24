// REQUIRES: system-darwin
// RUN: %clang -std=c++23 -fsyntax-only -fsafe-cxx -fsafe-c-bounds=runtime -Xclang -verify %s
// expected-no-diagnostics

// Members that only return a number or a yes or no: size, empty, count, capacity and the hash table's buckets.

#include <deque>

#include <list>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <span>
#include <stack>
#include <string>
#include <string_view>
#include <array>
#include <bitset>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
template <class C> unsigned long n(const C &c) { return c.size() + (c.empty() ? 1 : 0); }
template <class C> unsigned long h(const C &c) { return n(c) + c.max_size() + c.bucket_count() + c.max_bucket_count() + c.bucket_size(0) + (c.load_factor() > 1) + (c.max_load_factor() > 1) + c.count(1) + c.contains(1); }
int main() {
  std::deque<int> d; std::list<int> l; std::map<int, int> m; std::multimap<int, int> mm; std::set<int> s; std::multiset<int> ms;
  std::queue<int> q; std::priority_queue<int> pq; std::stack<int> st; std::string str; std::string_view sv = "a"; std::array<int, 2> a{}; std::bitset<8> b;
  std::unordered_map<int, int> um{{1, 2}}; std::unordered_set<int> us{1};
  std::vector<int> v; std::vector<bool> vb; std::optional<int> o = 1; std::shared_ptr<const int> sp = std::make_shared<const int>(1); std::wstring w;
  unsigned long t = n(d) + n(l) + n(m) + n(mm) + n(s) + n(ms) + n(q) + n(pq) + n(st) + n(str) + n(sv) + n(a) + n(v) + n(vb) + n(w);
  t += h(um) + h(us) + b.size() + b.count() + b.any() + b.all() + b.none() + b.test(1) + v.capacity() + vb.capacity() + str.capacity() + str.length() + sv.length() + sv.max_size();
  std::span<int> p(v); std::variant<int, long> x = 1;
  t += p.size_bytes() + x.index() + x.valueless_by_exception() + um.bucket(1) + o.has_value() + sp.use_count();
  return t == 0;
}

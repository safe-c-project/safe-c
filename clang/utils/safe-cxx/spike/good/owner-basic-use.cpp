// A trusted container of our own (include/ownvec.h, a system header with only
// [[gsl::Owner]]) used the ordinary way: indexing, range-for, two element
// references at once, copies, moves, swap and its free functions.
#include <ownvec.h>
#include <string>
#include <utility>

static int sum(const ownvec<int> &v) {
  int s = 0;
  for (int x : v)
    s += x;
  return s;
}

static void bump(ownvec<int> &v) {
  for (int &x : v)
    x += 1;
}

static void shout(ownvec<std::string> &names) {
  for (std::string &s : names)
    s += "!";
}

static void grow_rows(ownvec<ownvec<int>> &grid) {
  for (ownvec<int> &row : grid)
    row.push_back(0);
}

static int two(ownvec<int> &v) {
  int &a = v[0];
  int &b = v[1];
  a += b;
  return a;
}

int main() {
  ownvec<int> v;
  v.push_back(3);
  v.push_back(1);
  bump(v);
  int s = sum(v) + two(v) + ownvec_first(v);
  for (unsigned i = 0; i < v.size(); ++i)
    s += v[i];
  ownvec<int> w = v;
  w = v;
  ownvec<int> m = std::move(w);
  m.swap(v);
  std::swap(m, v);
  s += int(v.index_of(4));
  ownvec<std::string> names;
  names.push_back("ada");
  shout(names);
  ownvec<ownvec<int>> grid;
  grid.emplace_back().push_back(1);
  grow_rows(grid);
  for (const ownvec<int> &row : grid)
    s += sum(row);
  return s + int(names[0].size());
}

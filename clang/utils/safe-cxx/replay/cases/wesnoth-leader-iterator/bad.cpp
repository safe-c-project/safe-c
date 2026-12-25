// project: Battle for Wesnoth
// ref: https://github.com/wesnoth/wesnoth/commit/c3b627c6f305c45930c8a972b8557f070e685913
// cause: a reference to the leader is kept while an AI move extracts and re-adds units
#include <cstdio>
#include <map>
#include <string>

struct Unit {
  std::string type;
  int moves = 0;
};
class UnitMap {
public:
  void place(int loc, Unit u) { units_.insert_or_assign(loc, std::move(u)); }
  Unit &at(int loc) { return units_.at(loc); }
  void move(int from, int to) {
    Unit u = units_.at(from);
    units_.erase(from);
    units_.insert_or_assign(to, u);
  }

private:
  std::map<int, Unit> units_;
};

int main() {
  UnitMap units;
  units.place(5, Unit{std::string("Lieutenant, leader of the northern side"), 6});
  Unit &leader = units.at(5);
  units.move(5, 9);
  leader.moves -= 1;
  std::printf("%d\n", leader.moves);
}

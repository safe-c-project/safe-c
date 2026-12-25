// project: Cataclysm: DDA
// ref: https://github.com/CleverRaven/Cataclysm-DDA/commit/956d872064ee216d50ad914ae96dba544957c273
// fix: cancel as the last step
#include <cstdio>
#include <map>
#include <string>
#include <vector>

struct Character;
struct PickupActivity {
  std::vector<int> quantities;
  int moves = 0;
  int finish(Character &who) const;
};
struct Character {
  std::map<int, PickupActivity> activities;
  int moves = 0;
  void cancel_activity(int id) { activities.erase(id); }
};

int PickupActivity::finish(Character &who) const {
  who.moves -= moves;
  return moves;
}

int do_turn(Character &who) {
  PickupActivity current = who.activities.at(1);
  int spent = current.finish(who);
  who.cancel_activity(1);
  return spent;
}

int main() {
  Character c;
  PickupActivity a;
  a.quantities.push_back(3);
  a.moves = 100;
  c.activities.insert_or_assign(1, a);
  int spent = do_turn(c);
  std::printf("%d %d\n", spent, c.moves);
}

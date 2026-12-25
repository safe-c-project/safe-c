// project: Godot
// ref: https://github.com/godotengine/godot/commit/577f90feba0a0f88ba0478bac9b10a3724795d4e
// cause: list elements are erased inside a range-for loop over the list
#include <cstdio>
#include <list>
#include <string>

struct Item {
  std::string name;
  bool movable = true;
};

void keep_movable(std::list<Item> &selection) {
  for (const Item &item : selection)
    if (!item.movable) std::erase_if(selection, [&item](const Item &other) { return other.name == item.name; });
}

int main() {
  std::list<Item> selection;
  selection.push_back(Item{std::string("a canvas item with a long name"), true});
  selection.push_back(Item{std::string("a locked canvas item with a long name"), false});
  selection.push_back(Item{std::string("another canvas item with a long name"), true});
  keep_movable(selection);
  std::printf("%zu\n", selection.size());
}

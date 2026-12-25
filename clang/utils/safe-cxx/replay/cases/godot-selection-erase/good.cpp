// project: Godot
// ref: https://github.com/godotengine/godot/commit/577f90feba0a0f88ba0478bac9b10a3724795d4e
// fix: step to the next element before erasing
#include <cstdio>
#include <list>
#include <string>

struct Item {
  std::string name;
  bool movable = true;
};

void keep_movable(std::list<Item> &selection) {
  std::erase_if(selection, [](const Item &item) { return !item.movable; });
}

int main() {
  std::list<Item> selection;
  selection.push_back(Item{std::string("a canvas item with a long name"), true});
  selection.push_back(Item{std::string("a locked canvas item with a long name"), false});
  selection.push_back(Item{std::string("another canvas item with a long name"), true});
  keep_movable(selection);
  std::printf("%zu\n", selection.size());
}

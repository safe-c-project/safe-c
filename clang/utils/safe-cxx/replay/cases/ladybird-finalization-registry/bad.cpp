// project: Ladybird
// ref: https://github.com/LadybirdBrowser/ladybird/commit/209579c96473c75bd5eba9701fcadb841a045964
// cause: a cleanup callback unregisters the next record while the loop holds an iterator to it
#include <cstdio>
#include <functional>
#include <list>
#include <string>
#include <vector>

struct Registry;
struct Record {
  int token = 0;
  bool dead = false;
  std::string held;
};
struct Registry {
  std::list<Record> records;
  std::function<void(Registry &, int)> callback;

  void unregister(int token) {
    std::erase_if(records, [token](const Record &r) { return r.token == token; });
  }
  void cleanup() {
    for (const Record &r : records)
      if (r.dead) callback(*this, r.token);
  }
};

int main() {
  Registry reg;
  reg.records.push_back(Record{1, true, std::string("held value for the first record")});
  reg.records.push_back(Record{2, true, std::string("held value for the second record")});
  reg.callback = [](Registry &r, int token) { r.unregister(token); };
  reg.cleanup();
  std::printf("%zu\n", reg.records.size());
}

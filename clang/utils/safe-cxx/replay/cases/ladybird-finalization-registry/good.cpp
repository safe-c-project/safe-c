// project: Ladybird
// ref: https://github.com/LadybirdBrowser/ladybird/commit/209579c96473c75bd5eba9701fcadb841a045964
// fix: collect the dead records first, then call back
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
    std::vector<int> dead;
    for (const Record &r : records)
      if (r.dead) dead.push_back(r.token);
    std::function<void(Registry &, int)> call = callback;
    for (int token : dead) call(*this, token);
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

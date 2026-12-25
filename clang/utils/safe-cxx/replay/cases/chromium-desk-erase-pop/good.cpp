// project: Chromium
// ref: https://github.com/chromium/chromium/commit/5f38fc6a53026a177baaea5ee5e1765dc62a4eff
// fix: use the iterator erase returns
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

struct Entry {
  std::string uuid;
  bool deleted_on_disk = false;
};

std::vector<std::string> remove_deleted(std::vector<Entry> &entries) {
  std::vector<std::string> removed;
  auto it = entries.begin();
  while (it != entries.end()) {
    if (it->deleted_on_disk) {
      removed.push_back(it->uuid);
      it = entries.erase(it);
    } else {
      ++it;
    }
  }
  return removed;
}

int main() {
  std::vector<Entry> entries;
  entries.push_back(Entry{std::string("8f2c-desk-template-first-entry"), false});
  entries.push_back(Entry{std::string("91aa-desk-template-second-entry"), true});
  std::vector<std::string> removed = remove_deleted(entries);
  std::printf("%zu %s\n", entries.size(), removed[0].c_str());
}

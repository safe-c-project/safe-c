// project: Dolphin
// ref: https://github.com/dolphin-emu/dolphin/commit/37dd6c287eac591b4d97cbfd90d16c2093b68020
// cause: uninstalling repopulates the table, and the selected item is read afterwards
#include <cstdio>
#include <deque>
#include <string>

struct Row {
  std::string path;
  bool installed = false;
};
class Table {
public:
  void add(Row r) { rows_.push_back(std::move(r)); }
  const Row &selected() const { return rows_.back(); }
  void uninstall() {
    std::deque<Row> fresh;
    for (const Row &r : rows_) fresh.push_back(Row{r.path, false});
    rows_.clear();
    rows_.shrink_to_fit();
    rows_ = std::move(fresh);
  }

private:
  std::deque<Row> rows_;
};

int main() {
  Table t;
  t.add(Row{std::string("/home/user/.dolphin/ResourcePacks/first-pack.zip"), true});
  t.add(Row{std::string("/home/user/.dolphin/ResourcePacks/second-pack.zip"), true});
  const Row &item = t.selected();
  t.uninstall();
  std::printf("delete %s\n", item.path.c_str());
}

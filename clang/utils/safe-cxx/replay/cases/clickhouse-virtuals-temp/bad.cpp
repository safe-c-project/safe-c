// project: ClickHouse
// ref: https://github.com/ClickHouse/ClickHouse/commit/471495f90a00efc8d0915bfd74a38382f60b92d2
// cause: a const reference binds to a field reached through a temporary shared_ptr that held the last reference
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct Metadata {
  std::vector<std::string> virtuals;
};

class Storage {
public:
  std::shared_ptr<const Metadata> in_memory_metadata(bool with_parts) const {
    Metadata m;
    m.virtuals.push_back(std::string("_part_index_virtual_column_name"));
    if (with_parts) m.virtuals.push_back(std::string("_partition_id_virtual_column_name"));
    return std::make_shared<const Metadata>(m);
  }
};

std::string sorting_key(const std::vector<std::string> &columns) {
  std::string key;
  for (const std::string &c : columns) key += c + ",";
  return key;
}

int main() {
  Storage storage;
  const auto &virtuals = storage.in_memory_metadata(true)->virtuals;
  std::printf("%s\n", sorting_key(virtuals).c_str());
}

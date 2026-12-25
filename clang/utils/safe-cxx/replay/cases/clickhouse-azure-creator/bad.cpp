// project: ClickHouse
// ref: https://github.com/ClickHouse/ClickHouse/commit/65f0f109ab434c2bdd27f3c38aec4424aaab40c6
// cause: a stored callback captures the factory function's locals by reference and runs after it returned
#include <cstdio>
#include <functional>
#include <string>
#include <utility>

struct CreateParams {
  std::string endpoint;
  int retries = 0;
};
class Backup {
public:
  explicit Backup(std::function<std::string(int)> reader_creator) : reader_creator_(std::move(reader_creator)) {}
  std::string restore(int part) const { return reader_creator_(part); }

private:
  std::function<std::string(int)> reader_creator_;
};

Backup create_backup(CreateParams params) {
  auto creator = [&](int part) {
    return params.endpoint + "/part-" + std::to_string(part);
  };
  return Backup(creator);
}

int main() {
  Backup b = create_backup(CreateParams{std::string("https://account.blob.core.example.net/container"), 3});
  std::printf("%s\n", b.restore(7).c_str());
}

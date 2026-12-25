// project: Node.js
// ref: https://github.com/nodejs/node/commit/fd41198dff0f902c9fe66c481034eb5a02efb288
// cause: a user function called during exec drops the last reference to the database
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <string>

struct Heap;
struct Database {
  std::string location;
  std::function<int(Heap &)> user_function;
};
struct Heap {
  std::map<int, std::shared_ptr<const Database>> objects;
};

std::size_t exec(const Database &db, Heap &heap) {
  int rows = db.user_function(heap);
  return db.location.size() + static_cast<std::size_t>(rows);
}

int main() {
  Heap heap;
  heap.objects.insert_or_assign(1, std::make_shared<const Database>(Database{
                                       std::string("/var/lib/app/data/a-long-database-name.sqlite"), [](Heap &h) {
                                         h.objects.clear();
                                         return 3;
                                       }}));
  std::size_t n = exec(*heap.objects.at(1), heap);
  std::printf("%zu\n", n);
}

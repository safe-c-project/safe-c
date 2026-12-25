// project: SerenityOS
// ref: https://github.com/SerenityOS/serenity/commit/5f927904899b5ef6391d702979ef1e6048cecdf0
// fix: clamp the count to the line
#include <algorithm>
#include <cstdio>
#include <vector>

void insert_characters(std::vector<int> &line, unsigned cursor, unsigned count) {
  unsigned length = static_cast<unsigned>(line.size());
  count = std::min(count, length - cursor);
  for (unsigned i = length - count; i > cursor; --i) line[i - 1 + count] = line[i - 1];
  for (unsigned i = 0; i < count; ++i) line[cursor + i] = ' ';
}

int main() {
  std::vector<int> line(80, 'x');
  insert_characters(line, 10, 5);
  insert_characters(line, 10, 500);
  std::printf("%d\n", line[10]);
}

// project: DuckDB
// ref: https://github.com/duckdb/duckdb/commit/9d9dcbb11934f02d4b09963bd236b904b30ae612
// fix: take the buffer again for each row
#include <cstdio>
#include <memory>
#include <vector>

struct Buffer {
  std::vector<int> selection = std::vector<int>(1, 0);
};
struct RowView {
  std::unique_ptr<Buffer> buffer = std::make_unique<Buffer>();
  void flatten() { buffer = std::make_unique<Buffer>(); }
};

int evaluate(RowView &view, int row) {
  if (row == 1) view.flatten();
  return view.buffer->selection[0];
}

int main() {
  RowView view;
  int total = 0;
  for (int row = 0; row < 4; ++row) {
    Buffer &slice = *view.buffer;
    slice.selection[0] = row;
    total += evaluate(view, row);
  }
  std::printf("%d\n", total);
}

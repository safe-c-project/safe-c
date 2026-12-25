// project: DuckDB
// ref: https://github.com/duckdb/duckdb/commit/9d9dcbb11934f02d4b09963bd236b904b30ae612
// cause: evaluating a condition replaces the row view's buffer while the cursor still writes through the old one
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
  Buffer &slice = *view.buffer;
  for (int row = 0; row < 4; ++row) {
    slice.selection[0] = row;
    total += evaluate(view, row);
  }
  std::printf("%d\n", total);
}

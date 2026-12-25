// project: Bro (Zeek)
// ref: https://github.com/bro/bro/commit/6c0f101a62489b1c5927b4ed63b0e1d37db40282
// fix: CVE-2017-1000458: leave the offset alone when it is zero
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

class ContentLine {
public:
  ContentLine() : buffer(64) {}

  void deliver(const std::string &data) {
    for (char c : data) {
      if (c == '\n') {
        if (last_char == '\r') {
          if (offset == 0) {
            last_char = c;
            continue;
          }
          --offset; // remove the carriage return
        }
        emit();
      } else {
        if (offset == buffer.size()) buffer.resize(offset * 2);
        buffer[offset++] = c;
      }
      last_char = c;
    }
  }
  void skip_line() { offset = 0; }
  int lines = 0;

private:
  void emit() {
    buffer[offset] = '\0';
    lines++;
    offset = 0;
  }
  std::vector<char> buffer;
  std::size_t offset = 0;
  char last_char = '\0';
};

int main() {
  ContentLine analyzer;
  analyzer.deliver(std::string("GET /\r"));
  analyzer.skip_line(); // the line was already delivered at the carriage return
  analyzer.deliver(std::string("\nHost: a\r\n"));
  std::printf("%d\n", analyzer.lines);
}

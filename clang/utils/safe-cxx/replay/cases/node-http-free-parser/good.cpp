// project: Node.js
// ref: https://github.com/nodejs/node/commit/a06e789625ecb46e3d6ef3e265ee15b37527c44a
// fix: note the request and free after execute returns
#include <cstdio>
#include <optional>
#include <string>

struct Connection;
struct Parser {
  std::string pending;
  int execute(Connection &c) const;
};
struct Connection {
  std::optional<Parser> parser;
  int messages = 0;
  bool close_requested = false;
  void on_message() {
    ++messages;
    close_requested = true;
  }
};
int Parser::execute(Connection &c) const {
  for (char ch : pending)
    if (ch == '\n') c.on_message();
  return static_cast<int>(pending.size());
}

int run(Connection &c) {
  if (!c.parser) return 0;
  Parser running = *c.parser;
  int n = running.execute(c);
  if (c.close_requested) c.parser.reset();
  return n;
}

int main() {
  Connection c;
  c.parser = Parser{std::string("GET /first HTTP/1.1\nGET /second HTTP/1.1\n")};
  int bytes = run(c);
  std::printf("%d %d\n", bytes, c.messages);
}

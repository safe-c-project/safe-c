// project: Node.js
// ref: https://github.com/nodejs/node/commit/a06e789625ecb46e3d6ef3e265ee15b37527c44a
// cause: a close handler frees the parser while its execute method is still running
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
    parser.reset();
  }
};
int Parser::execute(Connection &c) const {
  for (char ch : pending)
    if (ch == '\n') c.on_message();
  return static_cast<int>(pending.size());
}

int run(Connection &c) {
  if (!c.parser) return 0;
  return c.parser->execute(c);
}

int main() {
  Connection c;
  c.parser = Parser{std::string("GET /first HTTP/1.1\nGET /second HTTP/1.1\n")};
  int bytes = run(c);
  std::printf("%d %d\n", bytes, c.messages);
}

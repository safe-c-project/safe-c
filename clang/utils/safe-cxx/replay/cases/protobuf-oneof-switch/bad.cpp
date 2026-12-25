// project: Protocol Buffers
// ref: https://github.com/protocolbuffers/protobuf/commit/160c306671fab404844a10ed55545978f987acf0
// cause: merging switches the active member of a oneof while a wrapper still refers to the old member
#include <cstdio>
#include <string>
#include <variant>
#include <vector>

struct SubMessage {
  std::vector<std::string> names;
};
struct Message {
  std::variant<SubMessage, int> kind;
};

void merge_from(Message &m, int wire_value) { m.kind = wire_value; }

int main() {
  Message m;
  SubMessage sub;
  sub.names.push_back(std::string("a name inside the submessage of the oneof"));
  m.kind = sub;
  const std::string &wrapper = std::get<SubMessage>(m.kind).names[0];
  merge_from(m, 42);
  std::printf("%s %d\n", wrapper.c_str(), std::get<int>(m.kind));
}

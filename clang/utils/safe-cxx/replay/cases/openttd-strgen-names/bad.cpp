// project: OpenTTD
// ref: https://github.com/OpenTTD/OpenTTD/commit/d96f359b3cc8036553294d42c18055e0c4c620f3
// cause: a lookup table keyed by string_view points into strings that a later definition replaces
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

struct LangString {
  std::string name;
  int index = 0;
};
struct StringData {
  std::vector<LangString> strings;
};

int main() {
  StringData data;
  std::vector<std::string_view> names;
  data.strings.push_back(LangString{std::string("STR_NETWORK_SERVER_MESSAGE_GAME_PAUSED"), 0});
  names.push_back(data.strings[0].name);
  data.strings[0] = LangString{std::string("STR_NETWORK_SERVER_MESSAGE_GAME_STILL_PAUSED"), 0};
  int found = 0;
  for (std::string_view n : names)
    if (n == "STR_NETWORK_SERVER_MESSAGE_GAME_PAUSED") ++found;
  std::printf("%d\n", found);
}

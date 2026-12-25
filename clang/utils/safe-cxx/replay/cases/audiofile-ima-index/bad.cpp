// project: Audio File Library
// ref: https://github.com/antlarr/audiofile/commit/25eb00ce913452c2e614548d7df93070bf0d066f
// cause: CVE-2017-6829: the step index of a block header is used without a limit and indexes past the 89 step table
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

struct AdpcmState {
  int previous = 0;
  int index = 0;
};

std::vector<int> make_step_table() {
  std::vector<int> table;
  int step = 7;
  for (int i = 0; i < 89; i++) {
    table.push_back(step);
    step += step / 10 + 1;
  }
  return table;
}

int decode_sample(AdpcmState &state, const std::vector<int> &steps, int code) {
  int step = steps[static_cast<std::size_t>(state.index)];
  int diff = (step * (code & 7)) / 4 + step / 8;
  state.previous += (code & 8) ? -diff : diff;
  state.index = std::clamp(state.index + ((code & 7) > 3 ? 2 : -1), 0, 88);
  return state.previous;
}

int decode_block(const std::vector<std::uint8_t> &encoded) {
  const std::vector<int> steps = make_step_table();
  AdpcmState state;
  state.previous = encoded.at(0) | encoded.at(1) << 8;
  state.index = encoded.at(2);
  int last = 0;
  for (std::size_t i = 4; i < encoded.size(); i++) last = decode_sample(state, steps, encoded[i] & 15);
  return last;
}

int main() {
  std::vector<std::uint8_t> block = {0, 1, 90, 0, 3, 9, 4};
  std::printf("%d\n", decode_block(block));
}

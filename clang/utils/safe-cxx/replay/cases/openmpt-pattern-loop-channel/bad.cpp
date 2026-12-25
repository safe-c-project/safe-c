// project: OpenMPT
// ref: https://github.com/OpenMPT/openmpt/commit/7ebf02af2e90f03e0dbd0e18b8b3164f372fb97c
// cause: CVE-2018-10017: the loop counts channels but the channel it reads was advanced to the end by the loop before
#include <cstdio>
#include <vector>

struct Channel {
  int command = 0;
  int param = 0;
  double loop_start = 0;
};

struct PlayState {
  std::vector<Channel> channels;
  double elapsed = 0;
};

double song_length(PlayState &state) {
  std::size_t current = 0;
  for (std::size_t n = 0; n < state.channels.size(); n++, current++)
    if (state.channels[current].command == 1) state.elapsed += state.channels[current].param;
  // At the end of a pattern loop the start moves to the next row.
  for (std::size_t n = 0; n < state.channels.size(); n++) {
    if (state.channels[current].command == 19 && state.channels[current].param >= 0xb1)
      state.channels[n].loop_start = state.elapsed;
  }
  return state.elapsed;
}

int main() {
  PlayState state;
  state.channels.resize(4);
  state.channels[0].command = 1;
  state.channels[0].param = 6;
  state.channels[2].command = 19;
  state.channels[2].param = 0xb2;
  state.channels.shrink_to_fit();
  std::printf("%.1f\n", song_length(state));
}

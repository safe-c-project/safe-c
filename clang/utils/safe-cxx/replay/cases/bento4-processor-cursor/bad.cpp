// project: Bento4
// ref: https://github.com/axiomatic-systems/Bento4/commit/4d3f0bebd5f8518fd775f671c12bea58c68e814e
// cause: CVE-2017-12475: a track without a sample table still takes part in the search for the next sample
#include <cstdio>
#include <limits>
#include <memory>
#include <vector>

struct SampleTable {
  std::vector<unsigned long> offsets;
};
struct TrackCursor {
  std::unique_ptr<const SampleTable> _Nullable table;
  std::size_t next = 0;
  bool end_reached = false;
};

int next_track(const std::vector<TrackCursor> &cursors) {
  unsigned long min_offset = std::numeric_limits<unsigned long>::max();
  int cursor = -1;
  for (std::size_t i = 0; i < cursors.size(); i++) {
    const TrackCursor &track = cursors[i];
    if (track.end_reached) continue;
    const unsigned long offset = track.table->offsets.at(track.next);
    if (offset <= min_offset) {
      min_offset = offset;
      cursor = static_cast<int>(i);
    }
  }
  return cursor;
}

int main() {
  std::vector<TrackCursor> cursors(2);
  SampleTable table;
  table.offsets.push_back(4096);
  cursors[0].table = std::make_unique<const SampleTable>(table);
  // The second trak atom has no sample table.
  std::printf("%d\n", next_track(cursors));
}

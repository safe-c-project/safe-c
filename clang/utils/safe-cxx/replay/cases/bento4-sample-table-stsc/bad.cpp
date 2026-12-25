// project: Bento4
// ref: https://github.com/axiomatic-systems/Bento4/commit/4d3f0bebd5f8518fd775f671c12bea58c68e814e
// cause: CVE-2017-12474: a sample table without an stsc atom is read through a null pointer
#include <cstdio>
#include <memory>
#include <optional>
#include <vector>

struct StscAtom {
  unsigned samples_per_chunk = 1;
  unsigned chunk_for_sample(unsigned sample) const { return sample / samples_per_chunk; }
};
struct StcoAtom {
  std::vector<unsigned> offsets;
};

struct AtomSampleTable {
  std::unique_ptr<const StscAtom> _Nullable stsc;
  std::unique_ptr<const StcoAtom> _Nullable stco;

  std::optional<unsigned> sample_offset(unsigned index) const {
    if (!stco) return std::nullopt;
    const unsigned chunk = stsc->chunk_for_sample(index);
    if (chunk >= stco->offsets.size()) return std::nullopt;
    return stco->offsets[chunk];
  }
};

int main() {
  // The file has a chunk offset atom and no sample to chunk atom.
  AtomSampleTable table;
  StcoAtom stco;
  stco.offsets.push_back(48);
  table.stco = std::make_unique<const StcoAtom>(stco);
  std::optional<unsigned> offset = table.sample_offset(0);
  std::printf("%d\n", offset.has_value());
}

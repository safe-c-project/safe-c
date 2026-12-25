// project: Bento4
// ref: https://github.com/axiomatic-systems/Bento4/commit/4d3f0bebd5f8518fd775f671c12bea58c68e814e
// cause: CVE-2017-12476: the picture parameter loop runs for the number of sequence parameters
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using DataBuffer = std::vector<std::uint8_t>;

class Inspector {
public:
  void add_field(const std::string &name, const DataBuffer &data) {
    text += name + ": " + std::to_string(data.size()) + "\n";
  }
  const std::string &output() const { return text; }

private:
  std::string text;
};

struct AvccAtom {
  std::vector<DataBuffer> sequence_parameters;
  std::vector<DataBuffer> picture_parameters;

  void inspect(Inspector &inspector) const {
    for (std::size_t i = 0; i < sequence_parameters.size(); i++)
      inspector.add_field(std::string("Sequence Parameter"), sequence_parameters[i]);
    for (std::size_t i = 0; i < sequence_parameters.size(); i++)
      inspector.add_field(std::string("Picture Parameter"), picture_parameters[i]);
  }
};

int main() {
  AvccAtom atom;
  atom.sequence_parameters.resize(3, DataBuffer(8));
  atom.picture_parameters.resize(1, DataBuffer(4));
  Inspector inspector;
  atom.inspect(inspector);
  std::printf("%s", inspector.output().c_str());
}

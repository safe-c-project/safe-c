// Writes a file with std::ofstream, reads it back with std::ifstream, and
// copies raw bytes with read/write on a std::string's data() and size().
// run:
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
int main() {
  std::filesystem::path p = std::filesystem::temp_directory_path() / "safecxx-io-roundtrip.txt";
  {
    std::ofstream out(p);
    if (!out)
      return 1;
    out << "hello " << 42 << ' ' << 2.5 << '\n';
    std::string tail = "tail\n";
    out.write(tail.data(), tail.size());
    out.close();
  }
  std::ifstream in(p.string());
  std::string word;
  int n = 0;
  double d = 0;
  in >> word >> n >> d;
  if (word != "hello" || n != 42 || d != 2.5)
    return 3;
  std::vector<char> rest(6);
  in.read(rest.data(), rest.size());
  std::string got(rest.begin(), rest.end());
  if (got != "\ntail\n")
    return 4;
  if (!in.good() || in.eof())
    return 5;
  std::fstream f(p, std::ios::in);
  std::string first;
  std::getline(f, first);
  std::ostringstream os;
  os << first << '!';
  std::printf("%s\n", os.str().c_str());
  std::error_code ec;
  std::filesystem::remove(p, ec);
  return os.str() == "hello 42 2.5!" ? 0 : 6;
}

// project: WAVM
// ref: https://github.com/WAVM/WAVM/commit/31d670b6489e6d708c3b04b911cdf14ac43d846d
// cause: CVE-2018-17293: arguments are written into the Emscripten memory of a module that has none
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct EmscriptenInstance {
  std::vector<std::uint8_t> memory;
  std::size_t inject_arguments(const std::vector<std::string> &arguments) {
    for (const std::string &a : arguments)
      for (char c : a) memory.push_back(static_cast<std::uint8_t>(c));
    return memory.size();
  }
};

struct Module {
  bool has_default_memory = true;
  bool imports_emscripten = false;
};

int run(const Module &module, const std::vector<std::string> &arguments) {
  std::unique_ptr<EmscriptenInstance> emscripten;
  if (module.imports_emscripten) emscripten = std::make_unique<EmscriptenInstance>();
  if (!module.has_default_memory) return 1;
  return static_cast<int>(emscripten->inject_arguments(arguments));
}

int main() {
  std::vector<std::string> arguments;
  arguments.push_back(std::string("main.wasm"));
  Module module; // it declares a memory and does not use Emscripten
  std::printf("%d\n", run(module, arguments));
}

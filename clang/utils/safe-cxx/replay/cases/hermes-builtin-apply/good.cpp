// project: Hermes
// ref: https://github.com/facebook/hermes/commit/86543ac47e59c522976b5632b8bf9a2a4583c7d2
// fix: CVE-2020-1896: test for overflow and raise an error
#include <cstdio>
#include <stdexcept>
#include <vector>

struct Runtime {
  std::vector<double> registers = std::vector<double>(128);
  std::size_t top = 0;
};

struct NativeCallFrame {
  std::size_t base = 0;
  bool overflowed = false;
};

NativeCallFrame make_frame(Runtime &runtime, std::size_t arguments) {
  NativeCallFrame frame;
  frame.base = runtime.top;
  if (runtime.top + arguments > runtime.registers.size())
    frame.overflowed = true;
  else
    runtime.top += arguments;
  return frame;
}

double builtin_apply(Runtime &runtime, const std::vector<double> &arguments, int depth) {
  const NativeCallFrame frame = make_frame(runtime, arguments.size());
  if (frame.overflowed) throw std::runtime_error("Maximum call stack size exceeded");
  for (std::size_t i = 0; i < arguments.size(); i++) runtime.registers[frame.base + i] = arguments[i];
  if (depth == 0) return runtime.registers[frame.base];
  return builtin_apply(runtime, arguments, depth - 1);
}

int main() {
  Runtime runtime;
  std::vector<double> arguments(50, 1.1);
  try {
    std::printf("%.1f\n", builtin_apply(runtime, arguments, 5));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}

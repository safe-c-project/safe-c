// expect: a thread given something it does not own
// An exception_ptr shares the thrown object with every copy, and what that
// object reaches is not checked: it stays on its thread (#177).
#include <exception>
#include <stdexcept>
#include <thread>

int main() {
  std::exception_ptr saved;
  try {
    throw std::runtime_error("boom");
  } catch (...) {
    saved = std::current_exception();
  }
  std::jthread t([saved] {
    try {
      std::rethrow_exception(saved);
    } catch (const std::exception &) {
    }
  });
  return 0;
}

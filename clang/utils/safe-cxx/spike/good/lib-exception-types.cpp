// std::bad_cast, std::ios_base::failure and std::exception_ptr (#177).
// run:
#include <exception>
#include <ios>
#include <stdexcept>
#include <typeinfo>

struct Base {
  virtual ~Base() = default;
};
struct Derived : Base {};

int catch_std_exceptions(const Base &b) {
  try {
    (void)dynamic_cast<const Derived &>(b);
    return 1;
  } catch (const std::bad_cast &) {
    return 2;
  } catch (const std::ios_base::failure &) {
    return 3;
  }
}

int capture_and_rethrow() {
  std::exception_ptr saved;
  try {
    throw std::runtime_error("boom");
  } catch (...) {
    saved = std::current_exception();
  }
  try {
    if (saved)
      std::rethrow_exception(saved);
  } catch (const std::runtime_error &) {
    return 0;
  }
  return 1;
}

int main() {
  const Base b;
  return catch_std_exceptions(b) == 2 ? capture_and_rethrow() : 1;
}

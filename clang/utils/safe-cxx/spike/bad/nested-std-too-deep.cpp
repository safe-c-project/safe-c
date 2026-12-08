// expect: a type nested too deeply to check is not allowed in Safe C++; name an inner level
// Built by template recursion, 80 levels deep: the walk stops and refuses
// it, and the message does not put std:: in front of the description (#174).
#include <optional>

template <int N> struct Deep {
  using type = std::optional<typename Deep<N - 1>::type>;
};
template <> struct Deep<0> {
  using type = int;
};

int main() {
  Deep<80>::type d;
  return d.has_value() ? 1 : 0;
}

// safe::unique_fd (safe-cxx-std): opened by safe::open and safe::socket,
// read through get(), closed once by reset() or the destructor, moved but
// never copied.
// run:
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <safe/fd.hpp>
#include <optional>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

static_assert(!std::is_copy_constructible_v<safe::unique_fd>);
static_assert(!std::is_copy_assignable_v<safe::unique_fd>);
static_assert(std::is_nothrow_move_constructible_v<safe::unique_fd>);

int main() {
  auto zero = safe::open("/dev/zero", O_RDONLY);
  if (!zero)
    return 1;
  safe::unique_fd fd = std::move(zero.value());
  std::vector<char> buf(8, 'x');
  if (read(fd.get(), buf.data(), buf.size()) != 8 || buf[3] != '\0')
    return 2;

  // After the move only other closes; fd may not be used until reassigned.
  safe::unique_fd other = std::move(fd);
  if (!other || other.get() < 0)
    return 3;
  other.reset();
  if (other.valid())
    return 4;

  // A missing file is an error code, not a descriptor.
  auto missing = safe::open("/nonexistent/safe-cxx-std", O_RDONLY);
  if (missing || missing.error() != std::errc::no_such_file_or_directory)
    return 5;

  // Containers and std::optional hold them; each closes on its way out.
  std::vector<safe::unique_fd> socks;
  for (int i = 0; i < 4; ++i)
    socks.push_back(safe::socket(AF_INET, SOCK_STREAM, 0).value());
  std::optional<safe::unique_fd> maybe;
  maybe.emplace(safe::socket(AF_INET, SOCK_DGRAM, 0).value());
  maybe.reset();
  socks.clear();
  return 0;
}

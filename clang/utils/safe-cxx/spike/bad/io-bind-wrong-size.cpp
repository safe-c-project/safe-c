// expect: raw pointer passed to unchecked library function 'bind'; only a string literal o
// The length is of a larger type than the address object.
#include <netinet/in.h>
#include <sys/socket.h>
int main() {
  sockaddr_in a{};
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  return bind(fd, reinterpret_cast<sockaddr *>(&a), sizeof(sockaddr_storage));
}

// expect: raw pointer passed to unchecked library function 'accept'
// The second accept gets the length the first one stored, which may be more
// than sizeof peer.
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
int main() {
  int lfd = socket(AF_INET6, SOCK_STREAM, 0);
  sockaddr_in peer{};
  socklen_t len = sizeof peer;
  close(accept(lfd, reinterpret_cast<sockaddr *>(&peer), &len));
  return accept(lfd, reinterpret_cast<sockaddr *>(&peer), &len);
}

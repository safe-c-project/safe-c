// project: libtorrent
// ref: https://github.com/arvidn/libtorrent/commit/667046cfd1eef50efbab2cf3fb7fa1dcb51b344c
// cause: a reference to the front of the request queue is used after the queue is popped
#include <cstdio>
#include <deque>
#include <string>

struct Request {
  std::string url;
  int piece = 0;
};

class WebPeer {
public:
  void enqueue(Request r) { requests_.push_back(std::move(r)); }
  void handle_piece(int bytes) {
    const Request &front = requests_.front();
    received_ += bytes;
    requests_.pop_front();
    incoming_piece(front);
  }
  int received() const { return received_; }

private:
  void incoming_piece(const Request &r) const { std::printf("piece %d from %s\n", r.piece, r.url.c_str()); }
  std::deque<Request> requests_;
  int received_ = 0;
};

int main() {
  WebPeer peer;
  peer.enqueue(Request{std::string("http://seed.example.com/files/a-long-file-name.iso"), 4});
  peer.enqueue(Request{std::string("http://seed.example.com/files/a-long-file-name.iso"), 5});
  peer.handle_piece(16384);
  std::printf("%d\n", peer.received());
}

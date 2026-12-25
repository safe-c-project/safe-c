// project: qBittorrent
// ref: https://github.com/qbittorrent/qBittorrent/commit/b7f46dc7f37aa39ec9b4f20771b00575be1b793e
// cause: a torrent is found before a dialog runs the event loop, which can remove it
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

struct Torrent {
  std::vector<std::string> trackers;
};
struct Session {
  std::map<std::string, Torrent> torrents;
};

bool show_dialog(Session &s, const std::function<bool(Session &)> &event_loop) { return event_loop(s); }

void merge(Session &s, const std::string &hash, const std::function<bool(Session &)> &event_loop) {
  if (!s.torrents.contains(hash)) return;
  Torrent &torrent = s.torrents.at(hash);
  if (show_dialog(s, event_loop)) torrent.trackers.push_back(std::string("udp://tracker.example.org:6969"));
}

int main() {
  Session s;
  std::string hash("da39a3ee5e6b4b0d3255bfef95601890afd80709");
  s.torrents.insert_or_assign(hash, Torrent{});
  merge(s, hash, [](Session &session) {
    session.torrents.clear();
    return true;
  });
  std::printf("%zu\n", s.torrents.size());
}

// project: Electron
// ref: https://github.com/electron/electron/commit/d164b7af016aeb9fbd97e06e2f447ebf2856d883
// cause: an event handler destroys the web contents that is emitting the event
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct App;
struct Listener {
  std::function<void(App &)> call;
};
struct Guest {
  std::string url;
  std::vector<Listener> listeners;
};
struct App {
  std::vector<std::unique_ptr<Guest>> guests;
  bool destroy_requested = false;
};

void emit_close(App &app) {
  const Guest &guest = *app.guests.at(0);
  for (const Listener &listener : guest.listeners) listener.call(app);
  std::printf("closed %s\n", guest.url.c_str());
}

int main() {
  App app;
  Guest g;
  g.url = std::string("https://guest.example.org/a/long/url/for/the/webview");
  g.listeners.push_back(Listener{[](App &a) { a.guests.clear(); }});
  app.guests.push_back(std::make_unique<Guest>(g));
  emit_close(app);
  std::printf("%zu\n", app.guests.size());
}

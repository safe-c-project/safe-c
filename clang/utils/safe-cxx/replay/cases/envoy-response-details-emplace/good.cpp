// project: Envoy
// ref: https://github.com/envoyproxy/envoy/commit/48478653a229ef72c0bda8e66d9fea56b5668461
// fix: build the new string first, then assign it
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>

class StreamInfo {
public:
  void set_response_code_details(std::string_view details) {
    details_ = std::string(details);
  }
  std::string_view response_code_details() const {
    if (!details_) return std::string_view("none");
    return *details_;
  }

private:
  std::optional<std::string> details_;
};

void send_local_reply(StreamInfo &info, bool preserve) {
  std::string details(info.response_code_details());
  if (preserve) info.set_response_code_details(details);
}

int main() {
  StreamInfo info;
  info.set_response_code_details("upstream_reset_before_response_started{connection_termination}");
  send_local_reply(info, true);
  std::string d(info.response_code_details());
  std::printf("%s\n", d.c_str());
}

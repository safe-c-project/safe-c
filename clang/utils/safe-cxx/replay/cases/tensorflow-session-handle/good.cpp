// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/9a133d73ae4b4664d22bd1aa6d654fec13c52ee1
// fix: CVE-2020-15204: report an error when there is no session state
#include <cstdio>
#include <memory>
#include <optional>
#include <string>

class SessionState {
public:
  long new_id() { return next_id++; }

private:
  long next_id = 0;
};

struct OpKernelContext {
  std::unique_ptr<SessionState> _Nullable session_state;
  std::string error;
};

std::optional<std::string> get_session_handle(OpKernelContext &context, const std::string &device) {
  if (!context.session_state) {
    context.error = std::string("GetSessionHandle called on null session state");
    return std::nullopt;
  }
  const long id = context.session_state->new_id();
  std::string key = device;
  key += ";";
  key += std::to_string(id);
  return key;
}

int main() {
  OpKernelContext graph_mode;
  graph_mode.session_state = std::make_unique<SessionState>();
  std::printf("%d\n", get_session_handle(graph_mode, std::string("cpu:0")).has_value());
  OpKernelContext eager_mode;
  std::printf("%d\n", get_session_handle(eager_mode, std::string("cpu:0")).has_value());
  std::printf("%s\n", eager_mode.error.c_str());
}

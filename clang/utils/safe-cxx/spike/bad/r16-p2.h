// r16 helpers. WSV: reads the characters it views when destroyed (T14).
class __unsafe WSV {
  std::string_view v_;

public:
  __unsafe explicit WSV(const std::string &s) : v_(s) {}
  WSV(const WSV &) = delete;
  WSV &operator=(const WSV &) = delete;
  WSV(WSV &&) = delete;
  WSV &operator=(WSV &&) = delete;
  __unsafe ~WSV() {
    volatile char c = v_[0];
    (void)c;
  }
};
// WSVm: movable WSV (a moved-from one reads nothing).
class __unsafe WSVm {
  std::string_view v_;

public:
  __unsafe explicit WSVm(const std::string &s) : v_(s) {}
  WSVm(const WSVm &) = delete;
  WSVm &operator=(const WSVm &) = delete;
  __unsafe WSVm(WSVm &&o) : v_(o.v_) { o.v_ = {}; }
  WSVm &operator=(WSVm &&) = delete;
  __unsafe ~WSVm() {
    if (!v_.empty()) {
      volatile char c = v_[0];
      (void)c;
    }
  }
};

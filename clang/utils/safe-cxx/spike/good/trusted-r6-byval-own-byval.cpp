// Round 6 follow-up: a by-value argument that cannot lend its own state leaves the object usable after the call.
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <utility>
class __unsafe SRef { const std::string* p_;
public: __unsafe explicit SRef(const std::string& s [[clang::lifetimebound]]) : p_(&s) {}
  __unsafe char at3() const { return (*p_)[3]; } };
#define T40 std::string(40, 't')
class __unsafe [[gsl::Owner]] Own {
  int *p_;

public: __unsafe explicit Own(int v) : p_(new int(v)) {}
  __unsafe Own(Own&& o) noexcept : p_(o.p_) { o.p_ = nullptr; }
  Own(const Own&) = delete; Own& operator=(const Own&) = delete; Own& operator=(Own&&) = delete;
  __unsafe ~Own() { delete p_; }
  __unsafe int get() const { return *p_; }
};
class __unsafe Bag { std::vector<Own> v_;
public: __unsafe void push(Own o) { v_.push_back(std::move(o)); }
  __unsafe int first() const { return v_[0].get(); } };
int main() { Bag b; b.push(Own(3)); return b.first() - 3; }

// project: Proxygen
// ref: https://github.com/facebook/proxygen/commit/0600ebe59c3e82cd012def77ca9ca1918da74a71
// cause: CVE-2018-6343: a certificate frame reaches a session whose secondary auth manager was never set
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class SecondaryAuthManager {
public:
  bool validate(std::uint16_t cert_id, const std::string &authenticator) {
    seen.push_back(cert_id);
    return !authenticator.empty();
  }

private:
  std::vector<std::uint16_t> seen;
};

class HttpSession {
public:
  void set_secondary_auth(std::unique_ptr<SecondaryAuthManager> manager) { auth_manager = std::move(manager); }
  void on_certificate(std::uint16_t cert_id, const std::string &authenticator) {
    if (auth_manager->validate(cert_id, authenticator)) verified++;
  }
  int verified = 0;

private:
  std::unique_ptr<SecondaryAuthManager> _Nullable auth_manager;
};

int main() {
  HttpSession session; // no secondary authentication is configured
  session.on_certificate(7, std::string("authenticator"));
  std::printf("%d\n", session.verified);
}

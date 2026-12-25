// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/security/advisories/GHSA-m7fm-4jfh-jrg6
// fix: let the smart pointer release it
#include <cstdio>
#include <memory>
#include <string>

struct EnsembleResource {
  std::string name;
  bool init_from_serialized(const std::string &proto) { return !proto.empty() && proto.front() != '0'; }
};

bool create(const std::string &proto) {
  auto resource = std::make_unique<EnsembleResource>(EnsembleResource{std::string("a-boosted-trees-ensemble-resource")});
  if (!resource->init_from_serialized(proto)) {
    resource.reset();
    return false;
  }
  return true;
}

int main() { std::printf("%d\n", create(std::string("0")) ? 1 : 0); }

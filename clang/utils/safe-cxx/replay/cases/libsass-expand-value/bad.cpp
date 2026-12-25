// project: LibSass
// ref: https://github.com/sass/libsass/pull/2631
// cause: CVE-2018-11695: a declaration without a value is evaluated through its null value
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct Expression {
  std::string text;
  std::string perform() const { return text + ";"; }
};

struct Declaration {
  std::string property;
  std::unique_ptr<const Expression> _Nullable value;
};

std::string expand(const std::vector<Declaration> &declarations) {
  std::string css;
  for (const Declaration &d : declarations) {
    std::string value = d.value->perform();
    if (value.empty()) continue;
    css += d.property;
    css += ": ";
    css += value;
  }
  return css;
}

int main() {
  std::vector<Declaration> declarations(2);
  declarations[0].property = std::string("color");
  Expression red;
  red.text = std::string("red");
  declarations[0].value = std::make_unique<const Expression>(red);
  declarations[1].property = std::string("nested-block-with-no-value");
  std::printf("%s\n", expand(declarations).c_str());
}

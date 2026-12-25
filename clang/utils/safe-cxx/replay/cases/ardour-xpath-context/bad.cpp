// project: Ardour
// ref: https://github.com/Ardour/ardour/commit/96daa4036a
// cause: CVE-2020-22617: the XPath context is freed and then its document field is read to free the document
#include <cstdio>
#include <memory>
#include <string>
#include <utility>

struct Document {
  std::string root;
};

struct XPathContext {
  Document doc;
  int errors = 0;
};

void free_document(const Document &doc) { std::printf("free %s\n", doc.root.c_str()); }

int find(std::unique_ptr<XPathContext> context, const std::string &xpath) {
  const Document &doc = context->doc;
  if (xpath.empty() || xpath.front() != '/') {
    context.reset();
    free_document(doc);
    return -1;
  }
  return static_cast<int>(xpath.size() + doc.root.size());
}

int main() {
  auto context = std::make_unique<XPathContext>();
  context->doc.root = std::string("a session file with a long root name");
  std::printf("%d\n", find(std::move(context), std::string("Session[")));
}

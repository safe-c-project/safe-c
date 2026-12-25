## What ports change most

Most of a port is replacing a raw pointer with something that knows its size or its owner. In the re2, leveldb and
yaml-cpp ports, these show up most, in order:

| Rewrite | Before | After |
|---|---|---|
| An index instead of a pointer that walks a buffer | `for (const char *p = s.data(); p != s.data() + s.size(); ++p)` | `for (size_t i = 0; i < s.size(); ++i)`, then `s[i]` |
| `std::span` instead of a pointer and a length | `int sum(const int *p, size_t n)` | `int sum(std::span<const int> v)` |
| `std::string_view` instead of `const char *` and a length | `bool starts(const char *s, size_t n, const char *prefix, size_t m)` | `bool starts(std::string_view s, std::string_view prefix)` |
| `std::vector` or `std::array` instead of a C array or `new T[n]` | `int buf[16];` then `buf[i]`, `new int[n]` | `std::array<int, 16> buf;`, `std::vector<int>(n)` |
| `std::unique_ptr` instead of `new` and `delete` | `Node *make() { return new Node; }` | `std::unique_ptr<Node> make() { return std::make_unique<Node>(); }` |
| `std::optional` instead of a null pointer meaning "no value" | `const Entry *find(int key)` | `std::optional<Entry> find(int key)` |

Safe C++ refuses the before column where it indexes or walks a raw pointer, or calls `new`, with errors like "pointer
arithmetic is not allowed in Safe C++; use std::span, a container or an index" and "'new' is not allowed in Safe C++;
use std::make_unique, std::make_shared or a container". The last row is the exception: a pointer you check for null
first is accepted, and the ports moved to `std::optional` because it puts "maybe no value" in the type.

An index is also how objects point at each other: a field `uint32_t parent` (a position in a vector) instead of
`Node *parent`, which can't dangle when the vector grows.

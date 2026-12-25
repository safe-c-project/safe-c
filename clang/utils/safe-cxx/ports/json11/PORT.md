# json11 in Safe C++

[json11](https://github.com/dropbox/json11) (Dropbox, MIT license, see `LICENSE.txt`), a C++11 JSON parser of about 1,000 lines,
ported to `-fsafe-cxx`. `json11.cpp` and `json11.hpp` are the port; `port.diff` is the change from upstream commit
`2df9473fb3605980db55ecddf34392a2e832ad35`.

| | |
|---|---|
| Lines changed | 4.3% (86 added, 47 removed) |
| Public API | unchanged |
| `__unsafe` | 4: `Json(const char*)` and `Json::parse(const char*)` build a string from a raw pointer, which needs `strlen`; two singleton statics are destroyed at exit through `shared_ptr<JsonValue>`, which the checker cannot see through (all their destructors are defaulted) |
| json11's own tests | pass (safe `json11.o` linked with the plain-built `test.cpp`) |
| 20,000 mutated documents, original vs port | identical output (run on the earlier version that copied its input) |
| Parse speed, 5 MB document, `-O2` | 54 ms vs 52 ms plain (within run-to-run noise), measured when the parser still copied its input |

What changed, by rule:

| Rule | Change |
|---|---|
| A raw pointer into a C library function | `snprintf` into a buffer became `ostringstream` and `to_string`; `strtol`/`atoi`/`strtod` read a `substr` copy |
| A field holding a reference | the parser is a view class with a constructor, so it keeps its references and the checker tracks it like a `string_view` |
| Changing an object shared through `shared_ptr` | the value pointer became `shared_ptr<const JsonValue>` |
| A `static_cast` down a class hierarchy | `dynamic_cast` |
| A map iterator used directly | `contains` and `at` |

Check it: `cxx.sh -fsafe-cxx -c json11.cpp` with the compiler from this branch (see `../../spike/run.sh` for the flags).

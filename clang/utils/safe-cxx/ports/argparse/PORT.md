# argparse in Safe C++

[argparse](https://github.com/p-ranav/argparse) (Pranav Srinivas Kumar and contributors, MIT license, see `LICENSE`), a
header-only C++17 argument parser of about 2,700 lines, ported to `-fsafe-cxx` to measure how often the checker rejects
safe code in a real library. `argparse.hpp` is the port; `port.diff` is the change from upstream commit
`7d093f8e1201db2dded2eee94de77665698ee9dc`. `main.cpp` is a test driver that is itself Safe C++.

| | |
|---|---|
| Lines changed | 24.9% of upstream lines removed or replaced (674 of 2,709), 832 added |
| Public API | changed: see "API changes" below |
| `__unsafe` | 4 of about 170 functions in the header, none in the driver (see below) |
| Driver, 43 command lines, upstream vs port | identical output and exit code, for the port built plain, with ASan and UBSan, and with `-fsafe-cxx` |
| argparse's own tests (doctest, 34 files, 280 cases), port built with ASan and UBSan | 26 files build; 180 of 190 cases pass. 3 more files build after `auto &group =` becomes `auto group =`: 34 of 37 pass. The 13 failures are the API changes below (12 expect the parent to use the caller's subparser object, 1 expects `std::bad_any_cast`). 5 files use removed API (`store_into`, the `std::ostream` constructor argument, `std::format`, member-pointer actions) |

`__unsafe` functions:

| Function | Why |
|---|---|
| `details::strtod_prefix` | `strtod` reports where it stopped through a `char **` and overflow through `errno`; `std::stod`'s `size_t *` out-parameter is rejected the same way (taking an address). A false positive: see below |
| `details::exit_process` | `std::exit`, which help and version call as upstream does. Not on the library list, rightly: it runs static destructors while other threads may still run |
| `parse_args(int, const char *const[])`, `parse_known_args(int, const char *const[])` | `argv` is a raw array of C strings, read by index and `strlen` |

`main` in the driver needs no `__unsafe`: Safe C++ lets `main` read `argv[i]`, checked against `argc` when it runs.

## Every diagnostic, classified

The first `-fsafe-cxx` build of upstream (header and driver) gave 547 errors. Each was attributed to a root cause by its
source line and rule; many are one cause repeated (every `Argument &` builder method is rejected because `Argument`
holds two `string_view` fields). Later rounds, on the port's own new code, gave 38 more.

| Category | First build | Later rounds | Total |
|---|---|---|---|
| (a) real hazard the rule prevents | 172 | 0 | 172 |
| (b) style cost: a safe rewrite exists and is fine | 240 | 13 | 253 |
| (c) false positive: safe code, misdiagnosed or with only an awkward fix | 33 | 19 | 52 |
| (c) false positive: a safe standard facility not on the library list yet | 102 | 6 | 108 |

(a) real hazards, by root cause:

| Root cause | Errors | The hazard |
|---|---|---|
| `Argument` holds `string_view`s of the parser's prefix chars and of the current argv | 67 | `set_prefix_chars` after `add_argument` frees the string the view points to; a second `parse_args` with a new vector leaves the used-name view dangling |
| `store_into(T &var)` keeps a reference to the caller's variable in a stored action | 21 | the variable can die before `parse_args` writes it |
| subparsers kept by `std::reference_wrapper` (and the `ArgumentParser &` builders this makes it reject) | 30 | a subparser built in a helper function dies before the parent parses |
| mutually exclusive groups: returned by reference into a vector, holding a parent reference and `Argument *`s | 23 | a second `add_mutually_exclusive_group` reallocates the vector under the first group's reference |
| help and version actions capture `this` and the `std::ostream &` constructor argument | 6 | a stream passed to the constructor can die before parsing; a copied argument keeps the old parser |
| `argv` as a raw array (header and driver) | 14 | unchecked bounds and `strlen` |
| `std::exit` | 2 | static destructors run while other threads may still use those objects |
| driver: `store_into` and a group reference | 9 | as above, at the call site |

(b) style costs, by root cause (the top three: 80 for list and map iterators kept in maps, 40 for iterator ranges and
iterator arithmetic, 24 for result structs holding a `string_view`):

| Root cause | Errors | Rewrite |
|---|---|---|
| `std::list` iterators kept in `std::map`s, passed and compared | 80 | arguments in two `std::vector`s; the name map holds `{positional, index}` |
| iterator pairs passed to `consume`, `join`, `is_value_in_choices` | 24 | the argument vector and indices |
| `std::next`, `std::prev`, `std::distance` | 16 | indices, range-for |
| result structs holding a `string_view` (`ConsumeHexPrefixResult`) | 24 | hold a `std::string` |
| global `std::cout` (default argument, `print_help`, driver) | 21 | `std::printf` |
| addresses taken and compared (`&arg`, `&mutex`), `std::ref` in `add_parents` | 17 | indices; a fold expression |
| `std::from_chars` and `errno` (raw pointer range) | 13 | a 40-line integer parser with the same grammar and errors |
| `pointer_range` (`s.data() + s.size()`) | 11 | gone with `from_chars` |
| `goto` in `is_decimal_literal` | 13 | each label became a lambda |
| bit-field flags without default values | 12 | plain `bool`s with defaults |
| names passed as `const char *` through a variadic template, `std::index_sequence` | 6 | `add_argument` overloads for 1 to 4 `string_view` names |
| a `const char *` local streamed, a `std::string` built from a `const char *` | 10 | `std::string`; string literals taken as arrays and copied by their bound |
| a field without a default in a template holder | 4 | `const T value{};` (never used, so `T` needs no default constructor) |
| a borrow of one member through an accessor while inserting into another | 2 | copy the names first (Rust rejects the same shape) |

## False positives


| Pattern | Diagnostic | Errors | Fix used |
|---|---|---|---|
| `std::stod(s, &idx)` | `taking the address of an object is not allowed under -fsafe-cxx; use a reference` and `raw pointer passed to unchecked library function 'stod'` | 4 | `__unsafe` helper around `strtod` |
| a named lambda capturing `this` or a reference parameter, only called | `a lambda that borrows and may outlive the call is not allowed under -fsafe-cxx` and `a variable whose type holds a borrow inside a class is not allowed under -fsafe-cxx` | 13 | pass the parser as a lambda parameter; capture a local copy of `m_prefix_chars` |
| a view class reused after changing an element it returned (`group.add_argument("--a").flag(); group.add_argument("--b")`) | `local variable 'program' is later invalidated` | 1 | callers set flags through `program.at(name)` afterwards |
| an RAII guard holding `std::ostream &` with a destructor that restores the flags | `a destructor in a view class is not allowed under -fsafe-cxx` (also `an assignment operator in a view class` for a deleted `operator=`) | 9 | the guard keeps only the saved flags; callers restore by hand, also in a `catch (...)` |
| `std::sort(m_names.begin(), m_names.end())` on a member container | `an iterator range that is not X.begin(), X.end() is not allowed under -fsafe-cxx` | 13 | `std::ranges` algorithms or loops |
| `s.find("> <")`, `s.find_first_of("eE")` | `raw pointer passed to unchecked library function 'find'; ... and not with a length` | 6 | `std::string_view{"..."}` |
| `std::begin(v)` on a non-const vector | `variable 'arguments' is later invalidated` | 6 | indices (`v.begin()` is accepted) |
| `std::any`, `std::function`, `std::invoke`, `std::get`, `std::bind`, `operator""sv`, `std::formatter` | `'any_cast' is not allowed under -fsafe-cxx; it is not on the -fsafe-cxx library list yet` (and the same for each name) | 108 | `details::AnyValue` and `details::Action` (about 90 lines of type erasure with `virtual` and `shared_ptr<const T>` / `unique_ptr`); plain calls; `std::string_view{}`; `std::formatter` support removed |

The checker also warns (not an error) that `return sd.substr(i)` in `is_decimal_literal` returns stack memory of the
`string_view` parameter `sd`; the result points into the viewed string, not into `sd`.

## API changes

| Upstream | Port | Why |
|---|---|---|
| `store_into(T &var)` (9 overloads) | removed; read with `get<T>()` or `present<T>()` | (a) dangling reference to the caller's variable |
| `ArgumentParser(..., std::ostream &os = std::cout)` | no `os`; help and version print to stdout | (a) the stream was kept by reference |
| `add_subparser(ArgumentParser &)` keeps a reference | takes a copy; read results with `at<ArgumentParser>(name)` | (a) dangling subparser |
| `MutuallyExclusiveGroup &add_mutually_exclusive_group()` | returns a view by value: `auto group = ...` | (a) reference into a reallocating vector |
| `add_argument(Targs... names)`, any number of `const char *` | 1 to 4 `std::string_view` names | (b) a string from a raw pointer |
| `add_hidden_alias_for(Argument &, alias)` | also `add_hidden_alias_for(name, alias)`; the `Argument &` form finds the argument by name | (b) addresses; the `Argument &` form overlaps the parser in Safe C++ code |
| `std::bad_any_cast` on a type mismatch | `details::AnyValue::bad_any_cast` (a `std::logic_error`, same message) | `std::any` not listed |
| `action(&Class::member, obj)` (via `std::invoke`) | callables only | `std::invoke` not listed |
| `std::formatter<Argument>`, `std::formatter<ArgumentParser>` | removed | `std::format_context` not listed |
| `const` `operator[]` returned a non-const `Argument &` | `const Argument &` from a `const` parser | |
| copy and move deleted | copyable and movable (indices, not iterators) | |

Check it: `clang++ -std=c++20 -fsafe-cxx -w main.cpp` with the compiler from this branch (see `../../spike/run.sh` for the
flags on macOS), then run it with the command lines used for the oracle, for example `./a.out in.txt -n 7 --files a b`.

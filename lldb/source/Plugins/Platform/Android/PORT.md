# lldb's Android platform plugin in Safe C++

The Android platform plugin (`AdbClient.cpp`, `PlatformAndroid.cpp`, `PlatformAndroidRemoteGDBServer.cpp` and their
headers, 1,864 lines) ported to Safe C++ (`-fsafe-cxx`) as far as it goes. `AdbClient.cpp`, the adb wire protocol, is
checked: no errors are left in the plugin's own code, and the 4 that remain come from a lldb header (finding 3).
`PlatformAndroid.cpp` and `PlatformAndroidRemoteGDBServer.cpp` are not checked: they derive from lldb platform classes
whose headers (in other plugins) are refused, and those headers are not this plugin's code.

The port found four bugs in upstream lldb. One of them can abort lldb, and is the likely cause of adb clients
shutting down: `&v[0]` on an empty `std::vector` stops the program in any lldb built with `LLVM_ENABLE_ASSERTIONS`.
The bug fixes are plain C++17 commits at the start of the branch, separate from the Safe C++ parts, so they can be
proposed upstream on their own.

**Nothing here has been run.** lldb was not built for this port. The behaviour of every commit is unverified until
`AdbClientTests` runs (commands at the end).

## Bugs found in upstream lldb

| # | Bug | Effect | Flagged by the compiler? | Fixed in |
|---|---|---|---|---|
| 1 | `&v[0]` on a `std::vector` that can be empty, in 5 places: `ReadAdbMessage` (`&message[0]` when adb sends a length of `0000`), `ResolveDeviceID` (`&in_buffer[0]`: the `host:devices` reply is empty when no device is attached), `ShellToFile` (`&output_buffer[0]`: a command with no output, for example `cat` of an empty file), `PullFileImpl` and `PullFileChunk` (a zero-length `DATA` chunk), `GetResponseError` (a `FAIL` with an empty message) | Undefined behaviour. `LLVM_ENABLE_ASSERTIONS` turns on `_GLIBCXX_ASSERTIONS` and libc++ extensive hardening (`llvm/cmake/modules/HandleLLVMOptions.cmake`), and both stop the program on `operator[]` past the end. So an assertions build of lldb aborts on `platform connect` with no device attached, or when it pulls an empty file through `cat`. Release builds read nothing and keep going | Yes, indirectly: `&x` is refused ("taking the address of an object"), and the sized-buffer rewrite removes the index | `bdbe9cf0a3be` |
| 2 | One `AdbClient` used for three shell commands in `PlatformAndroid::DownloadSymbolFile` (`mktemp`, `oatdump`, and `rm -rf` from the cleanup lambda). After `host:transport:<serial>`, adb serves one service on the connection and closes it when the shell command ends. `ConnectionFileDescriptor::Read` reports end of file but does not close the descriptor, so `IsConnected()` stays true and `Connect()` does not reconnect: the second and third commands go to a dead socket | `oatdump` fails ("Failed to select target device: Unable to read requested number of bytes...") so symbol download from oat files never works, and the temporary directory is left on the device. Inferred from the adb protocol and the code; not reproduced against a device | No. The compiler does not see protocol state | `9eb18f8150c9`: each shell command starts on a new `ConnectionFileDescriptor` |
| 3 | `StatImpl` prints the response with `%s`, but the 16-byte response buffer is not NUL-terminated | On a bad stat reply, `Status::FromErrorStringWithFormat` reads past the end of the vector until it meets a zero byte | Yes: the `const char *` from `DataExtractor::GetData` passed to a varargs function is refused | `b5ce2e959352`: print the 4-byte command id |
| 4 | `GetFile` and `DownloadModuleSlice` build the `cat`/`dd` command with `snprintf` into `char cmd[PATH_MAX]` | A path near `PATH_MAX` is cut silently, and adb runs a different command (an unterminated quote) | Yes: `snprintf` is not on the library list | `39491a099759` |

### Connection ownership

Asked about: who owns the adb connection, and whether one is closed while another object still uses it.

- `AdbClient` and `AdbSyncService` each own one `std::unique_ptr<Connection>`, created in the constructor and never
  shared. Neither class can be copied (the `unique_ptr` member) or moved (the user-declared virtual destructor removes
  the implicit move), so no second object can hold or close the same connection. `PlatformAndroid` caches neither:
  `GetAdbClient` and `GetSyncService` make a new one per call, and `ResolveDeviceID` uses its own temporary connection.
- So ownership is not where adb sessions end early. Two things in the code would explain clients shutting down:
  bug 1 (an assertions build aborts on an empty reply) and bug 2 (a client used for a second shell command fails,
  because adb closed its connection after the first).
- The Safe C++ rules did not force an ownership change. They forced the `unique_ptr` to be set in the constructor's
  initializer list instead of the body (a non-null member must not be empty), which changes nothing at run time
  except the order of two log lines (finding 7). The rules see neither bug 2 nor the protocol.

## Results

| | |
|---|---|
| Compiler | Safe C++ clang, `sc/main` at `a780641663af` (2026-12-14) |
| Check command | as given, plus `-fapinotes` (API notes are only read with it), plus `-isystem clang/include -isystem <build>/tools/clang/include` for `PlatformAndroid.cpp` (it includes `TypeSystemClang.h`), and a hand-written stand-in for the tablegen output `PlatformAndroidProperties.inc` / `PlatformAndroidPropertiesEnum.inc` (not in the tree, not committed) |
| `AdbClient.cpp` errors, `sc/main` → branch | 501 (496 in the plugin) → 4 (0 in the plugin; all 4 are finding 3, from `StructuredData.h`) |
| `PlatformAndroid.cpp` errors | given command: stops at a missing clang header (2). With clang's headers: 600 (343 in the plugin) → 439 (188 in the plugin). Not checked; see below |
| `PlatformAndroidRemoteGDBServer.cpp` errors | 175 (115 in the plugin) → 105 (45 in the plugin; the drop is the API notes alone). Not checked |
| Code lines checked in `AdbClient.cpp` | about 505 of 617 (82%); the rest is in `ADB_UNCHECKED` functions and blocks |
| `ADB_UNCHECKED` sites | 19: 9 functions and 10 logging blocks, listed below |
| API notes entries | 11 (6 llvm, 5 lldb), listed below; each is trusted input |
| Lines changed, `git diff --shortstat sc/main` | 5 files, 374 insertions, 235 deletions; of these `lldb/source`: 3 files, 333 / 235 (the rest is the two API notes files). `AdbClient.cpp` dominates: it was largely rewritten (snprintf, raw buffers and `DataEncoder`/`DataExtractor` replaced) |
| Behaviour | **unverified**. Every change was written to keep the bytes on the wire, the error messages and the control flow, except where a commit fixes a bug, but nothing ran. See "Not yet verified" |

## Commits

Upstreamable first (plain ISO C++17, LLVM style, compile with and without `-fsafe-cxx`), then the Safe C++ part.

### Upstream candidates

| Commit | What it fixes or clarifies | How it was verified |
|---|---|---|
| `bdbe9cf0a3be` | Bug 1: `data()` instead of `&v[0]` on buffers that can be empty | Compiles (`-fsyntax-only`, plain C++17). Not run |
| `b5ce2e959352` | Bug 3: print only the 4-byte id of a bad stat reply | Compiles. Not run |
| `9eb18f8150c9` | Bug 2: a new adb connection for each shell command on one `AdbClient` | Compiles. Not run, and no device: the adb behaviour it relies on (one service per connection after `host:transport`) is from the protocol, not observed. A unit test with a fake adb server (`TCPSocket`, as `AdbClientTest.RealTcpConnection` does) that closes after one shell reply would prove it |
| `aec59aabebd3` | NFC intended: adb messages built with `std::string` and sized buffers instead of `snprintf`, `sscanf` into fixed arrays, `DataEncoder`/`DataExtractor` and raw pointers; `SendSyncRequest` takes `StringRef`s; `ExecuteCommand` (a `std::function` that only called its argument) removed; `unique_ptr<Connection>` set in the constructors' initializer lists. This is what Safe C++ needs, and it is the commit a reviewer may not want as is | Compiles. Not run. Byte-for-byte reasoning per message is in the commit; a fake-server unit test would check it |
| `39491a099759` | Bug 4: `cat` and `dd` commands built with `std::string` | Compiles. Not run |

### Safe C++ only

| Commit | What |
|---|---|
| `9027806a99b2` | `lldb/include/lldb/APINotes.apinotes`, `llvm/include/llvm/APINotes.apinotes`, the `ADB_UNCHECKED` macro in `AdbClient.h` (`__unsafe` under `__SAFE_CXX__`, nothing otherwise), the markers, and the small helpers they mark |

## API notes added

| File | Class | Kind | Why it holds, and the caveat |
|---|---|---|---|
| `llvm/include/llvm/APINotes.apinotes` | `StringRef`, `StringLiteral` | view | borrow a string. **Caveat (finding 1):** `operator[]`, `substr`, `drop_front`, `take_front` check bounds only with assertions on |
| same | `ArrayRef`, `MutableArrayRef` | view | borrow an array; same caveat |
| same | `Error`, `Expected` | owner | own their payload |
| `lldb/include/lldb/APINotes.apinotes` | `Status` | owner | owns an `llvm::Error` and a cached string |
| same | `Connection`, `ConnectionFileDescriptor` | owner | own their descriptor. Their pointer-taking members stay refused (owner methods that take a pointer or view are), so `Read`/`Write`/`Connect` go through `ADB_UNCHECKED` wrappers |
| same | `FileSpec` | owner | owns its path (`ConstString`s live forever) |
| same | `Timeout` | owner | a value (an optional duration) |

API notes are found per directory, walking up from the header, so one file per tree covers it. They are read only with
`-fapinotes`; other builds ignore them.

## `ADB_UNCHECKED` sites (19)

| Where | Why |
|---|---|
| `ReadFromConnection`, `WriteToConnection` | `Connection::Read`/`Write` take a raw buffer and a `Status *`; the wrappers pass one view's own `data()`/`size()` |
| `ConnectToAdb` | `Connection::Connect` takes a `Status *` |
| `ParseAdbLength` | keeps `sscanf("%x")`, so odd lengths parse exactly as before |
| `ErrorText` | `Status::AsCString` returns a raw pointer |
| `CommandString` | the public `Shell`/`ShellToFile` take `const char *` (kept: `PlatformAndroidTest` mocks them) |
| `ModificationTime` | `FileSystem::Instance()` is a global |
| `SingleDeviceError` | `createStringError` takes printf varargs |
| `WriteOutputFile` | `raw_fd_ostream` takes a `Twine` path and writes from a raw pointer |
| `AdbSyncService::PullFileImpl` (in `AdbClient.h`) | streams chunks into a `raw_fd_ostream` with a `FileRemover` |
| 10 logging blocks `ADB_UNCHECKED { Log *log = GetLog(...); LLDB_LOGF(...); }` | `GetLog` returns `Log *`, and `Log::Formatf` takes `StringRef`s and varargs. A block, not a helper, so `__func__` in the log stays the caller's |

## Compiler findings, ranked

| # | Kind | Finding | Sites | Repro |
|---|---|---|---|---|
| 1 | Hole through a trusted entry (no compiler bug, but nothing warns) | A `view` entry in API notes makes every member of the class usable as checked. `llvm::StringRef` and `ArrayRef` check `operator[]`, `substr` and `drop_front` with `assert` only, so in a build without assertions checked code reads out of bounds and is accepted. The docs say an `owner` entry promises bounds checks; for `view` they say nothing, and there is no way to mark single members (`operator[]`) as unchecked. The port's checked code does not rely on these (its `drop_front`/`take_front` are in bounds by construction, the one indexed table is a `std::string_view`), but the compiler does not prove that | every `StringRef` use in any checked lldb code | below |
| 2 | False refusal, blocks API notes for lldb | An owner class's method that takes a pointer or view is refused, with no way to vouch for one method. `Log::Formatf(StringRef file, StringRef function, const char *fmt, ...)`, `Connection::Connect(StringRef, Status *)` and `DataEncoder::AppendData(StringRef)` keep nothing, but all are refused. This is why logging is in 10 unchecked blocks | 8 in `AdbClient.cpp` before the wrappers | `Connection` in the port; any owner with `void f(std::string_view)` |
| 3 | False refusal in a library header | A system header's inline function that the checked file never calls is refused: `std::make_shared<Derived>(void *)` converted to `std::shared_ptr<Base>` with `enable_shared_from_this` ("a std::shared_ptr deleter or allocator that holds a reference, view or iterator"). `lldb/Utility/StructuredData.h` has two (`FromGeneric`, `FromKeyValue`), and `Status.h` includes it, so no Safe C++ file that uses `lldb_private::Status` can reach zero errors | 4 errors in every file that includes `Status.h` | below |
| 4 | Missing form | No API notes key for free functions. Only classes can be vouched for, so `GetLog`, `createStringError`, `inconvertibleErrorCode`, `llvm::sys::toTimeT` need a local `__unsafe` wrapper each | 4 functions | `GetLog` in the port |
| 5 | Over-strict | `std::string(c, n)` and `StringRef(v.data(), n)` with a length other than the same object's `size()` are refused; the port uses `StringRef(s).take_front(n)` instead, which is only safe because `take_front` asserts (finding 1) | 1 | `PushFileImpl` |
| 6 | Message | The "N function bodies with errors were not checked for ... lifetimes" note counts library header bodies (144 for a probe file whose own functions all were checked). A probe with a dangling `StringRef` next to the lldb headers was still caught, so the plugin's bodies are checked; the note reads as if they were not | every file | - |
| 7 | Rule cost | A non-null `unique_ptr` member must be set in the initializer list. For `AdbClient` that moves the `ConnectionFileDescriptor` construction (which logs on the `connection` channel) before the `AdbClient` construction log line | 2 constructors | - |

Finding 1 repro (accepted with the API notes on this branch, `-fsafe-cxx -fapinotes`; reads 100 bytes past the end
in a release build):

```cpp
#include "llvm/ADT/StringRef.h"
#include <string>
char IndexPastEnd(const std::string &s) {
  llvm::StringRef r = s;
  return r[r.size() + 100];
}
```

Finding 3 repro (refused with 2 errors; `lib.h` on an `-isystem` path, the function is never called):

```cpp
// lib.h
#include <memory>
namespace lib {
struct Object : std::enable_shared_from_this<Object> { virtual ~Object() = default; };
struct Generic : Object { explicit Generic(void *p) : p(p) {} void *p; };
struct Util {
  static std::shared_ptr<Object> FromGeneric(void *value) {
    return std::make_shared<Generic>(value);
  }
};
}
// main.cpp
#include <lib.h>
int main() { return 0; }
```

Also checked and fine: a printf format mismatch through a vouched class (`Status::FromErrorStringWithFormat("%s", 5)`)
is an error (`-Wformat` is an error under `-fsafe-cxx`), and lifetime errors are still found next to the lldb headers.

## What was not ported, and why

- `PlatformAndroid.cpp`: `PlatformAndroid` derives from `PlatformLinux` → `PlatformPOSIX` → `RemoteAwarePlatform` →
  `Platform`. Those headers are under `lldb/source/Plugins` (included with `-I`, so checked) and in `lldb/include`;
  they hold raw pointers, `std::recursive_mutex` monitors and fields without defaults. 251 of the 439 errors are in
  other plugins' headers (`TypeSystemClang.h` 126, `GDBRemoteCommunicationClient.h` 27, ...). Checking this file
  means porting lldb's platform base classes first. The plugin's own errors are mostly calls into those classes and
  `Args`, `ProcessInstanceInfo`, `ModuleSP`, `Target`, each of which would need an API notes entry or a wrapper.
- `PlatformAndroidRemoteGDBServer.cpp`: same reason, through `PlatformRemoteGDBServer` and the gdb-remote headers.
- In `AdbClient.cpp`, the unchecked parts are file output (`raw_fd_ostream`), logging and the `Connection` calls.

## Behaviour differences by construction

- Log order in the `AdbClient` constructors (finding 7).
- `Shell(nullptr, ...)` printed `(null)` in the command; it now is undefined (`std::string` from a null pointer). No
  caller passes null.
- `SetPortForwarding` with a socket name holding a NUL: kept as before (the name ends at the NUL).

## Not yet verified

lldb was not built. To run the plugin's unit tests (`AdbClientTest.cpp` and `PlatformAndroidTest.cpp` build into one
binary, `AdbClientTests`):

```sh
cmake -G Ninja -S llvm -B build-lldb -DCMAKE_BUILD_TYPE=Release -DLLVM_ENABLE_ASSERTIONS=ON \
  -DLLVM_ENABLE_PROJECTS="clang;lldb" -DLLDB_INCLUDE_TESTS=ON
ninja -C build-lldb AdbClientTests
./build-lldb/tools/lldb/unittests/Platform/Android/AdbClientTests
./build-lldb/tools/lldb/unittests/Platform/Android/AdbClientTests --gtest_filter='AdbClientTest.*'
./build-lldb/tools/lldb/unittests/Platform/Android/AdbClientTests --gtest_filter='PlatformAndroidTest.*'
```

Run them on `sc/main` and on this branch. Then check the Safe C++ part still compiles as plain C++ in that build. Bugs
1 and 2 need new tests (a fake adb server on a local `TCPSocket`): an empty `host:devices` reply under
`LLVM_ENABLE_ASSERTIONS` (aborts before `bdbe9cf0a3be`), and two `Shell` calls on one client where the server closes
after each reply (the second fails before `9eb18f8150c9`).

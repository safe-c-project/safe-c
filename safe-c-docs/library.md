# Library functions that are errors

> This page is for C. For C++ see the [Safe C++ guide](safe-cxx.md).

Safe C keeps the C library. The compiler knows what each function frees, keeps and returns; of 118 C99 functions, 98 are checked as
they are (`clang/utils/safe-c/libc/check.sh`). These are errors that say what to use instead. The table is made from the compiler's
own list.

A library in a system header can say what it frees in its declarations, and the compiler reads that before its own list. Two forms
work: GCC's `malloc(deallocator, index)`, which glibc's headers already use, and Clang's `ownership_returns` and `ownership_takes`:

```c
void conn_close(int flags, struct conn *c);
struct conn *conn_open(const char *host) __attribute__((malloc(conn_close, 2)));
```

What `conn_open` returns is an owner, and only `conn_close` may free it. Freeing it with something else is an error, and so is
`pclose` on what `fopen` returned.

<!-- generated:libc -->
Each is a compile error that says what to use (76 functions):

| Function | Why | Use instead |
|---|---|---|
| `gets` | has no size | `fgets` |
| `strcpy`, `stpcpy` | has no size | `strlcpy` |
| `strncpy`, `stpncpy` | may leave no terminator | `strlcpy` |
| `strcat`, `strncat` | has no size | `strlcat` |
| `sprintf`, `vsprintf` | has no size | `snprintf`, `vsnprintf` |
| `wcscpy` | has no size | `wcslcpy` |
| `gets` | writes a line of any length into the buffer it is given | `fgets(buffer, sizeof buffer, stdin)` |
| `strcpy`, `stpcpy` | writes a string of any length into the buffer it is given | `snprintf(buffer, sizeof buffer, \"%s\", s)` |
| `strcat` | writes a string of any length into the buffer it is given | `snprintf` at the end of what the buffer holds |
| `sprintf` | writes text of any length into the buffer it is given | `snprintf(buffer, sizeof buffer, ...)` |
| `vsprintf` | writes text of any length into the buffer it is given | `vsnprintf(buffer, sizeof buffer, ...)` |
| `strtok`, `strtok_r` | writes into the string and remembers it between calls | `str_before` and `str_after` (text.h), or `strcspn` for where each word ends |
| `strsep` | writes into the string and moves your pointer to it | `str_before` and `str_after` (text.h), or `strcspn` for where each part ends |
| `realpath` | writes a path of any length into the buffer it is given | `realpath(path, NULL)`, and free the result |
| `getwd` | writes a path of any length | `getcwd(buffer, sizeof buffer)` |
| `tmpnam`, `tempnam`, `mktemp` | names a file that another program may create first | `mkstemp` |
| `asctime` | writes into one buffer the whole program shares | `strftime` |
| `ctime` | writes into one buffer the whole program shares | `localtime_r` and `strftime` |
| `localtime` | returns one struct the whole program shares | `localtime_r` |
| `setlocale` | changes the locale every thread is using | a small function marked `__unsafe` that sets it before threads start; `setlocale(category, NULL)` reads it |
| `setlogmask` | changes the log mask every thread uses | a small function marked `__unsafe` that sets it before threads start |
| `mbtowc` | keeps a conversion state the whole program shares | `mbrtowc` with a state of your own |
| `mblen` | keeps a conversion state the whole program shares | `mbrlen` with a state of your own |
| `wctomb` | keeps a conversion state the whole program shares | `wcrtomb` with a state of your own |
| `rand` | uses one generator the whole program shares | `rand_r`, or `arc4random` |
| `srand` | seeds one generator the whole program shares | `rand_r`, or `arc4random` |
| `random` | uses one generator the whole program shares | `arc4random` |
| `srandom`, `sranddev` | seeds one generator the whole program shares | `arc4random` |
| `drand48` | uses one generator the whole program shares | `erand48` with a state of your own |
| `lrand48` | uses one generator the whole program shares | `nrand48` with a state of your own |
| `mrand48` | uses one generator the whole program shares | `jrand48` with a state of your own |
| `srand48` | seeds one generator the whole program shares | `erand48` with a state of your own |
| `lgamma` | writes 'signgam', which the whole program shares | `lgamma_r` |
| `lgammaf` | writes 'signgam', which the whole program shares | `lgammaf_r` |
| `lgammal` | writes 'signgam', which the whole program shares | `lgammal_r` |
| `hcreate` | makes the one hash table the whole program shares | a map of your own (map.h) |
| `hsearch` | uses the one hash table the whole program shares | a map of your own (map.h) |
| `hdestroy` | frees the one hash table the whole program shares | a map of your own (map.h) |
| `gmtime` | returns one struct the whole program shares | `gmtime_r` |
| `asctime_r` | writes a string of any length | `strftime` |
| `ctime_r` | writes a string of any length | `localtime_r` and `strftime` |
| `putenv` | keeps the string it is given | a small function marked `__unsafe` that calls `setenv`, before any `getenv` |
| `setenv`, `unsetenv` | may free what 'getenv' returned | a small function marked `__unsafe` that calls it, before any `getenv` |
| `strxfrm` | returns a length that may be more than it wrote | `strcoll` |
| `setbuf` | does not know how big the buffer is | the buffer the stream has |
| `setvbuf`, `setbuffer` | keeps the buffer it is given | the buffer the stream has |
| `gethostbyname` | returns memory the next call changes | a small function marked `__unsafe` that calls `getaddrinfo` |
| `gethostbyaddr` | returns memory the next call changes | a small function marked `__unsafe` that calls `getnameinfo` |
| `inet_ntoa` | returns memory the next call changes | a small function marked `__unsafe` that calls `inet_ntop` |
| `getlogin` | returns memory the next call changes | `getlogin_r` |
| `ttyname` | returns memory the next call changes | `ttyname_r` |
| `ptsname` | returns memory the next call changes | `ptsname_r` |
| `swab` | reads and writes a length it cannot check | a loop |
| `valloc` | returns memory that is not zeroed | `calloc` |
| `memccpy` | returns a pointer past what it wrote | a loop |
| `vfork` | shares the parent's memory | a small function marked `__unsafe` that calls `posix_spawn` |
| `brk`, `sbrk` | takes memory away from under 'malloc' | `malloc` |
| `freopen` | closes its stream even when it fails | `fclose` and `fopen` |
| `localeconv` | returns memory the next call changes | a small function marked `__unsafe` that copies what you need |
| `setjmp`, `longjmp` | goes back past frees and checks | a result that says what failed |
| `atoi`, `atol` | is undefined for a number too big | `strtol` |
| `atoll` | is undefined for a number too big | `strtoll` |
<!-- end generated:libc -->

Where C has no safe way to do something, [safe-c-std](../safe-c-std) has a small header for it.

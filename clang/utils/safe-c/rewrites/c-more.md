## Patterns that work well

| Instead of | Write |
|---|---|
| a `*_free` function that might miss a field | `_Empties` on its parameter: the compiler checks it leaves every owning field empty |
| a pointer per node, freed one by one | one array of nodes (`VEC`) and indexes into it |
| `char *` with a length somewhere else | `struct str` to look at text, `struct text` to own it |
| setting a pointer and then its length | `_Set(p, n, new_p, new_n)`, both at once |
| `p = realloc(p, n)`, which loses the block if it fails | `q = realloc(p, n); if (!q) { free(p); return -1; }`, then use `q` |
| `sizeof(p)` for the size of a stored pointer | `sizeof(int *)`: a local `p` also holds its bounds |
| `__counted_by(m->h * m->w)` on a parameter or result | a `_View` struct that holds the pointer and its count together |
| a union and a comment saying which member | `_Tagged_by(kind)`, and `_When(...)` on each member |
| a pointer that may be null, and hoping | `_Nullable`: the compiler makes you check |
| a parameter you only read | `const`: nothing it points to changes in the call |
| returning `int` and hoping it is checked | the same `int` with `__attribute__((warn_unused_result))`: dropping it is an error |

[Seven programs](../safe-c-std/programs) are written this way.

## Refused C functions

Safe C keeps the C standard library: you call `malloc`, `printf` and the rest as before. The compiler has a contract for what each function frees, keeps and returns; of 118 C99 functions, 85 are checked as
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
Each is a compile error that says what to use (103 functions):

| Function | Why | Use instead |
|---|---|---|
| `strncpy`, `stpncpy` | may not leave a terminator | `strlcpy` |
| `strncat` | doesn't take a size | `strlcat` |
| `wcscpy` | doesn't take a size | `wcslcpy` |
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
| `accept` | writes an address as long as '*len' says, past the end of a 'struct sockaddr' | `accept(s, NULL, NULL)`, or a small function annotated `__unsafe` that passes a `struct sockaddr_storage` and its size |
| `accept4` | writes an address as long as '*len' says, past the end of a 'struct sockaddr' | NULL for the address and its length, or a small function annotated `__unsafe` that passes a `struct sockaddr_storage` and its size |
| `recvfrom` | writes an address as long as '*len' says, past the end of a 'struct sockaddr' | `recv`, or a small function annotated `__unsafe` that passes a `struct sockaddr_storage` and its size |
| `ctime` | writes into one buffer the whole program shares | `localtime_r` and `strftime` |
| `localtime` | returns one struct the whole program shares | `localtime_r` |
| `setlocale` | changes the locale every thread is using | a small function annotated `__unsafe` that sets it before threads start; `setlocale(category, NULL)` reads it |
| `setlogmask` | changes the log mask every thread uses | a small function annotated `__unsafe` that sets it before threads start |
| `mbtowc` | keeps a conversion state the whole program shares | `mbrtowc` with a state of your own |
| `mblen` | keeps a conversion state the whole program shares | `mbrlen` with a state of your own |
| `wctomb` | keeps a conversion state the whole program shares | `wcrtomb` with a state of your own |
| `rand` | uses one generator the whole program shares | `rand_r`, or `arc4random` |
| `srand` | seeds one generator the whole program shares | `rand_r`, or `arc4random` |
| `random` | uses one generator the whole program shares | `arc4random` |
| `srandom`, `sranddev`, `srandomdev` | seeds one generator the whole program shares | `arc4random` |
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
| `setusershell` | frees and reads the one list of shells the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endusershell` | frees the one list of shells the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `setttyent` | changes the one open tty file the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endttyent` | closes the one open tty file the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `ttyslot` | reads the one open tty file the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `setfsent` | changes the one open fstab file the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endfsent` | closes the one open fstab file the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `setpwent` | rewinds the one user list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endpwent` | closes the one user list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `setgrent` | rewinds the one group list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endgrent` | closes the one group list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `sethostent` | rewinds the one host list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endhostent` | closes the one host list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `setnetent` | rewinds the one network list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endnetent` | closes the one network list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `setprotoent` | rewinds the one protocol list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endprotoent` | closes the one protocol list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `setservent` | rewinds the one service list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endservent` | closes the one service list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `setutxent` | rewinds the one login record file the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endutxent` | closes the one login record file the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `setnetgrent` | rewinds the one network group list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `endnetgrent` | closes the one network group list the whole program shares | a small function annotated `__unsafe` that only one thread calls |
| `res_init` | changes the one resolver state the whole program shares | a small function annotated `__unsafe` that calls it before threads start |
| `asctime_r` | writes a string of any length | `strftime` |
| `ctime_r` | writes a string of any length | `localtime_r` and `strftime` |
| `putenv` | keeps the string it is given | a small function annotated `__unsafe` that calls `setenv`, before any `getenv` |
| `setenv`, `unsetenv` | may free what 'getenv' returned | a small function annotated `__unsafe` that calls it, before any `getenv` |
| `strxfrm` | returns a length that may be more than it wrote | `strcoll` |
| `setbuf` | does not know how big the buffer is | the buffer the stream has |
| `setvbuf`, `setbuffer` | keeps the buffer it is given | the buffer the stream has |
| `gethostbyname` | returns memory the next call changes | a small function annotated `__unsafe` that calls `getaddrinfo` |
| `gethostbyaddr` | returns memory the next call changes | a small function annotated `__unsafe` that calls `getnameinfo` |
| `inet_ntoa` | returns memory the next call changes | a small function annotated `__unsafe` that calls `inet_ntop` |
| `getlogin` | returns memory the next call changes | `getlogin_r` |
| `ttyname` | returns memory the next call changes | `ttyname_r` |
| `ptsname` | returns memory the next call changes | `ptsname_r` |
| `swab` | reads and writes a length it cannot check | a loop |
| `valloc` | returns memory that is not zeroed | `calloc` |
| `memccpy` | returns a pointer past what it wrote | a loop |
| `vfork` | shares the parent's memory | a small function annotated `__unsafe` that calls `posix_spawn` |
| `brk`, `sbrk` | takes memory away from under 'malloc' | `malloc` |
| `freopen` | closes its stream even when it fails | `fclose` and `fopen` |
| `localeconv` | returns memory the next call changes | a small function annotated `__unsafe` that copies what you need |
| `setjmp`, `longjmp` | goes back past frees and checks | a result that says what failed |
| `div`, `ldiv`, `lldiv`, `imaxdiv` | is undefined when the divisor is 0 | `/` and `%` |
| `wmemcpy` | is undefined when the two blocks overlap | `wmemmove` |
| `atoi`, `atol` | is undefined for a number too big | `strtol` |
| `atoll` | is undefined for a number too big | `strtoll` |
<!-- end generated:libc -->

### Headers for what C can't do safely

They are in [safe-c-std](../safe-c-std). Four have unsafe code inside: `arena.h`, `mutex.h`, `net.h`
and `thread.h`.

| Header | For | Instead of |
|---|---|---|
| [`text.h`](../safe-c-std/text.h) | split, trim, compare, whole and decimal numbers, lines | `strtok`, `strchr`, `atoi`, `strtod`, `getline` |
| [`vec.h`](../safe-c-std/vec.h) | a growing array, of plain data or of owners (`VEC_OWNED`) | `realloc` by hand |
| [`map.h`](../safe-c-std/map.h) | text to plain data | hash tables by hand |
| [`file.h`](../safe-c-std/file.h) | read a whole file; replace one all at once | `fread` loops, half-written files |
| [`args.h`](../safe-c-std/args.h) | options in `argv` | indexing `argv` |
| [`json.h`](../safe-c-std/json.h) | JSON, kept by index | trees of pointers |
| [`pool.h`](../safe-c-std/pool.h) | handles that know when they are stale | pointers between nodes of a graph |
| [`arena.h`](../safe-c-std/arena.h) | blocks that stay put and are all freed together | one `malloc` per tree node |
| [`thread.h`](../safe-c-std/thread.h) | spawn and join; `struct mutex` is in [`mutex.h`](../safe-c-std/mutex.h) | `pthread_create` with a `void *` |
| [`net.h`](../safe-c-std/net.h) | sockets and addresses | casting `struct sockaddr *` |
| [`result.h`](../safe-c-std/result.h) | Rust-style results | an `int` code and an out-pointer |

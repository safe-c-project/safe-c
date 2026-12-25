# Replaying real bugs (2026-11-25)

Magma v1.2 is a fuzzing benchmark of real bugs in real C libraries, each as a patch. From its 80 patches for libpng, libtiff, libsndfile, lua,
sqlite3 and libxml2, the first 20 by sha1 of the patch's path, fixed before any was read. 3 are not memory bugs (XML003 reads external files,
TIF014 uses too much memory, SQL012 is a logic error).

The other 17: **3 rejected at compile time** (PNG007 and TIF004, null; XML002, type confusion; each with a fixed version that compiles and runs), **14 stopped at run time**, each with a good input
that runs. 0 missed. `run.sh` checks it.

What this does not show:
- They are hand-written reductions, a few lines each, not the libraries. Whoever wrote them knew the bug.
- Buffers are annotated with the size the original allocates. A port that annotates the wrong size is not protected by it.
- None of the 17 is a use after free or double free, so it says nothing about ownership.
- Stopped means the program traps: an attacker gets a crash, not memory.

## Use after free

`uaf.txt` (also run by `run.sh`): the 4 bugs whose CVE is described as a use after free, among the 110 of Magma's bugs with CVE numbers in the C libraries (libpng, libtiff,
libsndfile, libxml2, lua, sqlite3, openssl, php). PNG002 (CVE-2019-7317), SSL002 (CVE-2016-6309, two ways), XML012 (CVE-2016-1836), XML013
(CVE-2016-1837). **4 of 4 rejected at compile time**, and the fixed version of each is accepted and runs. PNG002 holds the freed pointer in a local, where
libpng reads it again from the struct. The same limits as above: reductions by hand.

## The rest of Magma's CVEs in C

`magma.txt` (also run by `run.sh`): the other bugs with a CVE number in Magma's C libraries (libpng, libtiff, libsndfile,
libxml2, lua, sqlite3, openssl, php). The rule was fixed before any patch was read: all 91 that are not in `all.txt` or `uaf.txt`.
11 are not memory bugs and 6 were not reduced; [the notes](../../../../safe-c-notes/cve-magma.md) give the reason for each.
The other 74 bugs are 75 programs (SSL014 has two): **19 rejected at compile time, 56 stopped at run time, 0 missed.**

`run.sh` checks each program:
- The bad version is refused with the code, or stopped in the function, that `magma-expect.txt` names.
- The fixed version (`-DGOOD`) compiles and exits 0. It is given the same bad input.
- As plain C (`plain.h` defines the annotations away), ASan or UBSan reports the bad version and not the fixed one.

What this does not show, besides the limits above:
- 8 of the 19 rejections don't tell the bug from its fix: the library's own fix (`-DUPSTREAM=1`) is refused with the same
  code. SSL014, SQL016 and SQL020 are refused for a union or a pointer field that Safe C does not allow at all. SSL011, SSL013,
  SQL005, SQL007 and TIF011 are refused for a null test that Safe C wants and the library left out. PHP001's own fix is refused too, for its
  use of `memchr`. The fixed version in the file is what a port has to write instead.
- Where the patch does not show the bad access (it is in ICU, or in a later step), the program has the nearest access that follows
  from it. The notes list these.
- Both versions have the null tests a port needs for memory from `calloc`. The libraries don't always have them.

## nginx

[nginx/](nginx/README.md) (also run by `run.sh`): ten memory bugs fixed in nginx in November and December 2026, each as a
plain C reduction, a Safe C port and the port with the upstream fix. 5 refused at compile time, 3 stopped at run time,
1 not caught but harmless (the memory it would send is zeroed), 1 not caught (a use after free reached through an
OpenSSL callback's `void *`). Most are use after free of nginx's pools, which a port cannot keep as they are: see
"The pool" there.

# Can FTLC build the triplets kernel?

<!-- Codacy requires a title (MD041) but supplies an empty heading list
     for MD043. Keep the title and section headings for navigation. -->
<!-- markdownlint-disable-file MD043 -->

**Yes for a static test program. The shipped shared library still needs GCC or Clang.**
FTLC 0.4.28 compiled all four C translation units and ran the same checks on native
AArch64 Linux and emulated x86-64 Linux. The shared link failed by design. This
experiment found no miscompilation in the paths exercised. It cannot establish
general compiler quality, provenance, performance or suitability for other targets.

## Requirements and timeline

All times are UTC on 2026-12-27. The numbered steps give the execution order.
The [issue](issues-35.json) opened at 19:04:51 and the [draft](pr.json) at 19:07:55.
The adjacent JSON lists record the empty issue comments, sub-issues, PR conversation,
inline comments and reviews at intake. The scope is the repository's C build
on Linux, including its test driver. The Visual Studio C++ tests provided the
expected four-link behavior in DeepCreateUpdateDeleteLinkTest.

1. **Establish conventional builds and correct defects first.** At base 621da67,
   forced GCC and Clang builds both printed success ([GCC](before-gcc.log),
   [Clang](before-clang.log)). Reproduce in a disposable directory with
   `make -B CC=clang && bash run.sh` inside Platform.Data.Triplets.Kernel.
   The following failures explain why that output alone was insufficient.
2. **Check the corrected sources.** Commit 3fa01c1 adds the regression checks.
   [GCC](gcc.log), [Clang](clang.log) and [Clang with DEBUG and UBSan](debug.log)
   passed before the FTLC comparison. Each check uses a fresh working directory.
3. **Try the same code with FTLC and isolate failures.** See the matrix and
   emulation controls below. [Tool versions and verified release hashes](tools.log)
   identify the inputs. The native run removes the emulator as a confounder.
4. **Report reproducible upstream gaps.** The failure reduces to one function
   without headers or kernel dependencies. [FTLC issue 669](https://github.com/rysana-os/ftlc/issues/669)
   includes workarounds and a code and interoperability test plan. The
   [submitted text](upstream.txt) is archived here.
5. **Preserve evidence and diagnostic paths in one PR.** This directory holds
   the input snapshots, build and run logs, reductions, research links and
   analysis. The experimental runner prints its commands. The kernel's existing
   DEBUG switch traces opening, mapping, sizes, teardown and error codes.
   Normal builds leave this off.

## Defects and verification

- Create a directory called db.links before running the original test. Opening
  it for writing fails. The test ignored OpenLinks and accessed unmapped state
  ([exit 139](open-before.log)). The harness now requires exit 1 and a diagnostic
  naming OpenLinks before proceeding with a writable database. Checks stay
  enabled under NDEBUG. The test verifies creation, update, persisted lookup
  after reopening, and an empty store after one cascading delete. The original
  second deletion used an already freed index and could mask a broken cascade.
- The new clock check against the old kernel [failed](timestamp-before.log).
  Unix [time(2)](https://man7.org/linux/man-pages/man2/time.2.html) returns
  seconds. The old calculation added them to a microsecond offset and multiplied
  by ten. [FILETIME](https://learn.microsoft.com/en-us/windows/win32/api/minwinbase/ns-minwinbase-filetime)
  uses 100 ns ticks from 1601. Add 11,644,473,600 seconds first, then multiply
  by 10,000,000. This fixes all Unix callers of GetTimestamp and retains the
  monotonic increment for ties. Existing stored values are unchanged.
- Clang flagged empty C parameter lists. Explicit void prototypes now agree
  across headers and definitions. The error macro converts platform error
  codes to the type required by PRId64. The debug run treats warnings as errors.
  The Makefile previously tracked only Link.c and Link.h. It now tracks the
  implementation and headers and rebuilds the test separately. Force a rebuild
  when changing compilers because Make does not track command-line variables.

## Reproduce from the repository root

Use an executable from the [0.4.28 release](https://github.com/rysana-os/ftlc/releases/tag/0.4.28).
Verify it against the [pinned checksums](https://github.com/rysana-os/ftlc/blob/17864652475cad8da4daf2b5b71571fd75eecd27/checksums.txt)
and put it on PATH as ftlc.

```sh
cd Platform.Data.Triplets.Kernel
make -B check CC=gcc
make -B check CC=clang
flags="-O1 -std=c99 -fPIC -Wall -Wextra -Werror -DDEBUG"
make -B check CC=clang \
  OPTS="$flags -fsanitize=undefined -fno-sanitize-recover=all"
cd ..
bash experiments/ftlc.sh
# Expected failure at the shared link
make -B -C Platform.Data.Triplets.Kernel CC='ftlc -j 1'
```

| Build or check | Native AArch64 | Emulated x86-64 |
| --- | --- | --- |
| Separate -c for Timestamp, Link, PersistentMemoryManager and test, then static link and run | [Pass](native.log) | [Pass](x64.log) |
| All four sources, static -O0 and -O3, run both | [Both pass](native.log) | [Both pass](x64.log) |
| Makefile library, -fPIC then -shared | [Rejected](native-make.log) | [Rejected](ftlc-make.log) |

The [driver](https://github.com/rysana-os/ftlc/blob/17864652475cad8da4daf2b5b71571fd75eecd27/src/driver/main.cpp#L1213-L1215)
explicitly rejects -shared. [FTLC objects](https://github.com/rysana-os/ftlc/blob/17864652475cad8da4daf2b5b71571fd75eecd27/docs/command-line.md#output)
package sources and definitions for FTLC. A successful -c alone proves little,
so the script links and runs those objects too. The [minimal control](shared.log)
shows GCC producing a shared ELF file. Keep GCC or Clang for library consumers.
[Existing native ABI work](https://github.com/rysana-os/ftlc/issues/384) explores
a possible basis for PIC and system linking. A separately compiled caller should
verify exported functions before adopting any future implementation.

### Emulation controls

The x64 release's Haswell check failed under the host's transparent emulation.
Explicit x86 QEMU 7.2.22 with -cpu max ran the compiler, but nested emulation
shifted argv by one entry ([initial Make](emulated-make.log), [initial script](emulated-first.log),
[flag reduction](reduce.log), [retry](retry.log)). [The argv probe](argv.log)
shows the first user argument becoming argv[0] only with that extra emulator.
The GCC binary was AArch64 and unsuitable as an x64 control. Native ARM FTLC
and the directly launched x64 probe both preserved arguments. The precise
emulator layer responsible remains uncertain. To trace it, compare
`experiments/argv.c` directly and under QEMU with `-strace` and inspect argv[0].
On this setup only, supplying an extra program name restored the arguments.
Use `bash experiments/ftlc.sh qemu-x86_64-static -cpu max /path/to/ftlc ftlc -march=x86-64`
to repeat the [first static checks](ftlc.log) and the full matrix here.
The generated x64 programs ran through transparent emulation. Prefer the
[native ARM release](https://github.com/rysana-os/ftlc/blob/17864652475cad8da4daf2b5b71571fd75eecd27/docs/targets/a64-linux.md)
on ARM hosts.

## CI boundary

The [initial auto-merge run](run-initial.json) stopped at startup at 19:07:58.
GitHub returned [no job log](auto-merge-52157307480.log) or check runs.
The [annotation](annotation.txt) identifies the public repository policy
restricting pull_request_target. This workflow runs from the base branch.
A maintainer can review the linked policy or migrate the Dependabot workflow
to a supported trigger. No repository security policy was changed. The workflow
does not build C. For future CI consider [these practices](https://github.com/link-assistant/hive-mind/blob/main/docs/CI-CD-BEST-PRACTICES.md)
and the commands above.

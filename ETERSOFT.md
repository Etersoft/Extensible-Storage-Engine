# Etersoft fork of the Extensible Storage Engine

This is `microsoft/Extensible-Storage-Engine` brought up to date. Upstream has
been idle for years and its open pull requests stay unmerged, so this fork:

- takes the open upstream pull requests in;
- fixes the engine sources to build with current compilers: MSVC 2022, clang
  and GCC (MinGW-w64) for Windows targets (x86 and x64), with the stricter
  C++ checks that clang and GCC apply, see "Compilers" below;
- fixes the bugs found on the way.

Upstream `main` is still followed: `master` is upstream `main` with the pull
requests and our changes on top, kept as a linear series of commits and
rebased onto every new upstream `main`.

## Pull requests taken in

| Pull request | Notes |
|--------------|-------|
| [#59](https://github.com/microsoft/Extensible-Storage-Engine/pull/59) Sync through 2022/11/18 17:00 - Pre-unix-gcr1 | needed fixes for clang and for the 32-bit pointer-sized types |
| [#60](https://github.com/microsoft/Extensible-Storage-Engine/pull/60) Fix assorted correctness bugs found via a code-review sweep | |
| [#13](https://github.com/microsoft/Extensible-Storage-Engine/pull/13) Reimplement CSemaphore using WaitOnAddress() | taken as one commit (the branch merges an old `main`); the semaphore was not fair, see below |

## The semaphore of #13

The new semaphore is fast because a context that finds a count available
takes it at once, before the woken waiter can: a context that releases and
acquires in a loop starved the waiter, and the `CSemaphoreFairnessTest` of the
pull request failed (3 acquires against 2801). Here a context still takes an
available count at once, but not while a waiter is starving: one that has
waited 10 ms or longer, or that was woken and found the count taken twice.
The time alone is not enough with a 1 ms timer resolution, where the other
thread of the test holds the count for 1 ms and still took it 10 times as
often. The fairness test passes and the speed stays, measured with
`jet_concurrent_write_stall` from the pull request (x64 Release, write
sequences in 3 seconds, the mean of runs one after another on one GitHub
runner):

| Threads | upstream `main` | `master` |
|---------|-----------------|----------|
| 1 | 12.8k | 12.4k |
| 2 | 21.3k | 21.4k |
| 3 | 14.4k | 29.2k |
| 4 | 12.5k | 29.1k |
| 5–8 | 1.8–3.6k | 26.4–29.6k |

The bound on the time alone gives about the same. A context that always left
the count to the waiters was fair but fell to 1–5k with 5 threads and more.

## Compilers

| Compiler | Targets | How it is built |
|----------|---------|-----------------|
| MSVC 2022 | x64 | CMake, on every push |
| clang-cl | x64 | CMake, on every push |
| clang and `winegcc` | x86, x64 | clang compiles the sources, `winegcc` links the library, against the Wine headers |
| GCC 14 (MinGW-w64) and `winegcc` | x86, x64 | GCC compiles the sources, `winegcc` links the library, against the Wine headers |

The CMake files do not support GCC for Windows yet, and the sources do not
build with the headers of MinGW-w64 yet.

The GCC build targets Wine. It implements `__try` and `__except` with
`__TRY` and `__EXCEPT_CTX` from `wine/exception.h` and links with
`winecrt0`. On x64 the handler relies on Wine's support for the exception
chain in the TEB. See `dev/ese/published/inc/os/gccexcept.hxx` for the
limitations of the guarded block.

GCC rejects jumps past the initialization of a local variable. We use
blocks to keep the target labels outside the scope of these variables.

## Building and testing

The build needs Visual Studio 2022 with the C++ workload and CMake, the
Windows SDK, whose `mc.exe` has to be in `PATH`, and Perl (Strawberry Perl
works), see `BUILDING.md`. x64 with MSVC:

```
cmake -B build -G "Visual Studio 17 2022" -A x64 -T host=x64
cmake --build build --config Release
```

With clang-cl, which comes with the "C++ Clang tools for Windows" component
of Visual Studio, only the toolset differs:

```
cmake -B build -G "Visual Studio 17 2022" -A x64 -T ClangCL,host=x64
cmake --build build --config Release
```

The programs and the libraries are in `build/bin/Release`.

`.github/workflows/build.yml` builds x64 Debug and Release with MSVC and with
clang-cl, and upstream `main` with MSVC side by side to tell new failures from
the existing ones, and runs the unit test programs of ESE with
`.github/run-unit-tests.ps1`; a failed program is run again under `cdb` to
show the stack. Upstream does not build for Win32 with MSVC, so there is no
Win32 build.

The unit tests pass in Debug and Release with both MSVC and clang-cl.
In Debug, `OSLayerNewCanTrackAllocLine` expects the test runner to enable
allocation tracking before `oslayerunit.exe` starts. CI sets `Mem Check` to
the string `1` for `oslayerunit.exe` only. To reproduce this locally, run
the following command in an elevated PowerShell prompt. The setting
persists across runs.

```powershell
reg.exe add 'HKLM\SOFTWARE\Microsoft\ESE\Process\oslayerunit\DEBUG' /v 'Mem Check' /t REG_SZ /d 1 /f
```

With MSVC in Debug, upstream `main` fails `FRBSCheckForDbConsistency.Test`
in `embeddedunittest`. The first check reads four uninitialized signatures.
This fork resets them before the check.

clang optimizes on what the C++ standard leaves undefined where MSVC in
practice does not, so the clang-cl build found engine bugs that MSVC hides:
a signed overflow in the resource quota, a sort ID used out of its scope
when an index is added to the catalog, the uninitialized creation time of
the snapshot cleaner. The OS layer replaces the operators new and delete,
and with clang they are defined once, in `memory.cxx`, not inline in
`memory.hxx`: clang inlines them where it can, so the program mixed them
with the ones of the C runtime.

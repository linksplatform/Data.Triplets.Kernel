FTLC 0.4.28 on Linux accepts all four C translation units of [Data.Triplets.Kernel](https://github.com/linksplatform/Data.Triplets.Kernel/pull/36) and runs our tests when linked statically at both -O0 and -O3. The remaining obstacle to shipping the library for other consumers is producing an ELF shared object. This is a feature request for the documented static-only model, related to the native ABI work in #384.

### Minimal reproduction on a64-linux

```sh
printf 'int answer(void) { return 42; }\n' > answer.c
ftlc -fPIC -c answer.c -o answer.o
ftlc -shared answer.o -o libanswer.so
```

The first step warns that -fPIC has no effect. The link reports “FTLC does not support shared libraries (it writes static executables)”. The full Makefile reaches the same check on x64-linux under emulation.

### Workarounds

For a library, use gcc -fPIC -shared answer.c -o libanswer.so (verified). For standalone tests, compile all implementation files and the test main in one FTLC invocation.

### Suggested implementation and test

Add an opt-in Linux C shared output mode at the -shared check in src/driver/main.cpp. Start with platform ABI exports, PIC relocations and a system linker producing ET_DYN without executable startup or a main requirement. Until supported, keep the explicit diagnostic. Verify with a separately GCC-built caller checking answer() == 42, then cover runtime calls and callbacks across the library boundary.

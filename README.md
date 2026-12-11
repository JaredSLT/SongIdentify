# SongIdentify

SongIdentify is a GPL-3 C99 library and JSON command-line tool.

Chromaprint stays in the external `fpcalc` program. This skeleton does not call `fpcalc` yet.

## Configure, build, and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`build/songidentify` with no arguments writes a usage line to stderr and exits 2.

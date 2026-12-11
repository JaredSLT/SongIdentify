# SongIdentify

SongIdentify is a GPL-3 C99 library and JSON command-line tool.

Chromaprint stays in the external `fpcalc` program. PCM for the later peak and hum engines is decoded with `ffmpeg`, not libavcodec.

## fingerprint

`songidentify fingerprint <file>` runs `fpcalc` on the file. On success it prints one JSON object: `engine` is `chroma`, `ok` is true, `duration_sec` is the integer `fpcalc` printed (including 0), `fingerprint` is the compressed Chromaprint string, and `path` is the file argument. Other strings are null and `score` is null. On failure the reason goes to stderr, stdout has no JSON object, and the exit status is non-zero.

`FPCALC` is the fpcalc program. When it is unset or empty, `fpcalc` is taken from `PATH`.

`FFMPEG` is the ffmpeg program used to decode mono 16-bit PCM at 11025 Hz. When it is unset or empty, `ffmpeg` is taken from `PATH`.

Both programs are executed directly, with no shell, and a 30 second timeout. `fpcalc` is invoked as the program plus the path only, and its default text (not `-json` or `-raw`) is parsed.

## Configure, build, and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`build/songidentify` with no arguments writes a usage line to stderr and exits 2.

# Native asset library

The C99 STM reader is the first shared runtime component. It uses no Python,
heap allocation, graphics API or game-specific host service. Input is borrowed
and immutable; the caller supplies a palette-index output buffer. Views must
be produced by `messiah_stm_open`, kept unmodified, and not outlive their data.
On failure, decoding may have partially written the output; discard it.

The reader checks header/table layout, nonempty dimensions, a 16,777,216 pixel
limit, strictly ordered offsets and bounded literal/repeated runs. All scalar
fields are decoded explicitly as little-endian; no packed struct casts or
unaligned host loads are used. Palette bytes remain in the borrowed input.

## Build and test on Linux

```sh
cmake -S . -B build/native-host -DCMAKE_C_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build build/native-host
ctest --test-dir build/native-host --output-on-failure
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/stm.c -o build/native-host/libstm-compare.so
python3 tools/check_native_stm.py build/native-host/libstm-compare.so media/extracted/app/pc/3dxprj > artifacts/native-stm-comparison-new.json
```

The small shared library is only a host differential-test bridge. The standalone
C test uses AddressSanitizer and UndefinedBehaviorSanitizer in the above build;
it covers valid runs, every truncation of a synthetic input, output capacity,
frame bounds, overflowing output and oversized header counts. The Python corpus
comparison runs the unsanitized bridge and compares every decoded pixel byte.
The synthetic test keeps assertions active even for Release builds.

## OpenOrbis cross compilation

```sh
cmake -S . -B build/native-ps4 -DCMAKE_TOOLCHAIN_FILE=cmake/openorbis.cmake
cmake --build build/native-ps4
```

`OO_PS4_TOOLCHAIN` can override the default SDK path. This produces
`build/native-ps4/libmessiah_assets.a`, targeting x86_64-pc-freebsd12-elf and
btver2. It is an asset library, not an executable, package or tested console
program. No PS4 loader, graphics backend or game runtime is linked yet.

Verified locally: 67 STM files, 26,485 frames, every native output byte equal
to the Python reference. Report: `artifacts/native-stm-comparison.json`.
The sanitized host test and OpenOrbis archive build both passed.

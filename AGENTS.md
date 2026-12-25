# BSDL agent guide

## Project

C++17 BSDF library for OSL and other renderers. `core/` contains public headers and LUT generators; `bsdltool/` is the optional renderer/PNG tool; `testsuite/` contains CTest image regressions. The installable consumer target is `BSDL::BSDL`.

## Build and test

Requirements: CMake >= 3.23, C++17, Imath. zlib is needed only for tools/tests.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Or run `./build.sh --test`; use `./build.sh --test '^metal$'` for a subset.

Core-only consumer build:

```sh
cmake -S . -B build -DBSDL_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build --parallel
cmake --install build --prefix /desired/prefix
```

Consumers use `find_package(BSDL 0.2 CONFIG REQUIRED)` and link `BSDL::BSDL`.

## Development rules

- Keep changes focused; run `python3 clang-format.py --assert` and `git diff --check`.
- CI covers Linux, macOS, and Windows/MSVC. Do not claim Windows verification without running it.
- Never update image references merely to make a test pass; investigate differences first. Reference updates are deliberate via `./build.sh --test PATTERN --update`.
- Versions use `MAJOR.MINOR`; tags are signed, immutable `vMAJOR.MINOR`. Update `project()`, `CHANGES.md`, and examples before tagging. Never move a published tag.
- Follow OSL contribution policy: human review, DCO sign-off (`git commit -s`), and `Assisted-by: <TOOL> / <MODEL>` when AI materially contributes. Do not push, merge, or tag unless explicitly asked.

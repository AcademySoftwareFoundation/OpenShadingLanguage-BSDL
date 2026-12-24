<!-- SPDX-License-Identifier: CC-BY-4.0 -->
<!-- Copyright Contributors to the Open Shading Language Project. -->

BSDL Release Notes
==================

Release 0.2 (December 24, 2026) -- compared to 0.1
--------------------------------------------------

### Build and platform fixes

- Fix spectral lookup-table generator builds with MSVC by using `_stricmp` on
  Windows and `strcasecmp` on other platforms when parsing gamut names.
- Add the generator's missing direct standard-library includes.
- Make creation of the optional `compile_commands.json` symbolic link
  nonfatal on systems, such as Windows without Developer Mode, where symbolic
  links are unavailable.
- Add Windows to the CI matrix, building and testing with MSVC and
  vcpkg-provided Imath and zlib alongside the existing Linux and macOS jobs.

Release 0.1 (December 23, 2026) -- first standalone release
------------------------------------------------------------

BSDL 0.1 is the first tagged release of the standalone BSDL repository. BSDL
is a production, GPU-friendly bidirectional scattering distribution function
library originally open sourced by Sony Pictures Imageworks. It is a companion
project to Open Shading Language (OSL).

### Library and public API

- Provides C++17 header-based BSDF lobe implementations for physically based
  shading, including diffuse, microfacet, dielectric, thin-film, sheen, toon,
  hair, and MaterialX models.
- Includes SPI and MaterialX lobe families, spectral support, thin-film
  utilities, sampling helpers, and static virtual dispatch support.
- Builds generated microfacet lookup tables and Jakob-Hanika ACEScg spectral
  data as part of the CMake build.
- Exports the installable `BSDL::BSDL` CMake target, including its public
  headers, generated headers, Imath dependency, and spectral lookup-table
  library. Consumers can use `find_package(BSDL 0.1 CONFIG REQUIRED)` and link
  to `BSDL::BSDL`.
- Corrects colored-Fresnel sampling in the MaterialX dielectric and
  generalized-Schlick lobes. Reflection and transmission now use complementary
  probabilities consistently for event selection, PDF evaluation, and sample
  weights, removing the previous bias for colored Fresnel tints.

### bsdltool

- Provides a command-line lobe inspector and diagnostic preview renderer.
- Supports named BSDF expressions, shading-parameter assignments, configurable
  cameras and lights, multithreaded rendering, and selectable sample counts
  and resolutions.
- Provides RGB PNG comparison with normalized RMSE thresholds and optional
  amplified difference images.

### Build, tests, and packaging

- Requires CMake 3.23 or newer and a C++17 compiler. The core library requires
  Imath; zlib is needed only for `bsdltool` and its PNG tests.
- Adds the `BSDL_BUILD_TOOLS` option, enabled by default. Setting it to `OFF`
  builds only the core library without `bsdltool`, zlib, or the PNG and image
  regression tests. The independent core include test remains available when
  `BUILD_TESTING` is enabled.
- Installs a relocatable CMake package with `BSDLConfig.cmake`,
  `BSDLConfigVersion.cmake`, and the exported `BSDL::BSDL` target. Package
  compatibility uses CMake's `SameMajorVersion` policy, matching the
  two-number `MAJOR.MINOR` compatibility scheme.
- Adds a manifest-driven image regression suite with reference images,
  PNG/include tests, selectable test subsets, and deliberate reference-image
  updates.
- Adds Linux and macOS CI workflows for building and testing pull requests,
  plus clang-format checks. Compiler warnings are treated as errors by
  default, except for intentional preprocessor `#warning` diagnostics.

### Documentation and project administration

- Documents building, installing, consuming, testing, and using `bsdltool`.
- Adds BSD 3-Clause licensing and third-party license notices, code of
  conduct, contribution guidelines, and security-reporting information.

### Versioning

BSDL uses two-number `MAJOR.MINOR` versions. Minor releases within the same
major version are intended to preserve source and link compatibility. Major
releases may break source or link compatibility. Until version 1.0, the API
and ABI should still be considered unstable.

Stable releases use immutable, signed `vMAJOR.MINOR` tags.

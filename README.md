# mstd - Maipa's Standard Library

[![CI](https://github.com/MAIPA01/mstd/actions/workflows/ci.yml/badge.svg)](https://github.com/MAIPA01/mstd/actions/workflows/ci.yml)
[![Documentation](https://github.com/MAIPA01/mstd/actions/workflows/docs.yml/badge.svg)](https://maipa01.github.io/mstd/)
[![Coverage](https://img.shields.io/endpoint?url=https://maipa01.github.io/mstd/coverage/badge.json)](https://maipa01.github.io/mstd/coverage/)
[![Version](https://img.shields.io/github/v/tag/MAIPA01/mstd?sort=semver&label=version)](https://github.com/MAIPA01/mstd/tags)
[![License](https://img.shields.io/badge/license-BSD--3--Clause%20%2B%20attribution-blue)](LICENSE)
![C++](https://img.shields.io/badge/C%2B%2B-17%20%7C%2020%20%7C%2023-00599C?logo=cplusplus)
![Modules](https://img.shields.io/badge/C%2B%2B20%20modules-import%20mstd-00599C)
![CMake](https://img.shields.io/badge/CMake-3.23%2B-064F8C?logo=cmake)
![Header only](https://img.shields.io/badge/header--only-yes-success)
![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)
![Compilers](https://img.shields.io/badge/compilers-GCC%20%7C%20Clang%20%7C%20Apple%20Clang%20%7C%20MSVC%20%7C%20clang--cl-lightgrey)
![GPU](https://img.shields.io/badge/GPU-CUDA%20%7C%20HIP-76B900?logo=nvidia)

## About

**mstd** (Maipa's Standard Library) is an extension of the C++ standard library, providing additional utility functions,
new data types, and helpful templates for type comparisons. It aims to enhance the standard functionality with useful
features while maintaining compatibility with modern C++. [Documentation](https://maipa01.github.io/mstd/ "Documentation"), [coverage report](https://maipa01.github.io/mstd/coverage/ "Coverage")

## Requirements

- **C++ Standard**: **C++17** or newer. The newest available standard is detected automatically (like the standard
  library does), so C++20 (concepts, `std::source_location`, `std::bit_cast`) and C++23 features
  (`std::byteswap`, `matrix[column, row]`, constexpr `<cmath>`) are used when the compiler supports them.
- **Supported Platforms**: **Windows, macOS and Linux** - tested with GCC, Clang, Apple Clang, MSVC and clang-cl.
- **Dependencies**: [fmt](https://github.com/fmtlib/fmt) (downloaded automatically with CPM, see `MSTD_FMT_EXTERNAL`).
- **CMake**: 3.23+ (3.28+ for C++ modules).

mstd is a header-only library, so `mstd::mstd` is an `INTERFACE` target. Only the optional C++ modules are compiled
(`mstd::modules`, static library).

## Options

### Compilation defines options

You can enable option using `#define option_name` or use cmake `set(option_name ON CACHE BOOL)`

| Cmake option/C++ define Name     | Description                                                  | Default |
|:---------------------------------|:-------------------------------------------------------------|:-------:|
| `MSTD_DISABLE_ASSERT_ON_RELEASE` | makes every assert in this library (void)0 on release builds |   OFF   |
| `MSTD_ENABLE_FOR_EACH_MACROS`    | enables FOR_EACH macros                                      |   OFF   |
| `MSTD_ENABLE_ENUMS_MACROS`       | enables ENUM macros                                          |   OFF   |
| `MSTD_ENABLE_CLONE_FUNC_MACROS`  | enables CLONE_FUNC macros                                    |   OFF   |
| `MSTD_ENABLE_EXTRA_MACROS`       | enables external macros                                      |   OFF   |
| `MSTD_ENABLE_ALIGNED_TYPES`      | aligns vec/mat/quat whose size is a multiple of 16 bytes     |   OFF   |

FOR_EACH, ENUM and CLONE_FUNC macros need the conforming preprocessor in MSVC (`/Zc:preprocessor`, it is added
automatically by CMake targets of these options).

`MSTD_ENABLE_ALIGNED_TYPES` aligns `vec`, `mat` columns and `quat` with size multiple of 16 bytes (`vec4`, `ivec4`,
`dvec2`, `mat4`, `fquat`, ...) to 16 bytes, so they can be loaded with one 128-bit instruction (SIMD, `mstd::ldg` in
CUDA/HIP). Sizes do not change (`vec3` stays 12 bytes). It changes the ABI: every translation unit (and every library
using mstd types in its interface) has to be compiled with the same setting.

### External libraries options

If you want to use external libraries not installed by project using CPM

| Cmake option Name   | Description                                                                           | Default |
|:--------------------|:--------------------------------------------------------------------------------------|:-------:|
| `MSTD_FMT_EXTERNAL` | Enable if you want to use own fmt library (tested and compatible fmt version: 12.1.0) |   OFF   |

### Project developing options

These options are used while testing or changing code in project

| Cmake option Name          | Description                                                                  |          Default          |
|:---------------------------|:-----------------------------------------------------------------------------|:-------------------------:|
| `MSTD_BUILD_TESTS`         | Build mstd tests                                                             | `${PROJECT_IS_TOP_LEVEL}` |
| `MSTD_BUILD_MODULES`       | Build C++20 modules (`import mstd;`)                                         |            OFF            |
| `MSTD_BUILD_CUDA_TESTS`    | Build tests of vec/mat/quat in CUDA kernels (requires CUDA toolkit)          |            OFF            |
| `MSTD_BUILD_HIP_TESTS`     | Build the same kernel tests with HIP (requires ROCm)                         |            OFF            |
| `MSTD_BUILD_COVERAGE`      | Add `coverage_report_mstd-tests` target (clang only)                         |            OFF            |
| `MSTD_BUILD_FUZZERS`       | Build libFuzzer targets `fuzz_strtonum`, `fuzz_containers` (clang only)      |            OFF            |
| `MSTD_BUILD_BENCHMARKS`    | Build `mstd-benchmarks` (Google Benchmark, build in Release)                 |            OFF            |
| `MSTD_ENABLE_SANITIZERS`   | Build tests with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang) |            OFF            |
| `MSTD_BUILD_DOCUMENTATION` | Add `mstd_docs` target (doxygen), output: `<build>/docs/html`                |            OFF            |
| `MSTD_ENABLE_CLANG_TIDY`   | Run clang-tidy while building tests                                          |            OFF            |
| `MSTD_ENABLE_CLANG_FORMAT` | Add `mstd_format` and `mstd_format_check` targets                            | `${PROJECT_IS_TOP_LEVEL}` |
| `MSTD_INSTALL`             | Enables installation of this project                                         | `${PROJECT_IS_TOP_LEVEL}` |
| `MSTD_INSTALL_TEST`        | Builds tests against installed mstd (`CMAKE_PREFIX_PATH` must point to it)   |            OFF            |

## Installation

### As subproject (CPM, FetchContent, add_subdirectory)

```cmake
CPMAddPackage("gh:MAIPA01/mstd@2.1.2")
# or: FetchContent_Declare(mstd GIT_REPOSITORY https://github.com/MAIPA01/mstd.git GIT_TAG v2.1.2)
#     FetchContent_MakeAvailable(mstd)
target_link_libraries(app PRIVATE mstd::mstd)
```

### Installed package

```shell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMSTD_BUILD_TESTS=OFF
cmake --build build
cmake --install build --prefix <install dir>
```

After installing, you can use `find_package(mstd 2 REQUIRED)` and link `mstd::mstd`.

### Components

You can also include components `find_package(mstd COMPONENTS comp)`. They work the same way as
[Compilation defines options](#compilation-defines-options), but they provide separate targets you need to link.

| Component Name       | Option                           | Target Name                |
|:---------------------|:---------------------------------|:---------------------------|
| no_assert_on_release | `MSTD_DISABLE_ASSERT_ON_RELEASE` | mstd::no_assert_on_release |
| for_each_macros      | `MSTD_ENABLE_FOR_EACH_MACROS`    | mstd::for_each_macros      |
| enums_macros         | `MSTD_ENABLE_ENUMS_MACROS`       | mstd::enums_macros         |
| clone_func_macros    | `MSTD_ENABLE_CLONE_FUNC_MACROS`  | mstd::clone_func_macros    |
| extra_macros         | `MSTD_ENABLE_EXTRA_MACROS`       | mstd::extra_macros         |
| aligned_types        | `MSTD_ENABLE_ALIGNED_TYPES`      | mstd::aligned_types        |
| modules              | `MSTD_BUILD_MODULES`             | mstd::modules              |

## C++ modules

With `MSTD_BUILD_MODULES=ON` (C++20, CMake 3.28+, Ninja or Visual Studio generator) mstd provides module interface units
(`src/modules/<part>.mpp`, `src/modules/mstd.mpp`). Link `mstd::modules` and import the whole library or only its parts:

```cpp
import mstd;            // everything
import mstd.arithmetic; // only vec, mat, quat, math functions, ...
```

Available modules: `mstd.arithmetic`, `mstd.containers`, `mstd.events`, `mstd.functions`, `mstd.management`,
`mstd.string`, `mstd.terminal`. Macros (`mstd_assert`, `ENUM`, `DO_FOR_EACH`, ...) cannot be exported by modules, include
their headers (`<mstd/assert.hpp>`, `<mstd/macros.hpp>`) to use them. Module files are generated from the headers by
`tools/modules/generate_modules.py`.

Modules are tested with Clang, MSVC and GCC 15. Without optimizations {fmt} uses `#pragma GCC optimize`, which GCC
cannot write to a module ([GCC bug 108080](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=108080): an internal compiler
error up to GCC 15.1, a warning in newer versions), so build modules with GCC with optimizations (e.g. `Release` or
`RelWithDebInfo`).

## CUDA / HIP

`vec`, `mat`, `quat` and math functions (`math_functions.hpp`, `overflow_operations.hpp`, `bit_operations.hpp`) are
marked `__host__ __device__` when compiled with nvcc (or clang CUDA / HIP), so they can be used in kernels and copied
between host and device memory (they are trivially copyable and have no padding: `sizeof(vec3) == 3 * sizeof(float)`).
The `mstd::mstd` target adds `--expt-relaxed-constexpr` for nvcc automatically.

```cpp
__global__ void transform(const mstd::mat4 matrix, mstd::vec4* points, int count) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < count) { points[i] = matrix * points[i]; }
}
```

In device code (CUDA and HIP) mstd uses hardware instructions where they keep the results accurate enough:

- `normalize()` of `vec`/`quat` multiplies by `rsqrtf`/`rsqrt` instead of dividing by `sqrt`,
- rotations (`mat::rot_x/rot_y/rot_z/rot`, `quat::rotation`) compute sine and cosine at once with `sincosf`/`sincos`,
- `saturate(float)` uses `__saturatef`,
- `mstd::ldg(ptr)` loads scalars, enums, `vec`, `mat` and `quat` through the read-only data cache (`__ldg`),
  on host it is a plain load. With `MSTD_ENABLE_ALIGNED_TYPES` 16-byte types are loaded with 128-bit loads.

Approximate intrinsics (`__powf`, `__fdividef`, `__sinf`, `__expf`, ...) are not used, because their error is much
larger and they give wrong results for big arguments. Enable them for the whole program with `--use_fast_math` (nvcc) or
`-ffast-math` (HIP / clang) if your code can accept it.

## Features

- **Extended String Manipulation**: Additional functions for modifying and handling strings.
- **Terminal Utilities**: Functions for clearing the terminal and retrieving its dimensions.
- **New Data Structures**:
    - `ordered_map`: A map that preserves the insertion order, similar to `vector`.
    - `ordered_set`: A set that maintains insertion order, like `vector`.
    - `bimap`, `unordered_bimap`, `ordered_bimap`: Maps with lookup by key and by value (over `std::map`,
      `std::unordered_map` and `ordered_map`, with separate comparison or hash of keys and values).
    - heterogeneous lookup: `ordered_map<std::string, int, mstd::string_hash, std::equal_to<>>` finds a
      `std::string_view` without a temporary `std::string` (C++20, or C++17 with `bimap<K, V, std::less<>, std::less<>>`)
    - allocators like in the STL: `Allocator` template parameter, `allocator_type`, `get_allocator()` and constructors
      taking the allocator
    - `stable_vector`: A vector with stable indexes
- **Math**: `vec`, `mat` (column-major) and `quat` with transformations, projections and view matrices (also in CUDA kernels),
  components also as `r()`..`a()`, `s()`..`q()` (like in GLSL), `u()`, `v()` and `width()`, `height()`, `depth()`,
  structured bindings (`auto [x, y, z] = v;`, `auto [c0, c1] = m;` gives columns, `auto [s, v] = q;`), swizzling (`v.swizzle<'z', 'y', 'x'>()`, `v.set_swizzle<'x', 'w'>(ivec2(1, 2))`),
  `std::hash` and `fmt::formatter` (`fmt::format("{:.2f}", v)` formats every component) for all of them
- **Safe Arithmetic Operations**: Functions for performing arithmetic with overflow detection:
    - `add_overflow`
    - `sub_overflow`
    - `mul_overflow`
    - `div_overflow`
- **Type Comparisons for Functions**: Templates that allow comparing function types, treating lambdas and function
  pointers as equivalent when they share the same signature.
- **`function_view`**: Non-owning reference to a free function, functor or member function (2 pointers in size, like
  `std::function_ref` of C++26, also with `const` signatures), e.g.
  `function_view<int(int)>(mstd::member<&type::function>, object)` or `mstd::make_function_view(lambda)` (the signature
  is deduced).
- **Management Utilities**:
    - `flags`: A class which represents multiple values of given flag-like enum
    - `id_manager`: Manager which helps with managing ids
    - `assert`: Macros for easy defining your own assert
- **Events**:
    - `event_handler`: Event handler

## Macros

Before including the `mstd.hpp` or `macros.hpp` header, you can define certain macros to enable specific sets of utility
functions and features within the library.

### Available Macros:

In C++20 and newer the macros use `__VA_OPT__` and accept up to 1024 elements, in C++17 they count the arguments (no
`__VA_OPT__`, clean with `-Wpedantic`) and accept up to 128 elements. MSVC needs the conforming preprocessor
(`/Zc:preprocessor`, added automatically by the CMake targets).

- **MSTD_ENABLE_FOR_EACH_MACROS**: `DO_FOR_EACH(func, ...)`, `DO_FOR_EACH_WITH_CONST(func, const_value, ...)`,
  `LIST_DO_FOR_EACH(func, ...)` (comma separated) and tuple helpers (`MAKE_TUPLE`, `BREAK_TUPLE`, `APPEND_TUPLE_FRONT`,
  `APPEND_TUPLE_BACK`, `POP_TUPLE_FRONT`).

  ```cpp
  #define TO_STR(x) #x
  DO_FOR_EACH(TO_STR, 1, 2, 3)                   // "1" "2" "3"
  int values[] = { LIST_DO_FOR_EACH(TWICE, 1, 2) }; // { TWICE(1), TWICE(2) }
  ```

- **MSTD_ENABLE_ENUMS_MACROS**: `ENUM`, `ENUM_CLASS`, `ENUM_BASE`, `ENUM_CLASS_BASE` and their `_STRING`, `_VALUE` and
  `_VALUE_STRING` variants define an enum with `to_string()`, `operator<<`, `from_string<Enum>()` and `size<Enum>()`.

  ```cpp
  ENUM_CLASS(Color, (Red), (Green), (Blue))
  ENUM_CLASS_BASE_VALUE_STRING(HttpCode, int, (Ok, 200, "OK"), (NotFound, 404, "Not Found"))

  to_string(Color::Red);              // "Red"
  size<Color>();                      // 3
  from_string<HttpCode>("Not Found"); // HttpCode::NotFound
  ```

- **MSTD_ENABLE_CLONE_FUNC_MACROS**: macros defining `Clone()` and `CloneTo()` of polymorphic classes.

  ```cpp
  class Weapon {
  public:
      std::string name;
      int damage = 0;
      virtual ~Weapon() = default;
      DECLARE_CLONE_FUNC_WITH_DEFINITION(Weapon, name, damage)
  };

  class Staff : public Weapon {
  public:
      int* mana = nullptr;
      DECLARE_CLONE_BASE_FUNC_WITH_DEFINITION_ADVANCED(Staff, Weapon, POINTER_DEEP_CLONE(mana, int))
  };
  ```

- **MSTD_ENABLE_EXTRA_MACROS**: `VAR_TO_STRING(var)`.

To enable these macros, define them before including `mstd.hpp`:

```cpp
#define MSTD_ENABLE_FOR_EACH_MACROS
#define MSTD_ENABLE_ENUMS_MACROS
#define MSTD_ENABLE_CLONE_FUNC_MACROS
#include <mstd/mstd.hpp>
```

You can enable one or more of these macros depending on your needs.

## Usage Examples

### Ordered Map & Ordered Set

```cpp
#include <mstd/mstd.hpp>
#include <iostream>

using namespace std;
using namespace mstd;

int main() {
    ordered_map<int, string> om;
    om[1] = "first";
    om[2] = "second";
    om[3] = "third";
    
    for (const auto& [key, value] : om) {
        cout << key << ": " << value << endl;
    }
    return 0;
}
```

### Overflow Detection

```cpp
#include <mstd/mstd.hpp>
#include <iostream>

using namespace std;
using namespace mstd;

int main() {
    uint8_t result;
    if (add_overflow(200, 100, result)) {
        cout << "Overflow occurred!" << endl;
    } else {
        cout << "Result: " << result << endl;
    }
    return 0;
}
```

### Function Type Comparison

```cpp
#include <mstd/mstd.hpp>
#include <iostream>

using namespace std;
using namespace mstd;

int main() {
    auto lambda = [](string s) -> bool { return !s.empty(); };
    static_assert(is_same_function_v<decltype(lambda), bool(*)(string)>);
    cout << "Lambda and function pointer are of the same type!" << endl;
    return 0;
}
```

### Vectors and matrices

```cpp
#include <mstd/arithmetic.hpp>

using namespace mstd;

int main() {
    const mat4 model = mat4::translation(vec3(1.f, 2.f, 3.f)) * mat4::rot(vec3(0.f, 1.f, 0.f), pi_v<float> / 4.f);
    const mat4 view  = mat4::look_at(vec3(0.f, 0.f, 5.f), vec3(), vec3(0.f, 1.f, 0.f));
    const mat4 proj  = mat4::perspective(deg_to_rad(60.f), 16.f / 9.f, 0.1f, 100.f);
    const vec4 clip  = proj * view * model * vec4(0.f, 0.f, 0.f, 1.f);
#if __cplusplus >= 202302L
    const float value = model[3, 0]; // C++23 multidimensional subscript: [column, row]
#endif
    return 0;
}
```

## Development

Presets for every supported platform are available in `CMakePresets.json` (`cmake --list-presets`):

```shell
cmake --preset linux-clang-debug-cpp23
cmake --build --preset linux-clang-debug-cpp23
ctest --preset linux-clang-debug-cpp23
```

- **Formatting**: `cmake --build <build> --target mstd_format` (check only: `mstd_format_check`), clang-format 23.
- **Static analysis**: `-DMSTD_ENABLE_CLANG_TIDY=ON` (preset `linux-clang-tidy`), configuration in `.clang-tidy` (clang-tidy 23).
- **Coverage**: `-DMSTD_BUILD_COVERAGE=ON` and target `coverage_report_mstd-tests` (preset `linux-clang-coverage`), the
  report of `main` is published with the documentation ([coverage](https://maipa01.github.io/mstd/coverage/)).
- **Installation test**: `./install_test.sh` (`install_test.bat` on Windows) installs mstd and builds tests against it.
- **Sanitizers**: `-DMSTD_ENABLE_SANITIZERS=ON` builds the tests with ASan and UBSan.
- **Fuzzing**: `-DMSTD_BUILD_FUZZERS=ON` (clang), then e.g. `<build>/tests/fuzz_containers -max_total_time=60`. Fuzz
  targets compare number parsing with `std::from_chars` and containers with simple reference models.
- **Benchmarks**: `-DMSTD_BUILD_BENCHMARKS=ON -DCMAKE_BUILD_TYPE=Release`, then `<build>/benchmarks/mstd-benchmarks`
  (`function_view` vs `std::function`, ordered/bi maps and `stable_vector` vs standard containers).
- **Version**: `python3 tools/update_version.py vX.Y.Z` sets the version in every place that holds it and adds the
  `CHANGELOG.md` section (fill it in).
- **Release**: push a tag `vX.Y.Z` (the same version as in `CMakeLists.txt`, `config.hpp` and `CHANGELOG.md`), GitHub
  Actions checks the versions and publishes a release with the changelog section and `.zip`/`.tar.gz` packages.
- **Documentation**: built by GitHub Actions and published to [GitHub Pages](https://maipa01.github.io/mstd/) on every
  push to `main` (it is not stored in the repository). Topics (groups) follow the folders and headers:
  `mstd` → `arithmetic` → `vec`, `mat`, ... In the repository settings set *Pages → Source* to *GitHub Actions*. Locally: `-DMSTD_BUILD_DOCUMENTATION=ON` and target `mstd_docs`,
  or `mkdir -p build/docs && doxygen Doxyfile` (output: `build/docs/html`).

Changes between versions are listed in [CHANGELOG](./CHANGELOG.md "Changelog").

## License

This project is licensed under the **BSD 3-Clause License with Attribution Requirement**. See the [LICENSE](./LICENSE "License")
file for more details.

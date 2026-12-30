# mstd - Maipa's Standard Library

[![CI](https://github.com/MAIPA01/mstd/actions/workflows/ci.yml/badge.svg)](https://github.com/MAIPA01/mstd/actions/workflows/ci.yml)
[![Documentation](https://github.com/MAIPA01/mstd/actions/workflows/docs.yml/badge.svg)](https://maipa01.github.io/mstd/)
[![Coverage](https://img.shields.io/endpoint?url=https://maipa01.github.io/mstd/coverage/badge.json)](https://maipa01.github.io/mstd/coverage/)
[![Version](https://img.shields.io/github/v/tag/MAIPA01/mstd?sort=semver&label=version)](https://github.com/MAIPA01/mstd/tags)
[![License](https://img.shields.io/badge/license-BSD--3--Clause%20%2B%20attribution-blue)](LICENSE)
![C++](https://img.shields.io/badge/C%2B%2B-17%20%7C%2020%20%7C%2023%20%7C%2026-00599C?logo=cplusplus)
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
  (`std::byteswap`, `matrix[column, row]`) are used when the compiler supports them. Functions of `vec`, `mat` and `quat`
  which use `<cmath>` (`length()`, `rot_z()`, ...) are `constexpr` since C++20 where the compiler evaluates `<cmath>` in
  constant expressions (GCC, others with `__cpp_lib_constexpr_cmath`). C++26
  (tested with GCC 16 and Clang 23) adds reasons of deleted functions, messages of `static_assert` with the wrong value,
  `constexpr` `function_view` of functors and member functions, pack indexing and, with the reflection of GCC 16
  (`-freflection`), `<mstd/enum_reflection.hpp>`. The interface is the same in every standard.
- **Supported Platforms**: **Windows, macOS and Linux** - tested with GCC, Clang, Apple Clang, MSVC and clang-cl.
- **Compilers**: the oldest versions tested in CI, older ones may work, but they are not supported:

  | Compiler                                             | C++17 | C++20 | C++23 | C++26 |
  |:-----------------------------------------------------|:-----:|:-----:|:-----:|:-----:|
  | GCC                                                  |   11  |   11  |   11  |   14  |
  | Clang                                                |   14  |   15  |   16  |   17  |
  | Apple Clang (Xcode)                                  |   16  |   16  |   16  |   16  |
  | MSVC 19.44, toolset 14.44 (Visual Studio 2022 17.14) |   ✓   |   ✓   |   ✓   |   ✓   |

  clang-cl: the version required by the standard library of the installed Visual Studio. Clang 15-17 cannot compile
  C++20 of libstdc++ 14, use an older one. Floating point arguments of `is_eq_arithmetic_v` need Clang 18 or Apple
  Clang 17. GCC 11 and 12 with `-Wall` warn about `#pragma region` in the headers of a subproject, add it as `SYSTEM`
  (CMake 3.25+) to hide the warnings.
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
| `MSTD_ENABLE_EXTRA_MACROS`       | enables external macros                                      |   OFF   |
| `MSTD_ENABLE_ALIGNED_TYPES`      | aligns vec/mat/quat whose size is a multiple of 16 bytes     |   OFF   |

FOR_EACH and ENUM macros need the conforming preprocessor in MSVC (`/Zc:preprocessor`, it is added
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

| Cmake option Name              | Description                                                                  |          Default          |
|:-------------------------------|:-----------------------------------------------------------------------------|:-------------------------:|
| `MSTD_BUILD_TESTS`             | Build mstd tests                                                             | `${PROJECT_IS_TOP_LEVEL}` |
| `MSTD_BUILD_EXAMPLES`          | Build the examples (`examples/`, run as tests with `MSTD_BUILD_TESTS`)       | `${PROJECT_IS_TOP_LEVEL}` |
| `MSTD_BUILD_MODULES`           | Build C++20 modules (`import mstd;`)                                         |            OFF            |
| `MSTD_BUILD_CUDA_TESTS`        | Build tests of vec/mat/quat in CUDA kernels (requires CUDA toolkit)          |            OFF            |
| `MSTD_BUILD_HIP_TESTS`         | Build the same kernel tests with HIP (requires ROCm)                         |            OFF            |
| `MSTD_BUILD_COVERAGE`          | Add `coverage_report_mstd-tests` target (clang only)                         |            OFF            |
| `MSTD_BUILD_FUZZERS`           | Build libFuzzer targets `fuzz_strtonum`, `fuzz_containers` (clang only)      |            OFF            |
| `MSTD_BUILD_BENCHMARKS`        | Build `mstd-benchmarks` (Google Benchmark, build in Release)                 |            OFF            |
| `MSTD_ENABLE_SANITIZERS`       | Build tests with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang) |            OFF            |
| `MSTD_ENABLE_THREAD_SANITIZER` | Build tests with ThreadSanitizer (GCC/Clang)                                 |            OFF            |
| `MSTD_BUILD_DOCUMENTATION`     | Add `mstd_docs` target (doxygen), output: `<build>/docs/html`                |            OFF            |
| `MSTD_ENABLE_CLANG_TIDY`       | Run clang-tidy while building tests                                          |            OFF            |
| `MSTD_ENABLE_CLANG_FORMAT`     | Add `mstd_format` and `mstd_format_check` targets                            | `${PROJECT_IS_TOP_LEVEL}` |
| `MSTD_INSTALL`                 | Enables installation of this project                                         | `${PROJECT_IS_TOP_LEVEL}` |
| `MSTD_INSTALL_TEST`            | Builds tests against installed mstd (`CMAKE_PREFIX_PATH` must point to it)   |            OFF            |

## Installation

### As subproject (CPM, FetchContent, add_subdirectory)

```cmake
CPMAddPackage("gh:MAIPA01/mstd@3.3.1")
# or: FetchContent_Declare(mstd GIT_REPOSITORY https://github.com/MAIPA01/mstd.git GIT_TAG v3.3.1)
#     FetchContent_MakeAvailable(mstd)
target_link_libraries(app PRIVATE mstd::mstd)
```

### Installed package

```shell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMSTD_BUILD_TESTS=OFF
cmake --build build
cmake --install build --prefix <install dir>
```

After installing, you can use `find_package(mstd 3 REQUIRED)` and link `mstd::mstd`.

### Components

You can also include components `find_package(mstd COMPONENTS comp)`. They work the same way as
[Compilation defines options](#compilation-defines-options), but they provide separate targets you need to link.

| Component Name       | Option                           | Target Name                |
|:---------------------|:---------------------------------|:---------------------------|
| no_assert_on_release | `MSTD_DISABLE_ASSERT_ON_RELEASE` | mstd::no_assert_on_release |
| for_each_macros      | `MSTD_ENABLE_FOR_EACH_MACROS`    | mstd::for_each_macros      |
| enums_macros         | `MSTD_ENABLE_ENUMS_MACROS`       | mstd::enums_macros         |
| extra_macros         | `MSTD_ENABLE_EXTRA_MACROS`       | mstd::extra_macros         |
| aligned_types        | `MSTD_ENABLE_ALIGNED_TYPES`      | mstd::aligned_types        |
| modules              | `MSTD_BUILD_MODULES`             | mstd::modules              |

## C++ modules

With `MSTD_BUILD_MODULES=ON` (C++20, CMake 3.28+, Ninja or Visual Studio generator) mstd provides module interface units
(`src/module/<part>.mpp`, `src/module/mstd.mpp`). Link `mstd::modules` and import the whole library or only its parts:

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

- **Extended String Manipulation**: Additional functions for modifying and handling strings. Numbers are parsed without
  exceptions: `strtonum<int>(text)`, `strtounum<unsigned>(text)` and `strtofp<float>(text)` return
  `expected<N, number_error>` (`Empty`, `InvalidCharacter` or `OutOfRange`).
- **Terminal Utilities**: Functions for clearing the terminal and retrieving its dimensions.
- **New Data Structures**:
    - `ordered_map`: A map that preserves the insertion order, similar to `vector` (do not change keys through iterators).
    - `ordered_set`: A set that maintains insertion order, like `vector`, with read-only values.
    - `bimap`, `unordered_bimap`, `ordered_bimap`: Maps with lookup by key and by value (over `std::map`,
      `std::unordered_map` and `ordered_map`, with separate comparison or hash of keys and values), `map[key]` works like
      `map.at(key)`.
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
  is deduced). Functors with a template or overloaded `operator()` (`auto` lambdas, `std::less<>`) need the signature:
  `function_view<bool(int, int)>(functor)`.
- **Management Utilities**:
    - `flags`: A set of bits of an enum, `to_string(flags)` gives `"Read | Write | 0x40"` (names from `to_string` of the
      enum, bits without a name in hexadecimal), also `operator<<`, `fmt::formatter` and `std::hash`;
      `MSTD_FLAGS_OPERATORS(E)` gives `E::A | E::B` (and `&`, `^`, `~`) as `flags<E>`; `~` sets also bits without a
      name, `~set & E::All` only the named ones. A name of many bits is preferred to the names of its bits:
      `"ReadWrite | Run"` (in a bigger set when `mstd::enum_values<E>` is known, see below)
    - `expected<T, E>`: A value or an error, `std::expected` of C++23 for every standard (also `expected<void, E>`,
      `and_then`, `transform`, `or_else`, `transform_error`). It never throws: `value()`, `*`, `->` and `error()` check
      the state with `mstd_assert`. An error can be compared directly: `strtonum<int>(text) == number_error::Empty` (if
      `T` and `E` are the same type, `== 1` is a value and `== unexpected(1)` an error). It is always a type of
      mstd, `std::expected` converts to it and `to_std()` back
    - `enum_range<E>` and `enum_size<E>()`: named values of an enum (`for (const auto value : mstd::enum_range<E>)`)
      and their number. The properties `enum_all<E>`, `enum_none<E>`, `enum_min_num<E>`, `enum_max_num<E>` and
      `enum_values<E>` can be specialized for a hand-written enum, see [Flags and enums](#flags-and-enums)
    - `id_manager`: Manager which helps with managing ids
    - `assert`: `mstd_assert(expression, "format {}", value)`, which writes to `stderr` and stops in the debugger in debug
      builds, and macros for easy defining your own assert
- **Events**:
    - `event_handler`: List of callbacks called on an event, they can add and remove callbacks (also themselves),
      `mstd::event_id` returned for a callback is never reused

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

- **MSTD_ENABLE_ENUMS_MACROS**: `ENUM(name, prefix, enumerators...)` and `ENUM_CLASS(name, enumerators...)` define an enum
  with `MinNum` and `MaxNum` (the lowest and the highest value), `ENUM_FLAGS` and `ENUM_CLASS_FLAGS` (the same arguments)
  an enum of bits with `None` and `All` (every bit) and the operators of `MSTD_FLAGS_OPERATORS` (include
  `<mstd/flags.hpp>`). Every enum has constexpr `to_string()` (`std::string_view`, `"UNKNOWN"` for other values),
  `operator<<` and constexpr `from_string<Enum>()` (`std::optional`, `std::nullopt` for an unknown text).

    - `name` or `(name, underlying type)`;
    - `prefix` is added to the name of every enumerator, also `MinNum`, `MaxNum`, `None` and `All`, so many unscoped enums
      can be in one scope. The texts of `to_string()` are without the prefix. Leave it empty for names without a prefix:
      `ENUM(name, , A, B)`;
    - enumerators: `name`, `(name, value)`, `(name, value, "text")` or `(name, , "text")`. Without a value it is the next
      number or, in enums of bits, the next bit (`1, 2, 4, ...`). A value of an enum of bits can have many bits.

  ```cpp
  ENUM_CLASS(Color, Red, Green, Blue)
  ENUM_CLASS((HttpCode, int), (Ok, 200, "OK"), (NotFound, 404, "Not Found"))
  ENUM(Shape, TPBRTShape, Circle, Square)  // TPBRTShapeCircle, TPBRTShapeSquare, TPBRTShapeMinNum, TPBRTShapeMaxNum
  ENUM_CLASS_FLAGS((Permission, uint8_t), Read, Write, (Edit, Read | Write), Run) // 1, 2, 3, 4, All = 7

  to_string(Color::Red);                   // "Red"
  to_string(TPBRTShapeCircle);             // "Circle"
  mstd::enum_size<Color>();                // 3
  from_string<HttpCode>("Not Found");      // HttpCode::NotFound in std::optional
  from_string<Color>("Pink").value_or(Color::Red); // Color::Red, "Pink" is std::nullopt
  to_string(Permission::Read | Permission::Write); // "Edit" (mstd::flags<Permission>)
  to_string(Permission::Read | Permission::Run);   // "Read | Run"
  for (const auto& [value, text] : mstd::enum_items<HttpCode>) {} // values and texts in the order of the definition
  ```

- **MSTD_ENABLE_EXTRA_MACROS**: `VAR_TO_STRING(var)`.

To enable these macros, define them before including `mstd.hpp`:

```cpp
#define MSTD_ENABLE_FOR_EACH_MACROS
#define MSTD_ENABLE_ENUMS_MACROS
#include <mstd/mstd.hpp>
```

You can enable one or more of these macros depending on your needs.

## Usage Examples

More complete programs are in [examples](./examples) (every one is checked by a test).

### Flags and enums

```cpp
#include <mstd/flags.hpp>

namespace app {
	enum class rights : uint8_t { None = 0, Read = 1u << 0u, Write = 1u << 1u, Execute = 1u << 2u, All = 0b111 };
	constexpr std::string_view to_string(rights value) noexcept; // "Read", ..., "UNKNOWN" for other values
	MSTD_FLAGS_OPERATORS(rights)                                 // rights::Read | rights::Write is mstd::flags<rights>
}

const mstd::flags<app::rights> granted = app::rights::Read | app::rights::Write;
std::cout << granted << '\n';                                 // Read | Write
for (const auto right : mstd::enum_range<app::rights>) {}     // Read, Write, Execute
```

`mstd::enum_range` and `mstd::enum_size` skip values for which `to_string` returns `"UNKNOWN"`, the checked values are:

| Enum                                                           | Values                                        |
|----------------------------------------------------------------|-----------------------------------------------|
| of the `ENUM` macros                                           | its enumerators (single bits of `ENUM_FLAGS`) |
| of bits, with `All`                                            | bits of `All`                                 |
| with `MinNum` and `MaxNum`                                     | from `MinNum` to `MaxNum`                     |
| other, with `to_string` and a fixed underlying type            | from -128 to 255 which the type can hold      |
| any, with `<mstd/enum_reflection.hpp>` (C++26, `-freflection`) | its enumerators, also without `to_string`     |

An enum with other names or values specializes the properties of mstd, after its definition in the global namespace:

```cpp
enum code : int { CODE_FIRST = 1'000, CODE_LAST = 1'010 };

template<> inline constexpr auto mstd::enum_min_num<code> = CODE_FIRST;
template<> inline constexpr auto mstd::enum_max_num<code> = CODE_LAST;
```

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

Presets for every supported platform and standard (C++17 to C++26) are available in `CMakePresets.json`
(`cmake --list-presets`), also `linux-gcc-sanitizers`, `linux-clang-thread-sanitizer`, `linux-clang-fuzzers`,
`linux-clang-benchmarks` and `linux-gcc-reflection` (GCC 16 with `-freflection`). MSVC presets of C++26 use `cmake/msvc_cxx26.cmake` (CMake knows
no option of MSVC for `CMAKE_CXX_STANDARD=26`). Visual Studio uses the IntelliSense mode of the compiler of the preset.

```shell
cmake --preset linux-clang-debug-cpp23
cmake --build --preset linux-clang-debug-cpp23
ctest --preset linux-clang-debug-cpp23
```

- **All checks of CI locally**: `python3 tools/verify/verify.py quick` (format, GCC with C++17, module interface,
  version) or `full` (also Clang with C++26, modules, sanitizers, ThreadSanitizer, coverage, clang-tidy, fuzzers, installation
  tests and documentation), the same CMake presets as in CI. `--only bench` (benchmarks) and `--only reflection` (GCC 16) run only
  these steps, also `--skip`, `--keep-going`, `--jobs`; logs in `build/verify/<step>.log`.
- **Examples**: `examples/<name>/main.cpp`, every one is a test (`ctest -L examples`) which checks the output written in
  its first comment ([examples](https://maipa01.github.io/mstd/examples.html)).
- **Formatting**: `cmake --build <build> --target mstd_format` (check only: `mstd_format_check`), clang-format 23.
- **Headers on their own**: `cmake --build <build> --target mstd_header_check` compiles every public header alone.
- **Static analysis**: `-DMSTD_ENABLE_CLANG_TIDY=ON` (preset `linux-clang-tidy`), configuration in `.clang-tidy` (clang-tidy 23).
- **Coverage**: `-DMSTD_BUILD_COVERAGE=ON` and target `coverage_report_mstd-tests` (preset `linux-clang-coverage`), all
  test programs and examples in one report, `python3 tools/coverage/check_coverage.py <build> 95 95 90` checks the
  minimal values (CI), the report of `main` is published with the documentation ([coverage](https://maipa01.github.io/mstd/coverage/)).
- **Installation test**: `./install_test.sh` (`install_test.bat` on Windows) installs mstd and builds tests against it.
- **Sanitizers**: `-DMSTD_ENABLE_SANITIZERS=ON` builds the tests with ASan and UBSan, `-DMSTD_ENABLE_THREAD_SANITIZER=ON`
  (preset `linux-clang-thread-sanitizer`) with TSan.
- **Fuzzing**: `-DMSTD_BUILD_FUZZERS=ON` (clang), then e.g. `<build>/tests/fuzz_containers -max_total_time=60`. Fuzz
  targets compare number parsing with `std::from_chars` and containers with simple reference models.
- **Benchmarks**: `-DMSTD_BUILD_BENCHMARKS=ON -DCMAKE_BUILD_TYPE=Release`, then `<build>/benchmarks/mstd-benchmarks`
  (`function_view` vs `std::function`, ordered/bi maps and `stable_vector` vs standard containers).
- **Version**: `python3 tools/update_version.py vX.Y.Z` sets the version in every place that holds it and adds the
  `CHANGELOG.md` section (fill it in).
- **Patches**: `python3 tools/patch/make_patch.py <base> <file> --message <text> --forbid <word>` commits the changes,
  writes `git format-patch` of the commits after the base and checks it with `git am` and `git apply` on a clean worktree.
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

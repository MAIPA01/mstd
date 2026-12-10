# mstd - Maipa's Standard Library

## About

**mstd** (Maipa's Standard Library) is an extension of the C++ standard library, providing additional utility functions,
new data types, and helpful templates for type comparisons. It aims to enhance the standard functionality with useful
features while maintaining compatibility with modern C++. [DOCS](https://maipa01.github.io/mstd/ "Documentation")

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

FOR_EACH, ENUM and CLONE_FUNC macros use `__VA_OPT__`, so MSVC needs `/Zc:preprocessor` (it is added automatically
by CMake targets of these options).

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
| `MSTD_BUILD_COVERAGE`      | Add `coverage_report_mstd-tests` target (clang only)                         |            OFF            |
| `MSTD_BUILD_DOCUMENTATION` | Add `mstd_docs` target (doxygen), output: `<build>/docs/html`                |            OFF            |
| `MSTD_ENABLE_CLANG_TIDY`   | Run clang-tidy while building tests                                          |            OFF            |
| `MSTD_ENABLE_CLANG_FORMAT` | Add `mstd_format` and `mstd_format_check` targets                            | `${PROJECT_IS_TOP_LEVEL}` |
| `MSTD_INSTALL`             | Enables installation of this project                                         | `${PROJECT_IS_TOP_LEVEL}` |
| `MSTD_INSTALL_TEST`        | Builds tests against installed mstd (`CMAKE_PREFIX_PATH` must point to it)   |            OFF            |

## Installation

### As subproject (CPM, FetchContent, add_subdirectory)

```cmake
CPMAddPackage("gh:MAIPA01/mstd@2.0.0")
# or: FetchContent_Declare(mstd GIT_REPOSITORY https://github.com/MAIPA01/mstd.git GIT_TAG v2.0.0)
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
| NO_ASSERT_ON_RELEASE | `MSTD_DISABLE_ASSERT_ON_RELEASE` | mstd::NO_ASSERT_ON_RELEASE |
| FOR_EACH_MACROS      | `MSTD_ENABLE_FOR_EACH_MACROS`    | mstd::FOR_EACH_MACROS      |
| ENUMS_MACROS         | `MSTD_ENABLE_ENUMS_MACROS`       | mstd::ENUMS_MACROS         |
| CLONE_FUNC_MACROS    | `MSTD_ENABLE_CLONE_FUNC_MACROS`  | mstd::CLONE_FUNC_MACROS    |
| EXTRA_MACROS         | `MSTD_ENABLE_EXTRA_MACROS`       | mstd::EXTRA_MACROS         |
| modules              | `MSTD_BUILD_MODULES`             | mstd::modules              |

## C++ modules

With `MSTD_BUILD_MODULES=ON` (C++20, CMake 3.28+, Ninja or Visual Studio generator) mstd provides module interface units
(`mstd/modules/*.mpp`). Link `mstd::modules` and import the whole library or only its parts:

```cpp
import mstd;            // everything
import mstd.arithmetic; // only vec, mat, quat, math functions, ...
```

Available modules: `mstd.arithmetic`, `mstd.containers`, `mstd.events`, `mstd.functions`, `mstd.management`,
`mstd.string`, `mstd.terminal`. Macros (`mstd_assert`, `ENUM`, `DO_FOR_EACH`, ...) cannot be exported by modules, include
their headers (`<mstd/assert.hpp>`, `<mstd/macros.hpp>`) to use them. Module files are generated from the headers by
`tools/modules/generate_modules.py`.

## CUDA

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

## Features

- **Extended String Manipulation**: Additional functions for modifying and handling strings.
- **Terminal Utilities**: Functions for clearing the terminal and retrieving its dimensions.
- **New Data Structures**:
    - `ordered_map`: A map that preserves the insertion order, similar to `vector`.
    - `ordered_set`: A set that maintains insertion order, like `vector`.
    - `stable_vector`: A vector with stable indexes
- **Math**: `vec`, `mat` (column-major) and `quat` with transformations, projections and view matrices (also in CUDA kernels)
- **Safe Arithmetic Operations**: Functions for performing arithmetic with overflow detection:
    - `add_overflow`
    - `sub_overflow`
    - `mul_overflow`
    - `div_overflow`
- **Type Comparisons for Functions**: Templates that allow comparing function types, treating lambdas and function
  pointers as equivalent when they share the same signature.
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

- **MSTD_ENABLE_FOR_EACH_MACROS**: This macro enables access to the `DO_FOR_EACH` macro, which allows you to iterate over
  multiple elements and apply a function to each element.

  Example usage:
  ```cpp
  #define MSTD_ENABLE_FOR_EACH_MACROS
  #include <mstd/mstd.hpp>

  #define TO_STR(x) #x
  // Example of DO_FOR_EACH with TO_STR macro
  DO_FOR_EACH(TO_STR, 1, 2, 3); // Outputs: "1" "2" "3"
  ```

- **MSTD_ENABLE_ENUMS_MACROS**: This macro enables access to the `ENUM` macro, which allows you to define enums or enum classes
  along with helper functions such as `to_string()` and `size<Enum>()`.

  Example usage:
  ```cpp
  #define MSTD_ENABLE_ENUMS_MACROS
  #include <mstd/mstd.hpp>

  // Defining an enum using ENUM macro
  ENUM(Color, Red, Green, Blue);

  // Accessing helper functions generated by ENUM macro
  std::cout << to_string(Color::Red) << std::endl; // Outputs: Red
  std::cout << size<Color>() << std::endl; // Outputs: 3 (the number of elements in the enum)
  ```

- **MSTD_ENABLE_CLONE_FUNC_MACROS**: This macro enables access to macros that help you define basic cloning functions like
  `Clone()` and `CloneTo()` for your custom classes. Specifically, it uses the `CloneFuncInClassDefinition` macro to
  automatically generate the `Clone()` function that returns a pointer to a cloned object.

  Example usage:
  ```cpp
  #define MSTD_ENABLE_CLONE_FUNC_MACROS
  #include <mstd/mstd.hpp>

  // Example of a class with Clone() function returning a pointer using CloneFuncInClassDefinition macro
  class MyClass {
  public:
      int value;
      MyClass(int val) : value(val) {}

      // Using CloneFuncInClassDefinition to define Clone() method
      CloneFuncInClassDefinition(MyClass, value)
  };

  MyClass original(10);
  MyClass* copy = original.Clone(); // Creates a deep copy of original and returns a pointer
  std::cout << "Cloned value: " << copy->value << std::endl; // Outputs: Cloned value: 10
  ```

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

- **Formatting**: `cmake --build <build> --target mstd_format` (check only: `mstd_format_check`), clang-format 22.
- **Static analysis**: `-DMSTD_ENABLE_CLANG_TIDY=ON` (preset `linux-clang-tidy`), configuration in `.clang-tidy`.
- **Coverage**: `-DMSTD_BUILD_COVERAGE=ON` and target `coverage_report_mstd-tests` (preset `linux-clang-coverage`).
- **Installation test**: `./install_test.sh` (`install_test.bat` on Windows) installs mstd and builds tests against it.
- **Documentation**: built by GitHub Actions and published to [GitHub Pages](https://maipa01.github.io/mstd/) on every
  push to `main` (it is not stored in the repository). Locally: `-DMSTD_BUILD_DOCUMENTATION=ON` and target `mstd_docs`,
  or `doxygen Doxyfile` (output: `build/docs/html`).

Changes between versions are listed in [CHANGELOG](./CHANGELOG.md "Changelog").

## License

This project is licensed under the **BSD 3-Clause License with Attribution Requirement**. See the [LICENSE](./LICENSE "License")
file for more details.

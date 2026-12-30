# Changelog

## 3.3.1

### Fixed

- If `T` and `E` of `expected<T, E>` are the same type, `result == other` compares only the value again (like in 3.2.0 and
  `std::expected`). In 3.3.0 it was also true for an equal error. Compare an error with `result == unexpected(other)`.

## 3.3.0

### Added

- `expected` can be compared with an error without `unexpected`: `result == number_error::Empty`. It is false if there is
  a value. Also for `expected<void, E>`.

### Changed

- If `T` and `E` of `expected<T, E>` are the same type, `result == other` compares the value or the error, whichever is
  there (before only the value, like `std::expected`). Use `result == unexpected(other)` or `has_value()` to tell them
  apart.
- An argument of the type `E` is always compared with the error, also if `T` can be compared with it: `result == 1` for
  `expected<double, int>` is true for the error `1`, not for the value `1.0`.

## 3.2.0

### Added

- `expected<T, E>` (also `expected<void, E>`) and `unexpected<E>` in `<mstd/expected.hpp>`: the interface of
  `std::expected` (C++23) in every standard. It never throws, access to a value or an error which is not there is
  checked by `mstd_assert`. `std::expected` converts to it, `to_std()` converts it back.
- Overloads of `strtonum`, `strtounum`, `strtofp`, `strxtonum`, `strctonum` and `strbtonum` which return
  `expected<N, number_error>`, for example `strtonum<int>(text)`. `number_error` tells why there is no number: `Empty`,
  `InvalidCharacter` or `OutOfRange`. The overloads which return `bool` work as before.

## 3.1.0

### Added

- `std::hash` of `flags`, so a set of flags can be a key of `std::unordered_map`, `ordered_map` and other containers.
  Remove your own partial specialization `std::hash<mstd::flags<E>>` for every enum, if you have one (a specialization for
  one enum still works).

## 3.0.0

### Breaking changes

- `flags::operator bool` is `explicit`: `if (value)` and `!value` work as before, `bool b = value;` and `return value;`
  from a function returning `bool` need `static_cast<bool>(value)`. An implicit conversion made `int raw = value;` equal
  1 and `value == 1` true for every non-empty set.
- Module interface units are in `src/module` and are installed to `include/mstd/module` as sources:
  `find_package(mstd COMPONENTS modules)` builds `mstd::modules` in the project that uses it (CMake 3.28+), also when
  mstd was installed without `MSTD_BUILD_MODULES`.
- ENUM macros: only `ENUM`, `ENUM_CLASS`, `ENUM_FLAGS` and `ENUM_CLASS_FLAGS` are left, the variants `_BASE`, `_VALUE`,
  `_STRING` and their combinations are arguments: `ENUM_CLASS_BASE_VALUE_STRING(code, int, (Ok, 200, "OK"))` is
  `ENUM_CLASS((code, int), (Ok, 200, "OK"))`, `ENUM_CLASS_STRING(side, (Left, "left"))` is
  `ENUM_CLASS(side, (Left, , "left"))`.
- `ENUM` has a prefix of the enumerators as the second argument, it can be empty: `ENUM(color, (Red), (Green))` is
  `ENUM(color, , Red, Green)`.
- ENUM macros: `to_string()` is `constexpr` and returns `std::string_view` (`std::string s = to_string(e);` needs
  `std::string(to_string(e))`), the enums have `MinNum` and `MaxNum` (unscoped `ENUM` enums in one scope need different
  prefixes: `ENUM(name, prefix, A, ...)`), `size<E>()` is removed: use `mstd::enum_size<E>()`.
- ENUM macros: `from_string<E>()` returns `std::optional<E>`, `std::nullopt` for an unknown text (it threw
  `std::invalid_argument`), and is `constexpr`: `E e = from_string<E>(text);` needs `.value()`, which throws, or
  `.value_or(E::A)`.
- CLONE macros (`DECLARE_CLONE_FUNC_WITH_DEFINITION`, `CLONE_FUNC_DEFINITION`, ...), the option
  `MSTD_ENABLE_CLONE_FUNC_MACROS` and the component `clone_func_macros` are removed: write `Clone()` with the copy
  constructor (`return new type(*this);`).
- `to_string(flags)` of the set of every bit of `All` is `"All"`.
- `bimap::operator[]` works like `at()`: a missing key is a failed assert (and `std::out_of_range`). It inserted a
  default value, which could replace the pair of another key.
- Values of `ordered_set` are read-only (iterators, `front()`, `at()`, `operator[]`, results of `insert`), like in
  `std::set`: a changed value was not found any more.
- `ordered_set` and `ordered_map`: `insert` and `emplace` move an existing element right before `where` (it was one
  position further when it came from the left), constructors of `ordered_set` skip repeated values
  (`ordered_set { 1, 2, 1 }` is `1, 2`, it was `2, 1`).
- `vec` and `mat` convert to `const T*` only explicitly, use `data()`: `v < w`, `if (v)` and `v + 1` used addresses.
- `operator|` of every enum in the namespace `mstd` is removed, use `MSTD_FLAGS_OPERATORS(E)` or `flags<E>(a) | b`. With
  `using namespace mstd;` it was also chosen for the enums of other libraries (e.g. fmt).
- `stable_vector::erase` returns an iterator to the value moved into the gap (it was always `end()`), so
  `it = values.erase(it);` works in a loop.
- `function_view` is trivially copyable, a moved-from view is not empty.
- `deg_to_rad` and `rad_to_deg` of integers return `double`.
- `refract` returns the zero vector for total internal reflection, like in GLSL.
- `mstd_assert` writes the message to `stderr`. Debug builds of GCC and Clang (without `NDEBUG`) stop at a failed
  assert, like the ones of MSVC, it did nothing there before.
- `event_handler::add_callback` returns `mstd::event_id` (the place of the callback and its version) instead of
  `size_t`: an id of a removed callback does not remove another one which was added in its place. `if (id)` is false for
  the id of no callback.
- `event_handler::add_callback(nullptr)` does not add the callback and returns an empty `event_id` (`invoke()` threw
  `std::bad_function_call` and skipped the next callbacks). `event_handler::events_type` is private.
- `vec` from one scalar is `explicit` and fills every component, like in GLSL: `vec3(2.f)` is `(2, 2, 2)`, it was
  `(2, 0, 0)`. `vec3 v = 2.f;` does not compile.
- `mat` from one scalar is `explicit` and fills the diagonal, like in GLSL: `mat4(1.f)` is identity, it had only the first
  value. `mat4 m = 1.f;` does not compile.
- Conversions which change the size of `vec` and `mat` (also a `vec` to a `mat` with one column) are `explicit`:
  `mat4 * vec3` used `w = 0` and skipped the translation, use `mat4 * vec4(v, 1.f)`. Values missing in a smaller matrix
  are the ones of the identity matrix, like in GLSL: `mat4(mat3)` has 1 in the last place, it was 0.
- `mat::orthographic` takes `near` and `far` with their signs (negative: behind the camera), it used absolute values:
  `near = -1`, `far = 1` gave the depth 0.
- `div_overflow` returns `true` for the division by zero, the result is still the highest or the lowest value.
- `mat::scale(factor)` is the same as `scale(vec(factor))`: it leaves the last value of the diagonal equal to 1 (`w` was
  also scaled, so the division by `w` cancelled the scale). `fill_identity(factor)` gives the old matrix.
- `operator<<` of `vec` and `quat` writes numbers in the format of the stream (`[1, 2.5]`, `std::setprecision`) instead of
  always 6 digits after the point (`1e-7` was `0.000000`).
- Names of the tests are `snake_case` (`TEST(vec, size_names)`), filters of test names have to be changed.

### Added

- `to_string(flags<E>)`: names of the set bits joined with `" | "` from `to_string` of the enum, bits without a name in
  hexadecimal (`"Read | 0x40"`), `"None"` or `"0x0"` for an empty set, `"All"` for every bit of `All`; `operator<<` and `fmt::formatter` of `flags`.
- `ENUM_FLAGS` and `ENUM_CLASS_FLAGS`: enums of bits with `None`, the bits `1, 2, 4, ...` or given values (also of many
  bits), `All` and the operators of `MSTD_FLAGS_OPERATORS`.
- Prefix of `ENUM` and `ENUM_FLAGS`, added to every enumerator: `ENUM_FLAGS(access, TPBRT, Read, Write)` has `TPBRTRead`,
  `TPBRTWrite`, `TPBRTNone` and `TPBRTAll` (the texts are without the prefix).
- Enumerators of the `ENUM*` macros do not need parentheses: `ENUM_CLASS(color, Red, (Green, 5))`.
- `mstd::enum_items<E>`: values and texts of the enumerators of an enum of the macros.
- `to_string(flags)` prefers a name of many bits: `(Edit, Read | Write)` of an enum of the macros gives `"Edit | Run"`.
- `mstd::enum_all<E>`, `enum_none<E>`, `enum_min_num<E>`, `enum_max_num<E>` and `enum_values<E>`: properties of an enum
  used by `enum_range`, `enum_size` and `to_string(flags)`, specialize them for hand-written enums with other names. An
  enum without them, but with `to_string` and a fixed underlying type, has its named values from -128 to 255.
- Rotations of `mat` and `quat` are `constexpr` with GCC since C++20 (like `length()`), other compilers when they have
  `constexpr` `<cmath>`.
- `mstd::enum_size<E>()`: number of the named values of an enum (the values of `enum_range`).
- `MSTD_FLAGS_OPERATORS(E)`: operators `|`, `&`, `^` and `~` of the bits of an enum which give `flags<E>`.
- Binary operators of `flags` accept a bit on either side (`E::A | flags`).
- `<mstd/enums.hpp>`: `enum_range<E>` (`for (const auto value : mstd::enum_range<E>)`) over the bits of `All` or the
  values from `MinNum` to `MaxNum` without the ones for which `to_string` returns `"UNKNOWN"`, `is_bits_enum_v` and
  `is_enumeration_v`.
- C++26: reasons of deleted functions (`function_view` of temporaries), messages of `static_assert` with the wrong value
  (swizzle components, `get<I>()`, `std::tuple_element`), `constexpr` `function_view` of functors and member functions,
  pack indexing in `function_traits`. With the reflection of GCC 16 (`-freflection`) `<mstd/enum_reflection.hpp>`:
  `mstd::to_string(value)` and `mstd::enum_values<E>` of any enum, `enum_range` of enums without `All`, `MinNum` and
  `MaxNum`.
- `MSTD_ENABLE_THREAD_SANITIZER` (tests with ThreadSanitizer), its preset and CI job, preset `linux-clang-sanitizers`.
- A test of the library without exceptions (`-fno-exceptions`), also with the ENUM macros.
- `flags`, `enum_range` and `enum_size` of enums with `bool` as the underlying type.
- Examples (`examples/`, run as tests), presets and CI jobs of C++26 (GCC 16, Clang 23, MSVC `/std:c++latest`), target
  `mstd_header_check`, `tools/verify/verify.py` (checks of CI locally), `tools/patch/make_patch.py`,
  `tools/coverage/check_coverage.py` (minimal coverage in CI), `tools/update_version.py --keep-date` (and the date of the
  last update), IntelliSense modes of Visual Studio in the presets.
- Minimal versions of the compilers in `README.md`, tested in CI.

### Changed

- Code style of the standard of MAIPA01 libraries: `snake_case` variables, parameters and members, clang-format
  without indentation of preprocessor directives, clang-tidy with `clang-analyzer` checks.
- `make_function_view<&function>()` stores the function as a template argument (like `member<&function>`), so it is
  called directly.
- `operator==` of `bimap`, `ordered_map` and `stable_vector` and the order of `stable_vector` compare only the values and
  their order (or ids), not the internal maps, which always agree with them.
- `event_handler::invoke()` does not copy the callbacks and does not allocate. A callback with a state (`mutable` lambda)
  keeps it between invocations (a copy was called before). `event_handler` is not marked `constexpr` (`std::function` is
  not).
- The coverage report has every test program and example, the test of the version compares `config.hpp` with the
  version of the CMake project.

### Fixed

- `event_handler` is movable: a move copied the callbacks and left them in the source.
- Copies of `id_manager` are not `noexcept`: they allocate, so `std::bad_alloc` terminated the program.
- `~flags` of an enum with a signed underlying type keeps the highest bit.
- `stable_vector`: `push_back` is amortized O(1) (it was O(n), 100 thousand values took seconds), vectors of floating
  points can be compared in C++20, `insert_at(id, v[0], count)` and `resize(count, v[0])` do not read a freed value,
  `erase(first, last)` erases exactly the values of the range, `try_at` and `try_get` do not assert.
- `v /= v[0]`, `m *= m[0][0]`, `v.set_swizzle<'y', 'x'>(v)` and other operations with a component of the changed `vec`,
  `mat` or `quat` use its value from before the operation.
- `quat::to_radians()` and `to_euler_angles()` for a pitch of 90 degrees (it was NaN or a wrong rotation).
- `remap` of integers does not divide first (`remap(5, 0, 10, 0, 5)` was 0) and does not overflow.
- `strtofp` is correctly rounded (the last bits were wrong for half of the numbers), a number too big for the type gives
  `false` instead of an infinity.
- Hashes of `vec`, `mat`, `quat` and `hash_append`: close values had equal hashes (65 thousand different ones for a
  million points of a grid).
- `function_view` with a `noexcept` signature compiles with Clang before 18.
- `ordered_map[key]` and `emplace` with values which can only be moved (`std::unique_ptr`).
- Values moved from the same container: `map.insert(where, std::move(*map.find(key)))` and
  `stable_vector::insert_at(id, std::move(v[id]))` cleared the value. `stable_vector::insert_at(end(), value)` uses the
  first free id, it read an id outside of the table.
- `function_view<void(Args...)>` of a function which returns a value compiles (the result is dropped, like in
  `std::function`). A view created from another view with the same arguments (e.g. `function_view<int(int)>` from
  `function_view<int(int) noexcept>`) refers to its function and not to the view. `std::function` and functors with a
  static `operator()` (C++23) can be called by a view with a `const` signature.
- `function_view` of functors with a template or overloaded `operator()`: `auto` lambdas, `std::less<>`, results of
  `std::bind`.
- `stable_vector<bool>` and `ordered_set<bool>` work like with other types: `values[id]` is `bool&`, `data()` is `bool*`.
  `operator[]` did not compile or returned a reference to a temporary, because `std::vector<bool>` packs bits.
- `angle_between` is exact for small angles (an angle of 0.0001 was 0 for `float`).
- `is_equal` of equal infinities is `true` and of `-1` and the highest unsigned integer `false`.
- `add_overflow` and the others with NaN or a too big floating point: the conversion to the integer was undefined, now
  the function returns `true` and the result is clamped (0 for NaN).
- `concat` and `concat_to`: `nullptr` is an empty string (it crashed), appending in a loop is amortized O(1), they accept
  `const unsigned char*` and `const signed char*`.
- `is_eq_arithmetic_v` and `is_neq_arithmetic_v` of integers in C++20 with Clang before 18.
- `stable_vector::insert(first, last)` with iterators which can be read only once (`std::istream_iterator`): only one value
  was inserted.
- `quat::normalize()` of the zero quaternion in device code leaves it unchanged (it was NaN), like on the host.
- Division of integers by zero does not stop the program: `ivec / ivec` and `mod` leave the component unchanged, `remap`
  of an empty range gives `expected_start`.
- `ordered_map`, `ordered_set` and `bimap` stay consistent if an insertion throws (e.g. `std::bad_alloc`): inserting one
  element changes nothing then.
- `operator<<` of `mat` writes 8-bit integers as numbers and uses the precision of the stream.
- `mat::rot` of a zero axis is identity, like for `quat::rotation` (the matrix was scaled by the cosine of the angle).
- Inverse and determinant of 4x4 matrices are about 25 times faster. `ordered_map` and `ordered_set` recalculate the
  indexes once for an inserted range (it was after every element). Erasing from the beginning of a big `bimap` is about 15
  times faster.

## 2.1.2

### Added

- `tools/update_version.py vX.Y.Z`: sets the version in every place that holds it and adds its section to this file.

### Changed

- Module interface units moved to `src/modules` (installed to `include/mstd/modules` without subfolders).

### Fixed

- `event_handler::invoke()` accepts lvalues: the event signature is `void(Args...)` (it was `void(Args&&...)`, so
  `event_handler<int>` could be invoked only with rvalues).
- `event_handler<T&&>` with many callbacks: every callback except the last one gets its own copy of the argument, so
  a callback that moves from it no longer leaves a moved-from value for the next ones.

## 2.1.1

### Fixed

- CMake: mstd includes its own `cmake/*.cmake` files by full path, so a parent project with a module of the same name
  (e.g. its own `cmake/third_party.cmake`) no longer replaces it (fmt was not downloaded). mstd no longer changes
  `CMAKE_MODULE_PATH`.

## 2.1.0

### Added

- `vec::width()`, `vec::height()` and `vec::depth()`: other names of `x()`/`r()`, `y()`/`g()` and `z()`/`b()` (e.g. for
  sizes). Swizzling keeps `x y z w`, `r g b a` and `s t p q`, `'w'` is the 4th component.
- `vec::s()`, `t()`, `p()`, `q()`: texture coordinates like in GLSL (other names of `x()`, `y()`, `z()`, `w()`), also in
  swizzling (`v.swizzle<'t', 's'>()`).
- `vec::u()` and `vec::v()`: texture coordinates (other names of `x()` and `y()`), also in swizzling.
- Structured bindings of `vec`: `auto [x, y, z] = v;` (`std::tuple_size`, `std::tuple_element` and `vec::get<I>()`).
- Structured bindings of `mat` give its columns: `auto [c0, c1] = m;` (`mat::get<I>()`). `quat` already supported
  `auto [s, v] = q;` (public members).

## 2.0.0

The ABI and parts of the API changed, so the major version was increased (the installed package is compatible only with
the same major version - `SameMajorVersion`).

### Breaking changes

- C++ standard is detected automatically (`__cplusplus` / `_MSVC_LANG`), `MSTD_ENABLE_CXX20` option, define and
  `mstd::CXX20` component were removed. C++17 is still the minimum, older standards fail with `#error`.
- Fixed names: `clampped` → `clamped` (`vec`, `mat`), `from_euler_angels` → `from_euler_angles` (`quat`),
  `frustrum` → `frustum`, `symetric_frustrum` → `symmetric_frustum`, `ortographic` → `orthographic`,
  `symetric_ortographic` → `symmetric_orthographic`, `symetric_screen` → `symmetric_screen` (`mat`).
- `mat` stores columns as `vec<R, T>`: `operator[]` returns `column_type&` (`mat_column` and `const_mat_column` proxy
  classes were removed). The memory layout is the same (column-major, `sizeof(mat4) == 16 * sizeof(float)`).
- `quat * vec` treats the vector as pure quaternion `(0, v)` (it replaced the quaternion before).
- `mat::view` / `mat::look_at` return the correct right-handed view matrix (translation uses dot products and
  `look_at` normalizes the right vector).
- `mat::rot(axis, angle)` returns the standard rotation matrix (the same as `mat::rot(quat::rotation(axis, angle))`).
- Containers (`ordered_set`, `ordered_map`, `bimap`) have no rvalue overloads of lookup functions (`contains`, `find`,
  `at`, `erase`, const `operator[]`), the `const&` overloads accept temporaries. `bimap::find` and `find_value` return
  `const_iterator` (as before, `iterator` was already read-only).
- `function_view::invoke` and `operator()` take the arguments of the signature (like `std::function_ref`), so lvalues
  can be passed to by-value parameters.
- `bimap<Key, T, Map>` is `base_bimap<Key, T, KeyMap, ValueMap = KeyMap>`. `bimap` (`std::map`), `unordered_bimap`
  (`std::unordered_map`) and `ordered_bimap` (`ordered_map`) are aliases with separate comparison (`KeyCompare`,
  `ValueCompare`) or hash and equality (`KeyHash`, `KeyEqual`, `ValueHash`, `ValueEqual`) of keys and values and an
  allocator, e.g. `bimap<std::string, int, std::less<>, std::greater<int>>`.
- `bimap` values are read-only (`at`, `at_value`, `operator[]`, `insert`, `emplace` return const references), changing
  them would break the inverted map; use `insert` to change a value.
- `strtonum`/`strtounum` (and `strxtonum`, `strctonum`, `strbtonum`) check the value range of the result type instead of
  a (wrong) maximal number of digits, e.g. `"0xFFFF"` fits `uint16_t`, `"0xFF"` does not fit `int8_t`.
- `swap_endians` is a template for every integral type (uses `std::byteswap` in C++23).
- `function_view` of a member function takes it as a template argument (like `std::function_ref` with `std::nontype`
  of C++26): `function_view<int(int)>(mstd::member<&type::function>, &object)` or
  `mstd::make_function_view<&type::function>(&object)`. The constructors and assignments with a member function pointer
  or a `std::pair` were removed. The call is direct (inlined, compilers see that it is not virtual) and `function_view`
  has the size of 2 pointers (was 6, no virtual destructor and no buffer of member function pointers).
- `mat` printed by `operator<<` uses ASCII brackets instead of code page 437 characters.
- `MSTD_VERSION_INT` is `major * 10000 + minor * 100 + patch`.
- CMake package files are installed to `<prefix>/lib/cmake/mstd` (found on all platforms by `find_package`).
- CMake components are snake_case: `no_assert_on_release`, `for_each_macros`, `enums_macros`, `clone_func_macros`,
  `extra_macros` (targets `mstd::<component>`), `modules`.
- Macros use `__VA_OPT__` in C++20 and newer (up to 1024 elements) and argument counting in C++17 (ISO C++17,
  `-Wpedantic` clean, up to 128 elements);
  `DO_FOR_EACH(func, ...)`, `DECLARE_CLONE_FUNC_WITH_DEFINITION(...)` and other clone macros accept an empty field
  list; MSVC needs `/Zc:preprocessor` (`#error` otherwise).
- `_MSTD_CONSTEXPR17` and `_MSTD_TYPENAME17` were removed (always `constexpr` / `typename`).

### Added

- C++20 modules: `import mstd;` and `import mstd.<part>;` (`MSTD_BUILD_MODULES`, target `mstd::modules`; Clang, MSVC,
  GCC 15+).
- CUDA support: `vec`, `mat`, `quat` and math functions are `__host__ __device__` (nvcc, clang CUDA, HIP).
- C++23: `mat[column, row]`, `std::byteswap`, constexpr `<cmath>` functions (`fract`, `vec::mod`).
- `mstd::pi_v<T>` and `mstd::pi` (`M_PI` from `<math.h>` is not used anymore).
- `vec::data()`, `mat::data()`, constexpr `vec` (C++17) and most of `vec`/`mat`/`quat` operations (C++20).
- `mstd::assert_logger` alias.
- HIP support (`MSTD_BUILD_HIP_TESTS`) and device fast paths: `rsqrtf`/`rsqrt` in `normalize()`, `sincosf`/`sincos` in
  rotations, `__saturatef` in `saturate(float)`, `mstd::ldg()` read-only cache loads of scalars, enums, `vec`, `mat`
  and `quat`.
- Doxygen documentation of every function and type, grouped by folders and headers (`mstd` → `arithmetic` → `vec`...);
  coverage report and badge published on GitHub Pages together with the documentation.
- `is_eq_arithmetic_v<A, B>` / `is_neq_arithmetic_v<A, B>` have a default epsilon in C++20 (same usage in every
  standard).
- `std::hash` and `fmt::formatter` specializations of `vec`, `mat` and `quat` (format specification is applied to every
  value, e.g. `fmt::format("{:.2f}", v)`).
- `vec::swizzle<Cs...>()` and `vec::set_swizzle<Cs...>(v)`: components by name (`x y z w` or `r g b a`) or index, e.g.
  `v.swizzle<'z', 'y', 'x'>()`, `v.swizzle<3, 0>()`, `v.set_swizzle<'x', 'w'>(ivec2(1, 2))` (repeated components are
  allowed only when reading).
- Heterogeneous lookup in `ordered_set`, `ordered_map` and `bimap` (`find`, `contains`, `at`, `erase`, `*_value`):
  with a transparent comparator or hash (`std::less<>`, `mstd::string_hash` + `std::equal_to<>`) e.g. a
  `std::string_view` is looked up without creating a `std::string`. `ordered_set`/`ordered_map` have `Hash` and
  `KeyEqual` template parameters (`std::unordered_map` needs C++20 for it, `std::map` with `std::less<>` works in
  C++17); `bimap<K, V, std::less<>, std::less<>>` looks up both keys and values heterogeneously in C++17.
- `function_view` like `std::function_ref`: const signatures (`function_view<int(int) const>` calls the functor or the
  parent as const and accepts only a const `operator()` or a const member function), the parent of a member function
  by reference (`function_view<int(int)>(mstd::member<&type::function>, object)`, temporaries are not allowed), a free
  function known at compile time (`function_view<int(int)>(mstd::member<&function>)`) and deduction guides
  (`function_view view(&function)`, `function_view view(mstd::member<&type::function>, object)`).
- `function_view`: calling an empty view or a null parent asserts in debug builds (`assert`, `mstd_assert` uses
  `function_view` itself).
- `mstd::make_function_view` deduces the signature: `make_function_view(function)`, `make_function_view(functor)`,
  `make_function_view<&function>()` and `make_function_view<&type::function>(&object)` (without cv and ref qualifiers,
  with `noexcept`).
- Allocators in `ordered_set`, `ordered_map`, `stable_vector` and bimaps like in the STL: `Allocator` template parameter
  (`std::allocator<value_type>` by default, rebound for the internal maps and tables), `allocator_type`, `pointer`,
  `const_pointer`, `get_allocator()` and constructors taking the allocator (empty, copy, move, initializer list,
  range, count); `ordered_set::key_type`, `hash_function()` and `key_eq()` of `ordered_set`/`ordered_map`.
- `operator<=>` (C++20) / `<`, `<=`, `>`, `>=` (C++17) of `ordered_set`, `ordered_map` and `bimap`: lexicographical
  comparison in insertion order.
- `MSTD_ENABLE_ALIGNED_TYPES` (CMake option, component `aligned_types`): 16-byte alignment of `vec`/`mat`/`quat` with
  size multiple of 16 bytes, 128-bit `mstd::ldg` loads in CUDA/HIP.
- `MSTD_ENABLE_SANITIZERS`, `MSTD_BUILD_FUZZERS` (libFuzzer targets of number parsing and containers) and
  `MSTD_BUILD_BENCHMARKS` (Google Benchmark); CI jobs for sanitizers, fuzzing, aligned types and benchmarks, release
  workflow publishing packages for `vX.Y.Z` tags.
- Tests: memory layout, constexpr, edge sizes (`mat<1, 1>`), projections, CUDA kernels, modules, regressions of fixed
  bugs; GitHub Actions: GCC, Clang, Apple Clang, MSVC, clang-cl × C++17/20/23, modules, CUDA, install, clang-tidy,
  clang-format, coverage and documentation deploy to GitHub Pages.

### Fixed

- `add_overflow`, `sub_overflow`, `mul_overflow` and `div_overflow` take the operands by value: GCC 13.2 reported an
  overflow when the result was also an operand (`mul_overflow(res, 10, res)`), so `strtonum` failed for the maximal
  values of types (e.g. `"0xFFFF"` into `uint16_t`).
- `config.hpp` did not compile with the traditional MSVC preprocessor (C1112, more than 127 macro parameters), it is
  used e.g. by the dependency scan of modules.
- C++ modules with GCC: `std::hash` and `fmt::formatter` of `vec`/`mat`/`quat` are defined in the module purview
  (`<mstd/vec_specializations.hpp>`, ...), GCC discards them in the global module fragment; `trim` uses loops
  (`std::find_if` crashed GCC 14 in modules).
- Modules with MSVC (C5244, `#include` in the purview).
- `function_view` with a `noexcept` signature could not be created from an lvalue (e.g. a variable) of a `noexcept`
  function pointer.
- Tests: floats are compared with a tolerance (`EXPECT_FLOAT_NEAR`), results of Apple libm differ by a few ULPs.
- Tests: precompiled header of the C++ tests with GCC when HIP (Clang) is enabled, `quat` test compared a rounding
  error (`7.6e-9` with Apple libm) with exactly 0, MSVC warning C4756 of constant float overflow.
- `mstd_assert` in C++17 with clang-cl used `__FUNCSIG__` (`-Wlanguage-extension-token` with `-Wpedantic`), Clang
  uses `__PRETTY_FUNCTION__` now.
- Library did not compile with GCC/Clang (`function_view` with `nullptr_t`, missing includes, `memset` on non-trivial
  type, `fmt/chrono.h` include) and with MSVC without `/Zc:__cplusplus` (C++ version check).
- CMake forced `-Werror`, `/WX`, `-static`, `-flto`, `/fp:fast`, precompiled headers and coverage flags on users of the
  library; installed package exported source include directories; package config was not found on Linux.
- `mul_overflow` gave wrong results for negative numbers, all overflow functions work for mixed signed/unsigned types.
- `mat`: wrong 4×4 determinant (wrong element checked), reading past the end of the table in pointer constructors,
  wrong width of cells in `operator<<`, sub-matrix functions made `mat<1, N>` impossible to use.
- `vec::angle_between` returned NaN for (almost) parallel vectors, `is_normalized` compared floats exactly.
- `bimap::insert` threw when the new pair conflicted with two different pairs, `operator[]` did not compile for
  different key and value types, `ordered_bimap` did not compile with clang < 19.
- `stable_vector::resize` (shrinking) and `insert(value, count)` with many free slots overflowed indexes,
  `insert_at(iterator, value, count)` did not compile.
- `ordered_set::emplace` added duplicates.
- `event_handler` moved the same arguments into every callback.
- `function_view` could not be created from a const functor or const object pointer.
- `mstd_assert` and `MSTD_*_ASSERT_BASE` needed `__VA_OPT__` (do not work in C++17 MSVC), `MSTD_LOG_ASSERT_BASE`
  was a bare `if` (dangling `else`); `<filesystem>` is not needed anymore.
- `clear_terminal` used `system()` on Linux/macOS (now ANSI escape codes), `get_terminal_size` returned garbage when
  the output is not a terminal, `Windows.h` macros defined by the user were undefined.
- Namespace scope `static` constants were changed to `inline constexpr` (one definition in every translation unit,
  required by modules).
- `stable_vector::insert_at` on a free id after other inserts corrupted the id table (found by fuzzing), a smaller id
  than `size()` underflowed the number of new ids.
- `ordered_set`/`ordered_map`/`bimap` `erase` (and `insert` of an existing element) used a reference to the erased
  element after it was destroyed, e.g. `map.erase(map.begin()->first)`; existing elements are moved without
  reallocation now.
- `function_view` could not be called with lvalue arguments of by-value parameters and could not be created from a
  function pointer variable.
- `ordered_map::at` did not compile (missing `<mstd/assert.hpp>` include).
- `function_traits` of `volatile && noexcept` member function pointers derived from itself (missing traits).
- `stable_vector::empty_slots()` was `constexpr` in C++17 although it calls non-constexpr functions.
- `.clang-tidy` was not valid YAML (checks were ignored) and clang-tidy was attached to an INTERFACE target, so it never
  ran.

/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _MSTD_MSTD_HPP_
#define _MSTD_MSTD_HPP_

#include <mstd/config.hpp>

/**
 * @defgroup mstd mstd
 * @brief Maipa's Standard Library: header-only extensions of the standard library (<mstd/mstd.hpp>) for C++17, 20, 23 and 26.
 * @details The interface is the same in every standard, newer ones only add to it (concepts, constexpr, reflection).
 * This header includes every other one except <mstd/enum_reflection.hpp> (reflection of C++26). They can be included
 * separately: a header of a folder (e.g. <mstd/containers.hpp>) or a single one (e.g. <mstd/bimap.hpp>).
 */

/**
 * @defgroup mstd_main main
 * @ingroup mstd
 * @brief Configuration and preprocessor utilities.
 */

/// @brief Maipa's Standard Library.
namespace mstd {}

/// @brief Implementation details.
namespace mstd::utils {}

// #define MSTD_DISABLE_ASSERT_ON_RELEASE	-> makes every assert in this library (void)0 on release builds
// #define MSTD_ENABLE_FOR_EACH_MACROS		-> enables FOR_EACH macros
// #define MSTD_ENABLE_ENUMS_MACROS			-> enables ENUM macros
// #define MSTD_ENABLE_EXTRA_MACROS			-> enables external macros

#include <mstd/arithmetic.hpp>
#include <mstd/containers.hpp>
#include <mstd/events.hpp>
#include <mstd/functions.hpp>
#include <mstd/macros.hpp>
#include <mstd/management.hpp>
#include <mstd/string.hpp>
#include <mstd/terminal.hpp>
#include <mstd/utils.hpp>

#endif

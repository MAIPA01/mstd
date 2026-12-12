/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_TERMINAL_LIBS_HPP_
	#define _MSTD_TERMINAL_LIBS_HPP_

	#include <mstd/config.hpp>

	#include <cstdio>
	#include <cstdlib>
	#include <iostream>

	#ifdef _WIN32
		#ifndef WIN32_LEAN_AND_MEAN
			#define WIN32_LEAN_AND_MEAN
			#define _MSTD_UNDEF_LEAN_AND_MEAN
		#endif
		#ifndef NOMINMAX
			#define NOMINMAX
			#define _MSTD_UNDEF_NOMINMAX
		#endif

		#include <Windows.h>

		#ifdef _MSTD_UNDEF_LEAN_AND_MEAN
			#undef WIN32_LEAN_AND_MEAN
			#undef _MSTD_UNDEF_LEAN_AND_MEAN
		#endif
		#ifdef _MSTD_UNDEF_NOMINMAX
			#undef NOMINMAX
			#undef _MSTD_UNDEF_NOMINMAX
		#endif
	#elif defined(__unix__) || defined(__APPLE__)
		#include <sys/ioctl.h>
		#include <unistd.h>
	#endif
#endif

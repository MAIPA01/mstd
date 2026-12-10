/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_TERMINAL_MANAGEMENT_HPP_
	#define _MSTD_TERMINAL_MANAGEMENT_HPP_

	#include <mstd/config.hpp>

	#include <mstd/terminal_types.hpp>

/**
 * @defgroup mstd_terminal_management terminal_management
 * @ingroup mstd_terminal
 * @brief Terminal size and clearing (<mstd/terminal_management.hpp>).
 * @{
 */
namespace mstd {
	/// @brief Width and height of the terminal in characters (0 if unknown).
	inline void get_terminal_size(int& width, int& height) {
		width  = 0;
		height = 0;
	#ifdef _WIN32
		CONSOLE_SCREEN_BUFFER_INFO csbi {};
			if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi) != 0) {
				width  = csbi.srWindow.Right - csbi.srWindow.Left + 1;
				height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
			}
	#elif defined(__unix__) || defined(__APPLE__)
		winsize w {};
			if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) {
				width  = static_cast<int>(w.ws_col);
				height = static_cast<int>(w.ws_row);
			}
	#endif
	}

	/// @brief Clears the terminal screen and scrollback.
	inline void clear_terminal() {
	#ifdef _WIN32
		std::ignore = std::system("cls"); // Windows: clears screen and history
	#else
		std::cout << "\033[2J\033[3J\033[H" << std::flush; // ANSI: clears screen, scrollback and moves cursor home
	#endif
	}
} // namespace mstd

/// @}

#endif
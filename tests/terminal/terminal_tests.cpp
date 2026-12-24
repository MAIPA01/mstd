#include <gtest/gtest.h>
#include <mstd/terminal.hpp>
#include <pch.hpp>

#ifdef __linux__
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#endif

namespace mstd::test {
	TEST(terminal, get_size_valid_values) {
		int w = -1;
		int h = -1;

		get_terminal_size(w, h);

		EXPECT_GE(static_cast<unsigned int>(w), 0);
		EXPECT_GE(static_cast<unsigned int>(h), 0);

		// std::cout << "[ INFO ] Detected Terminal Size: " << w << "x" << h << std::endl;
	}

	TEST(terminal, clear_terminal_execution) {
		EXPECT_NO_THROW({ clear_terminal(); });
	}

	TEST(terminal, get_size_consistency) {
		int w1 = 0, h1 = 0;
		int w2 = 0, h2 = 0;

		get_terminal_size(w1, h1);
		get_terminal_size(w2, h2);

		EXPECT_EQ(w1, w2);
		EXPECT_EQ(h1, h2);
	}

#ifdef __linux__
	TEST(terminal, size_of_a_terminal) {
		// a pseudoterminal instead of the standard output, which is usually not a terminal in tests
		const int controller = posix_openpt(O_RDWR | O_NOCTTY);
			if (controller < 0 || grantpt(controller) != 0 || unlockpt(controller) != 0) { GTEST_SKIP() << "no terminals"; }
		const int terminal = open(ptsname(controller), O_RDWR | O_NOCTTY);
		ASSERT_GE(terminal, 0);
		winsize size {};
		size.ws_col = 123;
		size.ws_row = 45;
		ASSERT_EQ(ioctl(terminal, TIOCSWINSZ, &size), 0);

		std::cout.flush();
		std::fflush(stdout);
		const int saved = dup(STDOUT_FILENO);
		ASSERT_GE(dup2(terminal, STDOUT_FILENO), 0);
		int width  = 0;
		int height = 0;
		get_terminal_size(width, height);
		dup2(saved, STDOUT_FILENO);
		close(saved);
		close(terminal);
		close(controller);

		EXPECT_EQ(width, 123);
		EXPECT_EQ(height, 45);
	}
#endif
} // namespace mstd::test

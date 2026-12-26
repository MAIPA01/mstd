#include <gtest/gtest.h>
#include <functional>
#include <mstd/function_view.hpp>
#include <pch.hpp>
#include <type_traits>

namespace mstd::tests {
	int free_func(const int x) { return x * 2; }

	int free_func_noexcept(const int x) noexcept { return x * 2; }

	struct Mock {
		int val = 10;

		int mem_const(const int x) const { return val + x; }

		int mem_noexcept(const int x) const noexcept { return val + x; }

		int mem_volatile(const int x) const volatile { return val + x; }

		int mem_ref(const int x) const& { return val + x; }

		int mem_mutable(const int x) { return val += x; }
	};

	TEST(function_view, free_function) {
		const function_view<int(int)> fv(free_func);
		EXPECT_EQ(fv(5), 10);

		const function_view<int(int)> fv2 = free_func;
		EXPECT_EQ(fv2(5), 10);
	}

	TEST(function_view, lambda_support) {
		auto lambda = [](const int x) { return x + 1; };
		function_view<int(int)> fv(lambda);
		EXPECT_EQ(fv(10), 11);

		auto other_lambda = [](const int x) { return x + 2; };
		fv				  = other_lambda;
		EXPECT_EQ(fv(10), 12);

		int offset	  = 100;
		auto stateful = [offset](const int x) { return x + offset; };

		const function_view<int(int)> fv_stateful(stateful);
		EXPECT_EQ(fv_stateful(5), 105);
	}

	TEST(function_view, noexcept_constraint) {
		using fv_noexcept = function_view<int(int) noexcept>;

		const fv_noexcept v1(free_func_noexcept);
		EXPECT_EQ(v1(5), 10);

		static_assert(!std::is_constructible_v<fv_noexcept, decltype(free_func)>,
		  "Should not allow non-noexcept function in noexcept view");

		static_assert(utils::is_valid_free_function_v<decltype(free_func_noexcept), int(int) noexcept, int, int>);
		static_assert(!utils::is_valid_free_function_v<decltype(free_func), int(int) noexcept, int, int>);
	}

	TEST(function_view, const_member_function) {
		Mock m;

		using f_const_sig = int(int) const;
		static_assert(is_same_function_v<decltype(&Mock::mem_const), f_const_sig>);

		m.val	  = 50;

		using Sig = int(int);

		function_view<Sig> fv(member<&Mock::mem_const>, &m);
		EXPECT_EQ(fv(10), 60);

		const Mock& const_mock = m;
		fv					   = function_view<Sig>(member<&Mock::mem_const>, &const_mock);

		m.val				   = 100;
		EXPECT_EQ(fv(10), 110);

		// the member function is a template argument: a different object or function is a different view
		Mock other;
		EXPECT_TRUE(fv == function_view<Sig>(member<&Mock::mem_const>, &m));
		EXPECT_FALSE(fv == function_view<Sig>(member<&Mock::mem_const>, &other));
		// a member function with other code: MSVC (/OPT:ICF) merges functions with identical code (like mem_const and
		// mem_ref), then their views compare equal
		EXPECT_FALSE(fv == function_view<Sig>(member<&Mock::mem_mutable>, &m));
	}

	TEST(function_view, make_function_view) {
		Mock m;
		m.val				   = 5;

		// member functions, the signature is deduced without cv/ref qualifiers but with noexcept
		const auto member_view = make_function_view<&Mock::mem_const>(&m);
		static_assert(std::is_same_v<decltype(member_view), const function_view<int(int)>>);
		EXPECT_EQ(member_view(1), 6);

		const auto member_noexcept = make_function_view<&Mock::mem_noexcept>(&m);
		static_assert(std::is_same_v<decltype(member_noexcept), const function_view<int(int) noexcept>>);
		EXPECT_EQ(member_noexcept(2), 7);

		// free functions: pointer, reference and compile-time
		const auto free_view = make_function_view(free_func);
		static_assert(std::is_same_v<decltype(free_view), const function_view<int(int)>>);
		EXPECT_EQ(free_view(3), 6);
		EXPECT_EQ(make_function_view(&free_func_noexcept)(4), 8);
		auto* const noexcept_ptr								 = &free_func_noexcept;
		const function_view<int(int) noexcept> from_noexcept_ptr = noexcept_ptr; // lvalue of a noexcept pointer
		EXPECT_EQ(from_noexcept_ptr(1), 2);
		static_assert(std::is_same_v<decltype(make_function_view<&free_func_noexcept>()), function_view<int(int) noexcept>>);
		EXPECT_EQ(make_function_view<&free_func>()(5), 10);

		// functors (they have to outlive the view, temporaries are deleted)
		int offset			   = 1;
		auto lambda			   = [&offset](const int x) { return x + offset; };
		const auto lambda_view = make_function_view(lambda);
		static_assert(std::is_same_v<decltype(lambda_view), const function_view<int(int)>>);
		offset = 10;
		EXPECT_EQ(lambda_view(1), 11);
	}

	TEST(function_view, copy_and_move_semantics) {
		const function_view<int(int)> v1 = free_func;

		// Copy
		function_view<int(int)> v2		 = v1;
		EXPECT_EQ(v2(5), 10);

		// Move
		const function_view<int(int)> v3 = std::move(v2);
		EXPECT_EQ(v3(10), 20);

		EXPECT_EQ(v1(5), 10);
	}

	TEST(function_view, reassignment) {
		function_view<int(int)> fv = free_func;
		EXPECT_EQ(fv(5), 10);

		auto lambda = [](const int x) { return x * x; };

		fv			= lambda;
		EXPECT_EQ(fv(5), 25);
	}

	TEST(function_view, const_and_volatile_validation) {
		using ValidSig	  = int(int);
		using ConstSig	  = int(int) const;
		using VolatileSig = int(int) volatile;

		static_assert(utils::is_valid_function_view_function_v<ValidSig>);
		static_assert(utils::is_valid_function_view_function_v<ConstSig>,
		  "const signatures are allowed (like std::function_ref)");
		static_assert(!utils::is_valid_function_view_function_v<VolatileSig>,
		  "function_view should not allow volitale-qualified function types as its template argument");
	}

	// a const signature calls the functor or parent as const (like std::function_ref)
	TEST(function_view, const_signature) {
		using ConstView = function_view<int(int) const>;

		int calls		= 0;
		auto counter	= [&calls](const int x) { return x + ++calls; }; // const operator()
		auto mutable_fn = [calls](const int x) mutable { return x + ++calls; };
		static_assert(std::is_constructible_v<ConstView, decltype(counter)&>);
		static_assert(!std::is_constructible_v<ConstView, decltype(mutable_fn)&>);
		static_assert(std::is_constructible_v<function_view<int(int)>, decltype(mutable_fn)&>);

		const ConstView view = counter;
		EXPECT_EQ(view(1), 2);

		Mock m;
		m.val = 1;
		static_assert(std::is_constructible_v<ConstView, member_t<&Mock::mem_const>, Mock*>);
		static_assert(!std::is_constructible_v<ConstView, member_t<&Mock::mem_mutable>, Mock*>); // not const
		EXPECT_EQ(ConstView(member<&Mock::mem_const>, m)(1), 2);
		EXPECT_EQ(ConstView(free_func)(2), 4);
	}

	TEST(function_view, function_ref_constructors) {
		Mock m;
		m.val = 3;

		// parent by reference, temporaries are not allowed
		const function_view<int(int)> by_reference(member<&Mock::mem_const>, m);
		EXPECT_EQ(by_reference(1), 4);
		static_assert(!std::is_constructible_v<function_view<int(int)>, member_t<&Mock::mem_const>, Mock&&>);

		// free function known at compile time
		const function_view<int(int)> constant(member<&free_func>);
		EXPECT_EQ(constant(2), 4);

		// deduction guides
		function_view from_pointer(&free_func_noexcept);
		static_assert(std::is_same_v<decltype(from_pointer), function_view<int(int) noexcept>>);
		function_view from_constant(member<&free_func>);
		static_assert(std::is_same_v<decltype(from_constant), function_view<int(int)>>);
		function_view from_member(member<&Mock::mem_noexcept>, &m);
		static_assert(std::is_same_v<decltype(from_member), function_view<int(int) noexcept>>);
		function_view from_member_reference(member<&Mock::mem_const>, m);
		static_assert(std::is_same_v<decltype(from_member_reference), function_view<int(int)>>);
		EXPECT_EQ(from_member(1), 4);

		// null function pointer: empty view (like std::function)
		int (*null_func)(int) = nullptr;
		const function_view<int(int)> empty(null_func);
		EXPECT_FALSE(empty);
		static_assert(!std::is_convertible_v<function_view<int(int)>, bool>, "operator bool is not explicit");
	}

	TEST(function_view, member_function_noexcept_validation) {
		using SigNoexcept = int(int) noexcept;

		static_assert(utils::is_valid_member_function_v<decltype(&Mock::mem_noexcept), SigNoexcept, int, int>);

		static_assert(!utils::is_valid_member_function_v<decltype(&Mock::mem_const), SigNoexcept, int, int>);
	}

	// function_view eq test
	struct SaveFunctionViewMock {
		mstd::function_view<int(int)> saved_func = nullptr;
	};

	struct SetSelfFunctionViewMock {
		int a = 0;

		int function(const int x) const { return x + a; }

		void set_function(SaveFunctionViewMock& mock) const {
			mock.saved_func = make_function_view<&SetSelfFunctionViewMock::function>(this);
		}
	};

	TEST(function_view, save_and_reset_function) {
		SaveFunctionViewMock m;
		m.saved_func = nullptr;

		m.saved_func.reset();

		ASSERT_TRUE(m.saved_func == nullptr);
		ASSERT_FALSE(m.saved_func != nullptr);
		ASSERT_FALSE(m.saved_func);
		ASSERT_TRUE(!m.saved_func);
		ASSERT_TRUE(m.saved_func == m.saved_func);
		ASSERT_FALSE(m.saved_func != m.saved_func);

		{ m.saved_func = free_func; }

		{
			ASSERT_TRUE(m.saved_func == m.saved_func);
			ASSERT_TRUE(m.saved_func == free_func);
			ASSERT_EQ(m.saved_func(1), 2);
		}

		Mock mo;
		mo.val = 10;
		{ m.saved_func = make_function_view<&Mock::mem_const>(&mo); }

		{
			ASSERT_TRUE(m.saved_func == m.saved_func);
			ASSERT_TRUE(m.saved_func == make_function_view<&Mock::mem_const>(&mo));
			ASSERT_EQ(m.saved_func(1), 11);
		}

		{ m.saved_func = mstd::function_view<int(int)>(member<&Mock::mem_const>, &mo); }

		{
			ASSERT_TRUE(m.saved_func == m.saved_func);
			ASSERT_TRUE(m.saved_func == mstd::function_view<int(int)>(member<&Mock::mem_const>, &mo));
			ASSERT_EQ(m.saved_func(1), 11);
		}

		SetSelfFunctionViewMock s;
		{ s.set_function(m); }

		{
			ASSERT_TRUE(m.saved_func == m.saved_func);
			ASSERT_TRUE(m.saved_func == make_function_view<&SetSelfFunctionViewMock::function>(&s));
			ASSERT_EQ(m.saved_func(1), 1);
		}
	}

	TEST(function_view, is_small_and_trivially_copyable) {
		// function or object pointer + invoker (member functions are template arguments), no virtual table
		static_assert(sizeof(mstd::function_view<void()>) == 2 * sizeof(void*));
		static_assert(std::is_trivially_copy_constructible_v<mstd::function_view<int(int)>>);

		const auto twice						 = [](const int value) { return value * 2; };
		const mstd::function_view<int(int)> view = twice;
		const auto copy							 = view;
		EXPECT_EQ(copy(21), 42);
		EXPECT_TRUE(copy == view);
		EXPECT_FALSE(mstd::function_view<int(int)>() == view);
	}

	// regressions: lvalue arguments, function pointer variables and reference parameters
	TEST(function_view_regression, arguments_and_pointers) {
		int (*ptr)(int)							 = &free_func;
		const mstd::function_view<int(int)> view = ptr;
		int value								 = 4;
		EXPECT_EQ(view(value), 8);
		EXPECT_EQ(view.invoke(value), 8);

		mstd::function_view<int(int)> assigned;
		assigned = ptr;
		EXPECT_EQ(assigned(3), 6);

		const auto increment						   = [](int& x) { ++x; };
		const mstd::function_view<void(int&)> ref_view = increment;
		ref_view(value);
		EXPECT_EQ(value, 5);

		const auto take											   = [](std::string&& str) { return str.size(); };
		const mstd::function_view<size_t(std::string&&)> move_view = take;
		EXPECT_EQ(move_view(std::string("abc")), 3);
	}
#if _MSTD_HAS_CONSTEXPR_VOID_CAST
	namespace constexpr_view {
		struct adder {
			int base = 0;

			[[nodiscard]] constexpr int operator()(const int x) const { return base + x; }

			[[nodiscard]] constexpr int add_twice(const int x) const { return base + (2 * x); }
		};

		[[nodiscard]] constexpr int triple(const int x) { return 3 * x; }

		[[nodiscard]] constexpr int call_all() {
			const adder value { 10 };
			const function_view<int(int) const> functor_view = value;
			const function_view<int(int) const> member_view(member<&adder::add_twice>, value);
			const function_view<int(int)> free_view(member<&triple>);
			const auto other_view = make_function_view(value);
			return functor_view(1) + member_view(2) + free_view(3) + other_view(4) +
				   static_cast<int>(functor_view == function_view<int(int) const>(value)) +
				   static_cast<int>(functor_view != member_view);
		}
	} // namespace constexpr_view

	// C++26: a pointer may be cast from void* in constant evaluation, so views of functors and member functions are
	// constexpr
	TEST(function_view, constexpr_in_cxx26) {
		static_assert(constexpr_view::call_all() == 11 + 14 + 9 + 14 + 1 + 1);
		EXPECT_EQ(constexpr_view::call_all(), 50);
	}
#endif

	// a view with an own move constructor was passed in memory
	TEST(function_view_regression, is_trivially_copyable) {
		static_assert(std::is_trivially_copyable_v<function_view<int(int)>>);
		static_assert(std::is_trivially_copyable_v<function_view<void() const>>);
		static_assert(std::is_trivially_copyable_v<function_view<void(int) noexcept>>);
		static_assert(std::is_trivially_destructible_v<function_view<int(int)>>);
		SUCCEED();
	}

	namespace {
		int doubled(const int value) noexcept { return 2 * value; }

		struct counter {
			int count = 0;

			int increase(const int value) { return count += value; }
		};

		// the view given as the argument is destroyed at the end of the call
		function_view<int(int)> without_noexcept(const function_view<int(int) noexcept> view) { return view; }

		struct static_functor {
#if _MSTD_HAS_CXX23 && defined(__cpp_static_call_operator)
			static int operator()(const int value) { return value; }
#else
			int operator()(const int value) const { return value; }
#endif
		};
	} // namespace

	// it was accepted by the constraints and did not compile
	TEST(function_view_regression, result_can_be_dropped) {
		counter object;
		auto lambda = [&object](const int value) { return object.increase(value); };
		const function_view<void(int)> functor(lambda);
		functor(1);
		const function_view<void(int)> member_function(member<&counter::increase>, &object);
		member_function(2);
		EXPECT_EQ(object.count, 3);
		const function_view<void(int)> pointer(&doubled);
		pointer(1);
		const function_view<void(int)> constant(member<&doubled>);
		constant(1);
	}

	TEST(function_view_regression, view_of_another_view) {
		const function_view<int(int)> view = without_noexcept(&doubled);
		EXPECT_EQ(view(4), 8);

		// the same callable, not the view
		function_view<int(int) const> source(&doubled);
		function_view<int(int)> copy = source;
		source						 = nullptr;
		EXPECT_EQ(copy(3), 6);
		copy = source;
		EXPECT_FALSE(static_cast<bool>(copy));
		static_assert(!std::is_constructible_v<function_view<int(int) noexcept>, function_view<int(int)>>);
	}

	TEST(function_view_regression, functors_called_as_const) {
		static_assert(std::is_constructible_v<function_view<int(int) const>, static_functor&>);
		static_assert(std::is_constructible_v<function_view<int(int) const>, const static_functor&>);
		const std::function<int(int)> function = &doubled;
		const function_view<int(int) const> view(function);
		EXPECT_EQ(view(4), 8);
		const static_functor functor;
		EXPECT_EQ(function_view<int(int) const>(functor)(5), 5);
	}

	namespace {
		struct overloaded_functor {
			int operator()(const int value) { return value + 1; }

			int operator()(const int value) const noexcept { return value; }

			size_t operator()(const std::string& text) const { return text.size(); }
		};
	} // namespace

	// a template or overloaded operator() has no one address, such functors were rejected
	TEST(function_view_regression, functors_with_many_signatures) {
		const auto twice = [](const auto& value) { return value + value; };
		const function_view<int(int)> numbers(twice);
		const function_view<std::string(const std::string&) const> texts = twice;
		EXPECT_EQ(numbers(4), 8);
		EXPECT_EQ(texts("ab"), "abab");

		int sum	 = 0;
		auto add = [&sum](const auto... values) mutable { sum += (0 + ... + values); };
		function_view<void(int, short)> view;
		view = add;
		view(1, short { 2 });
		EXPECT_EQ(sum, 3);

		const std::less<> less;
		EXPECT_TRUE(function_view<bool(int, long)>(less)(1, 2));
		const auto bound = std::bind(&doubled, std::placeholders::_1); // NOLINT(modernize-avoid-bind): it is tested
		EXPECT_EQ(function_view<int(int)>(bound)(5), 10);

		overloaded_functor functor;
		EXPECT_EQ(function_view<int(int)>(functor)(5), 6);
		EXPECT_EQ(function_view<int(int) const>(functor)(5), 5);
		EXPECT_EQ(function_view<size_t(const char*)>(functor)("abc"), 3u);
		// noexcept is checked for the overload which would be called
		EXPECT_EQ(function_view<int(int) const noexcept>(functor)(5), 5);
		static_assert(!std::is_constructible_v<function_view<int(int) noexcept>, overloaded_functor&>);
		static_assert(!std::is_constructible_v<function_view<void(int*)>, overloaded_functor&>);
		static_assert(!std::is_constructible_v<function_view<void(int) const>, decltype(add)&>);
	}
} // namespace mstd::tests

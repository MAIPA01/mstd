#include <gtest/gtest.h>
#include <mstd/function_view.hpp>
#include <pch.hpp>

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

	TEST(FunctionViewTest, FreeFunction) {
		const function_view<int(int)> fv(free_func);
		EXPECT_EQ(fv(5), 10);

		const function_view<int(int)> fv2 = free_func;
		EXPECT_EQ(fv2(5), 10);
	}

	TEST(FunctionViewTest, LambdaSupport) {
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

	TEST(FunctionViewTest, NoexceptConstraint) {
		using fv_noexcept = function_view<int(int) noexcept>;

		const fv_noexcept v1(free_func_noexcept);
		EXPECT_EQ(v1(5), 10);

		static_assert(!std::is_constructible_v<fv_noexcept, decltype(free_func)>,
		  "Should not allow non-noexcept function in noexcept view");

		static_assert(utils::is_valid_free_function_v<decltype(free_func_noexcept), int(int) noexcept, int, int>);
		static_assert(!utils::is_valid_free_function_v<decltype(free_func), int(int) noexcept, int, int>);
	}

	TEST(FunctionViewTest, ConstMemberFunction) {
		Mock m;

		using f_const_sig = int(int) const;
		static_assert(is_same_function_v<decltype(&Mock::mem_const), f_const_sig>);

		m.val	  = 50;

		using Sig = int(int);

		function_view<Sig> fv(member<&Mock::mem_const>, &m);
		EXPECT_EQ(fv(10), 60);

		const Mock& constMock = m;
		fv					  = function_view<Sig>(member<&Mock::mem_const>, &constMock);

		m.val				  = 100;
		EXPECT_EQ(fv(10), 110);

		// the member function is a template argument: a different object or function is a different view
		Mock other;
		EXPECT_TRUE(fv == function_view<Sig>(member<&Mock::mem_const>, &m));
		EXPECT_FALSE(fv == function_view<Sig>(member<&Mock::mem_const>, &other));
		EXPECT_FALSE(fv == function_view<Sig>(member<&Mock::mem_ref>, &m));
	}

	TEST(FunctionViewTest, MakeFunctionView) {
		Mock m;
		m.val				  = 5;

		// member functions, the signature is deduced without cv/ref qualifiers but with noexcept
		const auto memberView = make_function_view<&Mock::mem_const>(&m);
		static_assert(std::is_same_v<decltype(memberView), const function_view<int(int)>>);
		EXPECT_EQ(memberView(1), 6);

		const auto memberNoexcept = make_function_view<&Mock::mem_noexcept>(&m);
		static_assert(std::is_same_v<decltype(memberNoexcept), const function_view<int(int) noexcept>>);
		EXPECT_EQ(memberNoexcept(2), 7);

		// free functions: pointer, reference and compile-time
		const auto freeView = make_function_view(free_func);
		static_assert(std::is_same_v<decltype(freeView), const function_view<int(int)>>);
		EXPECT_EQ(freeView(3), 6);
		EXPECT_EQ(make_function_view(&free_func_noexcept)(4), 8);
		auto* const noexceptPtr								   = &free_func_noexcept;
		const function_view<int(int) noexcept> fromNoexceptPtr = noexceptPtr; // lvalue of a noexcept pointer
		EXPECT_EQ(fromNoexceptPtr(1), 2);
		static_assert(std::is_same_v<decltype(make_function_view<&free_func_noexcept>()), function_view<int(int) noexcept>>);
		EXPECT_EQ(make_function_view<&free_func>()(5), 10);

		// functors (they have to outlive the view, temporaries are deleted)
		int offset			  = 1;
		auto lambda			  = [&offset](const int x) { return x + offset; };
		const auto lambdaView = make_function_view(lambda);
		static_assert(std::is_same_v<decltype(lambdaView), const function_view<int(int)>>);
		offset = 10;
		EXPECT_EQ(lambdaView(1), 11);
	}

	TEST(FunctionViewTest, CopyAndMoveSemantics) {
		const function_view<int(int)> v1 = free_func;

		// Copy
		function_view<int(int)> v2		 = v1;
		EXPECT_EQ(v2(5), 10);

		// Move
		const function_view<int(int)> v3 = std::move(v2);
		EXPECT_EQ(v3(10), 20);

		EXPECT_EQ(v1(5), 10);
	}

	TEST(FunctionViewTest, Reassignment) {
		function_view<int(int)> fv = free_func;
		EXPECT_EQ(fv(5), 10);

		auto lambda = [](const int x) { return x * x; };

		fv			= lambda;
		EXPECT_EQ(fv(5), 25);
	}

	TEST(FunctionViewTest, ConstAndVolatileValidation) {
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
	TEST(FunctionViewTest, ConstSignature) {
		using ConstView = function_view<int(int) const>;

		int calls		= 0;
		auto counter	= [&calls](const int x) { return x + ++calls; }; // const operator()
		auto mutableFn	= [calls](const int x) mutable { return x + ++calls; };
		static_assert(std::is_constructible_v<ConstView, decltype(counter)&>);
		static_assert(!std::is_constructible_v<ConstView, decltype(mutableFn)&>);
		static_assert(std::is_constructible_v<function_view<int(int)>, decltype(mutableFn)&>);

		const ConstView view = counter;
		EXPECT_EQ(view(1), 2);

		Mock m;
		m.val = 1;
		static_assert(std::is_constructible_v<ConstView, member_t<&Mock::mem_const>, Mock*>);
		static_assert(!std::is_constructible_v<ConstView, member_t<&Mock::mem_mutable>, Mock*>); // not const
		EXPECT_EQ(ConstView(member<&Mock::mem_const>, m)(1), 2);
		EXPECT_EQ(ConstView(free_func)(2), 4);
	}

	TEST(FunctionViewTest, FunctionRefConstructors) {
		Mock m;
		m.val = 3;

		// parent by reference, temporaries are not allowed
		const function_view<int(int)> byReference(member<&Mock::mem_const>, m);
		EXPECT_EQ(byReference(1), 4);
		static_assert(!std::is_constructible_v<function_view<int(int)>, member_t<&Mock::mem_const>, Mock&&>);

		// free function known at compile time
		const function_view<int(int)> constant(member<&free_func>);
		EXPECT_EQ(constant(2), 4);

		// deduction guides
		function_view fromPointer(&free_func_noexcept);
		static_assert(std::is_same_v<decltype(fromPointer), function_view<int(int) noexcept>>);
		function_view fromConstant(member<&free_func>);
		static_assert(std::is_same_v<decltype(fromConstant), function_view<int(int)>>);
		function_view fromMember(member<&Mock::mem_noexcept>, &m);
		static_assert(std::is_same_v<decltype(fromMember), function_view<int(int) noexcept>>);
		function_view fromMemberReference(member<&Mock::mem_const>, m);
		static_assert(std::is_same_v<decltype(fromMemberReference), function_view<int(int)>>);
		EXPECT_EQ(fromMember(1), 4);

		// null function pointer: empty view (like std::function)
		int (*nullFunc)(int) = nullptr;
		const function_view<int(int)> empty(nullFunc);
		EXPECT_FALSE(empty);
		static_assert(!std::is_convertible_v<function_view<int(int)>, bool>, "operator bool is not explicit");
	}

	TEST(FunctionViewTest, GetFunctionAndParent) {
		Mock m;
		auto lambda = [](const int x) { return x; };

		const function_view<int(int)> freeView(free_func);
		const function_view<int(int)> noexceptView(free_func_noexcept);
		const function_view<int(int)> constantView(member<&free_func>);
		const function_view<int(int)> memberView(member<&Mock::mem_const>, m);
		const function_view<int(int)> functorView(lambda);
		const function_view<int(int)> emptyView;

		// free functions of the signature of the view (also noexcept ones)
		EXPECT_EQ(freeView.get_function(), &free_func);
		EXPECT_EQ(constantView.get_function(), &free_func);
		EXPECT_EQ(noexceptView.get_function(), static_cast<int (*)(int)>(&free_func_noexcept));
		static_assert(std::is_same_v<decltype(function_view<int(int) noexcept>().get_function()), int (*)(int) noexcept>);
		static_assert(std::is_same_v<decltype(function_view<int(int) const>().get_function()), int (*)(int)>);
		EXPECT_EQ(function_view<long(int)>(free_func).get_function(), nullptr); // int(int) stored in long(int)
		EXPECT_EQ(memberView.get_function(), nullptr);
		EXPECT_EQ(functorView.get_function(), nullptr);
		EXPECT_EQ(emptyView.get_function(), nullptr);

		// parents of member functions
		EXPECT_EQ(memberView.get_parent(), static_cast<const void*>(&m));
		EXPECT_EQ(function_view<int(int)>(member<&Mock::mem_mutable>, m).get_parent(), static_cast<const void*>(&m));
		EXPECT_EQ(freeView.get_parent(), nullptr);
		EXPECT_EQ(constantView.get_parent(), nullptr);
		EXPECT_EQ(functorView.get_parent(), nullptr);
		EXPECT_EQ(emptyView.get_parent(), nullptr);
	}

	TEST(FunctionViewTest, MemberFunctionNoexceptValidation) {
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

	TEST(FunctionViewTest, SaveAndResetFunction) {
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

	TEST(FunctionViewTest, IsSmallAndTriviallyCopyable) {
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
	TEST(FunctionViewRegressionTest, ArgumentsAndPointers) {
		int (*ptr)(int)							 = &free_func;
		const mstd::function_view<int(int)> view = ptr;
		int value								 = 4;
		EXPECT_EQ(view(value), 8);
		EXPECT_EQ(view.invoke(value), 8);

		mstd::function_view<int(int)> assigned;
		assigned = ptr;
		EXPECT_EQ(assigned(3), 6);

		const auto increment						  = [](int& x) { ++x; };
		const mstd::function_view<void(int&)> refView = increment;
		refView(value);
		EXPECT_EQ(value, 5);

		const auto take											  = [](std::string&& str) { return str.size(); };
		const mstd::function_view<size_t(std::string&&)> moveView = take;
		EXPECT_EQ(moveView(std::string("abc")), 3);
	}
} // namespace mstd::tests

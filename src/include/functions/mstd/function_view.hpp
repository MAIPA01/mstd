/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_FUNCTION_VIEW_HPP_
	#define _MSTD_FUNCTION_VIEW_HPP_

	#include <mstd/config.hpp>

	#include <mstd/functions_types.hpp>
	#include <mstd/is_same_function.hpp>

/**
 * @defgroup mstd_functions_function_view function_view
 * @ingroup mstd_functions
 * @brief Non-owning reference to any callable (<mstd/function_view.hpp>).
 * @{
 */
namespace mstd {
	/**
	 * @brief Tag of a member function known at compile time, for function_view (like std::nontype of C++26).
	 *
	 * The call is direct: compilers inline it and see that it is not virtual.
	 * @tparam MemberFunc member function pointer, e.g. &type::function
	 */
	template<auto MemberFunc>
	struct member_t {
		explicit member_t() = default;
	};

	/// @brief Instance of member_t, e.g. function_view<int(int)>(mstd::member<&type::function>, &object).
	template<auto MemberFunc>
	inline constexpr member_t<MemberFunc> member {};

	namespace utils {
	#pragma region VALIDITY_CHECKS
		/// @brief True if FreeFunc can be stored in a view of function type F.
		template<class FreeFunc, class F, class Ret, class... Args>
		inline constexpr bool is_valid_free_function_v =
		  (is_same_function_v<F, FreeFunc> || std::is_invocable_r_v<Ret, FreeFunc, Args...>) && is_free_function_v<FreeFunc> &&
		  (!is_noexcept_function_v<F> || (is_noexcept_function_v<F> && is_noexcept_function_v<FreeFunc>));

		/// @brief True if MemberFunc can be stored in a view of function type F.
		template<class MemberFunc, class F, class Ret, class... Args>
		inline constexpr bool is_valid_member_function_v =
		  (is_same_function_v<F, MemberFunc> || std::is_invocable_r_v<Ret, MemberFunc, Args...>) &&
		  is_member_function_v<MemberFunc> &&
		  (!is_noexcept_function_v<F> || (is_noexcept_function_v<F> && is_noexcept_function_v<MemberFunc>));

		/// @brief True if Functor (const if IsConst) can be stored in a view of function type F.
		template<class Functor, bool IsConst, class F, class Ret, class... Args>
		inline constexpr bool is_valid_functor_v =
		  (is_same_function_v<F, Functor> || std::is_invocable_r_v<Ret, Functor, Args...>) && is_functor_v<Functor> &&
		  (!is_noexcept_function_v<F> || (is_noexcept_function_v<F> && is_noexcept_function_v<Functor>)) &&
		  (!IsConst || (IsConst && is_const_function_v<Functor>));

	#if _MSTD_HAS_CXX20
		/// @brief Concepts of the validity checks above (C++20).
		/// @{
		template<class FreeFunc, class F, class Ret, class... Args>
		concept valid_free_function = is_valid_free_function_v<FreeFunc, F, Ret, Args...>;

		template<class MemberFunc, class F, class Ret, class... Args>
		concept valid_member_function = is_valid_member_function_v<MemberFunc, F, Ret, Args...>;

		template<class Functor, bool IsConst, class F, class Ret, class... Args>
		concept valid_functor = is_valid_functor_v<Functor, IsConst, F, Ret, Args...>;
			/// @}
	#endif
	#pragma endregion

		/// @brief Storage of a free function pointer or the address of a functor or parent object.
		union function_storage {
			/// @brief Address of a functor or of the parent object of a member function.
			void* objectPtr;
			/// @brief Free function pointer.
			void (*funcPtr)();
		};

		/// @brief Function type F with noexcept if Noexcept.
		template<class F, bool Noexcept>
		struct add_noexcept {
			/// @brief F unchanged.
			using type = F;
		};

		/// @brief Function type Ret(Args...) with noexcept.
		template<class Ret, class... Args>
		struct add_noexcept<Ret(Args...), true> {
			/// @brief Ret(Args...) noexcept.
			using type = Ret(Args...) noexcept;
		};

		/// @brief Signature of a function_view for Func (free or member function, functor): without cv and ref
		/// qualifiers, with noexcept.
		template<class Func>
		using function_view_signature_t = typename add_noexcept<core_function_type_t<Func>, is_noexcept_function_v<Func>>::type;

		/// @brief Parent of the member function MemberFunc with its cv qualifiers (const for a const member function).
		template<auto MemberFunc, class Parent = function_parent_t<decltype(MemberFunc)>>
		using member_parent_t = std::conditional_t<is_volatile_function_v<decltype(MemberFunc)>,
		  std::add_volatile_t<std::conditional_t<is_const_function_v<decltype(MemberFunc)>, const Parent, Parent>>,
		  std::conditional_t<is_const_function_v<decltype(MemberFunc)>, const Parent, Parent>>;

		/// @brief Implementation of function_view.
		template<class, class, class>
		struct base_function_view {};

		/// @brief Implementation of function_view for return type Ret and arguments Args.
		template<class F, class Ret, class... Args>
		struct base_function_view<F, Ret, std::tuple<Args...>> {
		private:
			/// @brief True if FreeFunc can be stored.
			template<class FreeFunc>
			static constexpr bool is_valid_free_function_v = utils::is_valid_free_function_v<FreeFunc, F, Ret, Args...>;

			/// @brief True if MemberFunc can be stored.
			template<class MemberFunc>
			static constexpr bool is_valid_member_function_v =
			  utils::is_valid_member_function_v<remove_cvref_t<MemberFunc>, F, Ret, Args...>;

			/// @brief True if Functor can be stored.
			template<class Functor, bool IsConst>
			static constexpr bool is_valid_functor_v = utils::is_valid_functor_v<Functor, IsConst, F, Ret, Args...>;

			/// @brief Calls the stored free function.
			template<class FreeFunc>
			static Ret _free_func_invoker(const function_storage& storage,
			  Args... args) noexcept(is_noexcept_function_v<FreeFunc>) {
				using func_ptr = c_func_t<function_type_t<FreeFunc>>;

				auto freeFunc  = reinterpret_cast<func_ptr>(storage.funcPtr);
				return std::invoke(freeFunc, std::forward<Args>(args)...);
			}

			/// @brief Calls MemberFunc on the stored parent (known at compile time, so it can be inlined and compilers see
			/// that it is not virtual).
			template<auto MemberFunc>
			static Ret _member_func_invoker(const function_storage& storage,
			  Args... args) noexcept(is_noexcept_function_v<decltype(MemberFunc)>) {
				return std::invoke(MemberFunc, static_cast<member_parent_t<MemberFunc>*>(storage.objectPtr),
				  std::forward<Args>(args)...);
			}

			/// @brief Calls the stored functor.
			template<class Functor>
			static Ret _functor_invoker(const function_storage& storage, Args... args) noexcept(is_noexcept_function_v<Functor>) {
				return std::invoke(*static_cast<Functor*>(storage.objectPtr), std::forward<Args>(args)...);
			}

			/// @brief Type of invoker functions.
			using _invoker_type = Ret (*)(const function_storage&, Args...) noexcept(is_noexcept_function_v<F>);

			/// @brief Stored callable.
			function_storage _storage {};
			/// @brief Invoker of the stored callable (nullptr if empty).
			_invoker_type _invoker = nullptr;

		public:
			/// @brief Empty view.
			base_function_view() noexcept = default;

			/// @brief Empty view.
			base_function_view(std::nullptr_t) noexcept : base_function_view() {}

			/// @brief Copy constructor.
			base_function_view(const base_function_view& other) noexcept = default;

			/// @brief Move constructor, other becomes empty.
			base_function_view(base_function_view&& other) noexcept
				: _storage(std::exchange(other._storage, {})), _invoker(std::exchange(other._invoker, nullptr)) {}

			/// @brief Destructor.
			~base_function_view() noexcept = default;

			/// @brief Empties the view.
			base_function_view& operator=(std::nullptr_t) noexcept {
				reset();
				return *this;
			}

			/// @brief Copy assignment.
			base_function_view& operator=(const base_function_view& other) noexcept = default;

			/// @brief Move assignment, other becomes empty.
			base_function_view& operator=(base_function_view&& other) noexcept {
				_storage = std::exchange(other._storage, {});
				_invoker = std::exchange(other._invoker, nullptr);
				return *this;
			}

	#pragma region FREE_FUNCTIONS
			/// @brief View of a free function (pointer or reference).
	#if _MSTD_HAS_CXX20
			template<class FreeFunc>
			requires (is_valid_free_function_v<std::decay_t<FreeFunc>>)
	#else
			template<class FreeFunc, std::enable_if_t<is_valid_free_function_v<std::decay_t<FreeFunc>>, bool> = true>
	#endif
			base_function_view(FreeFunc&& freeFunc) noexcept : _invoker(&_free_func_invoker<std::decay_t<FreeFunc>>) {
				_storage.funcPtr = reinterpret_cast<void (*)()>(static_cast<std::decay_t<FreeFunc>>(freeFunc));
			}

			/// @brief Stores a free function (pointer or reference).
	#if _MSTD_HAS_CXX20
			template<class FreeFunc>
			requires (is_valid_free_function_v<std::decay_t<FreeFunc>>)
	#else
			template<class FreeFunc, std::enable_if_t<is_valid_free_function_v<std::decay_t<FreeFunc>>, bool> = true>
	#endif
			base_function_view& operator=(FreeFunc&& freeFunc) noexcept {
				_invoker		 = &_free_func_invoker<std::decay_t<FreeFunc>>;
				_storage		 = {};
				_storage.funcPtr = reinterpret_cast<void (*)()>(static_cast<std::decay_t<FreeFunc>>(freeFunc));
				return *this;
			}

	#pragma endregion

	#pragma region MEMBER_FUNCTIONS
			/// @brief View of MemberFunc called on parent (const for a const member function).
	#if _MSTD_HAS_CXX20
			template<auto MemberFunc>
			requires (is_valid_member_function_v<decltype(MemberFunc)>)
	#else
			template<auto MemberFunc, std::enable_if_t<is_valid_member_function_v<decltype(MemberFunc)>, bool> = true>
	#endif
			base_function_view(member_t<MemberFunc>, member_parent_t<MemberFunc>* parent) noexcept
				: _invoker(&_member_func_invoker<MemberFunc>) {
				_storage.objectPtr = const_cast<void*>(static_cast<const volatile void*>(parent));
			}

	#pragma endregion

	#pragma region FUNCTORS
			/// @brief View of a functor (it has to outlive the view).
	#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, false>)
	#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, false>, bool> = true>
	#endif
			base_function_view(Functor& functor) noexcept : _invoker(&_functor_invoker<Functor>) {
				_storage.objectPtr = &functor;
			}

			/// @brief View of a const functor (it has to outlive the view).
	#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, true>)
	#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, true>, bool> = true>
	#endif
			base_function_view(const Functor& functor) noexcept : _invoker(&_functor_invoker<const Functor>) {
				_storage.objectPtr = const_cast<void*>(static_cast<const void*>(&functor));
			}

			/// @brief Temporary functors are not allowed (they would dangle).
	#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, true>)
	#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, true>, bool> = true>
	#endif
			base_function_view(Functor&& functor) noexcept = delete;

			/// @brief Stores a functor (it has to outlive the view).
	#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, false>)
	#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, false>, bool> = true>
	#endif
			base_function_view& operator=(Functor& functor) noexcept {
				_storage		   = {};
				_storage.objectPtr = &functor;
				_invoker		   = &_functor_invoker<Functor>;
				return *this;
			}

			/// @brief Stores a const functor (it has to outlive the view).
	#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, true>)
	#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, true>, bool> = true>
	#endif
			base_function_view& operator=(const Functor& functor) noexcept {
				_storage		   = {};
				_storage.objectPtr = const_cast<void*>(static_cast<const void*>(&functor));
				_invoker		   = &_functor_invoker<const Functor>;
				return *this;
			}

			/// @brief Temporary functors are not allowed (they would dangle).
	#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, true>)
	#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, true>, bool> = true>
	#endif
			base_function_view& operator=(Functor&& functor) noexcept = delete;
	#pragma endregion

			/// @brief Empties the view.
			void reset() noexcept {
				_storage = {};
				_invoker = nullptr;
			}

			/// @brief Calls the stored callable (the view must not be empty).
			Ret invoke(Args... args) const noexcept(is_noexcept_function_v<F>) {
				return _invoker(_storage, std::forward<Args>(args)...);
			}

			/// @brief Same as invoke().
			Ret operator()(Args... args) const noexcept(is_noexcept_function_v<F>) {
				return _invoker(_storage, std::forward<Args>(args)...);
			}

			/// @brief True if the view is not empty.
			[[nodiscard]] operator bool() const noexcept { return operator!=(nullptr); }

			/// @brief True if the view is empty.
			[[nodiscard]] bool operator!() const noexcept { return !static_cast<bool>(*this); }

			/// @brief True if both views store the same callable.
			[[nodiscard]] bool operator==(const base_function_view& other) const noexcept {
					if (_invoker != other._invoker) { return false; }

					if (_invoker == nullptr) { return true; }

				return std::memcmp(&_storage, &other._storage, sizeof(_storage)) == 0;
			}

			/// @brief Negation of operator==.
			[[nodiscard]] bool operator!=(const base_function_view& other) const noexcept
	#if _MSTD_HAS_CXX20
			  = default;
	#else
			{
				return !operator==(other);
			}
	#endif

			/// @brief True if the view is empty.
			[[nodiscard]] bool operator==(std::nullptr_t) const noexcept { return _invoker == nullptr; }

			/// @brief True if the view is not empty.
			[[nodiscard]] bool operator!=(std::nullptr_t) const noexcept { return !operator==(nullptr); }
		};

		/// @brief base_function_view for function type F.
		template<class F>
		using base_function_view_t = base_function_view<F, function_return_t<F>, function_args_t<F>>;

		/// @brief True if F is a function type usable in function_view (no cv or ref qualifiers).
		template<class F>
		inline constexpr bool is_valid_function_view_function_v =
		  mstd::is_function_v<F> && !is_const_function_v<F> && !is_volatile_function_v<F> && !is_parent_ref_function_v<F> &&
		  !is_parent_moved_function_v<F>;

	#if _MSTD_HAS_CXX20
		/// @brief Concept of is_valid_function_view_function_v (C++20).
		template<class F> concept valid_function_view_function = is_valid_function_view_function_v<F>;
	#endif
	} // namespace utils

	/**
	 * @brief Non-owning, trivially copyable reference to a free function, member function or functor.
	 *
	 * The referenced object (functor or parent) has to outlive the view.
	 * @tparam F function type, e.g. int(float) or void(int) noexcept
	 */
	#if _MSTD_HAS_CXX20
	template<utils::valid_function_view_function F>
	#else
	template<class F, std::enable_if_t<utils::is_valid_function_view_function_v<F>, bool> = true>
	#endif
	class function_view : public utils::base_function_view_t<F> {
	private:
		/// @brief Base implementation.
		using _base = utils::base_function_view_t<F>;

		/// @brief True if Func can be stored in a (noexcept) view.
		template<class Func>
		static constexpr bool can_be_noexcept_v =
		  !is_noexcept_function_v<F> || (is_noexcept_function_v<F> && is_noexcept_function_v<Func>);

	public:
		/// @brief Empty view.
		function_view() noexcept = default;

		/// @brief Empty view.
		function_view(std::nullptr_t) noexcept : _base(nullptr) {}

		/// @brief Copy and move constructors.
		/// @{
		function_view(const function_view&) noexcept = default;
		function_view(function_view&&) noexcept		 = default;
		/// @}
		/// @brief Destructor.
		~function_view() noexcept					 = default;

		/// @brief View of a free function or functor.
	#if _MSTD_HAS_CXX20
		template<class Func>
		requires (!std::is_same_v<remove_cvref_t<Func>, function_view> && can_be_noexcept_v<remove_cvref_t<Func>>)
	#else
		template<class Func,
		  std::enable_if_t<!std::is_same_v<remove_cvref_t<Func>, function_view> && can_be_noexcept_v<remove_cvref_t<Func>>,
			bool> = true>
	#endif
		function_view(Func&& func) noexcept : _base(func) {
		}

		/// @brief View of MemberFunc called on parent (const for a const member function).
	#if _MSTD_HAS_CXX20
		template<auto MemberFunc>
		requires (can_be_noexcept_v<decltype(MemberFunc)>)
	#else
		template<auto MemberFunc, std::enable_if_t<can_be_noexcept_v<decltype(MemberFunc)>, bool> = true>
	#endif
		function_view(const member_t<MemberFunc> tag, utils::member_parent_t<MemberFunc>* parent) noexcept : _base(tag, parent) {
		}

		/// @brief Copy and move assignment.
		/// @{
		function_view& operator=(const function_view&) noexcept = default;
		function_view& operator=(function_view&&) noexcept		= default;
		/// @}

		/// @brief Assignment of callables from the base.
		using _base::operator=;
	};

	/// @brief View of a free function (pointer or reference), the signature is deduced.
	#if _MSTD_HAS_CXX20
	template<class FreeFunc>
	requires (is_free_function_v<std::decay_t<FreeFunc>>)
	#else
	template<class FreeFunc, std::enable_if_t<is_free_function_v<std::decay_t<FreeFunc>>, bool> = true>
	#endif
	[[nodiscard]] function_view<utils::function_view_signature_t<std::decay_t<FreeFunc>>> make_function_view(
	  FreeFunc&& freeFunc
	) noexcept {
		return freeFunc;
	}

	/// @brief View of a functor (it has to outlive the view), the signature of its operator() is deduced.
	#if _MSTD_HAS_CXX20
	template<class Functor>
	requires (is_functor_v<remove_cvref_t<Functor>>)
	#else
	template<class Functor, std::enable_if_t<is_functor_v<remove_cvref_t<Functor>>, bool> = true>
	#endif
	[[nodiscard]] function_view<utils::function_view_signature_t<remove_cvref_t<Functor>>> make_function_view(
	  Functor& functor
	) noexcept {
		return functor;
	}

	/// @brief Temporary functors are not allowed (they would dangle).
	#if _MSTD_HAS_CXX20
	template<class Functor>
	requires (is_functor_v<remove_cvref_t<Functor>> && !std::is_lvalue_reference_v<Functor>)
	#else
	template<class Functor,
	  std::enable_if_t<is_functor_v<remove_cvref_t<Functor>> && !std::is_lvalue_reference_v<Functor>, bool> = true>
	#endif
	void make_function_view(Functor&& functor) = delete;

	/// @brief View of the free function FreeFunc known at compile time, e.g. make_function_view<&function>().
	#if _MSTD_HAS_CXX20
	template<auto FreeFunc>
	requires (is_free_function_v<decltype(FreeFunc)>)
	#else
	template<auto FreeFunc, std::enable_if_t<is_free_function_v<decltype(FreeFunc)>, bool> = true>
	#endif
	[[nodiscard]] function_view<utils::function_view_signature_t<decltype(FreeFunc)>> make_function_view() noexcept {
		return FreeFunc;
	}

	/// @brief View of MemberFunc called on parent, e.g. make_function_view<&type::function>(&object).
	#if _MSTD_HAS_CXX20
	template<auto MemberFunc>
	requires (is_member_function_v<decltype(MemberFunc)>)
	#else
	template<auto MemberFunc, std::enable_if_t<is_member_function_v<decltype(MemberFunc)>, bool> = true>
	#endif
	[[nodiscard]] function_view<utils::function_view_signature_t<decltype(MemberFunc)>> make_function_view(
	  utils::member_parent_t<MemberFunc>* parent
	) noexcept {
		return { member<MemberFunc>, parent };
	}
} // namespace mstd

/// @}

#endif
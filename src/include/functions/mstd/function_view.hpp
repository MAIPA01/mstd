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
	 * @brief Tag of a member or free function known at compile time, for function_view (like std::constant_wrapper in
	 * the constructors of std::function_ref of C++26).
	 *
	 * The call is direct: compilers inline it and see that a member function is not virtual.
	 * @tparam MemberFunc member function pointer (e.g. &type::function) or free function pointer (e.g. &function)
	 */
	template<auto MemberFunc>
	struct member_t {
		explicit member_t() = default;
	};

	/// @brief Instance of member_t, e.g. function_view<int(int)>(mstd::member<&type::function>, &object) or
	/// function_view<int(int)>(mstd::member<&function>).
	template<auto MemberFunc>
	inline constexpr member_t<MemberFunc> member {};

	namespace utils {
#pragma region VALIDITY_CHECKS
		/// @brief True if FreeFunc can be stored in a view of function type F.
		template<class FreeFunc, class F, class Ret, class... Args>
		inline constexpr bool is_valid_free_function_v =
		  (is_same_function_v<F, FreeFunc> || std::is_invocable_r_v<Ret, FreeFunc, Args...>) && is_free_function_v<FreeFunc> &&
		  (!is_noexcept_function_v<F> || (is_noexcept_function_v<F> && is_noexcept_function_v<FreeFunc>));

		/// @brief True if a member function can be called on an object of its class with Args and gives Ret.
		template<class Ret, class MemberFunc, class... Args>
		inline constexpr bool is_member_invocable_r_v = false;

		/// @brief Specialization for member functions.
		template<class Ret, class Func, class Parent, class... Args>
		inline constexpr bool is_member_invocable_r_v<Ret, Func Parent::*, Args...> =
		  std::is_invocable_r_v<Ret, Func Parent::*, Parent&, Args...>;

		/// @brief True if MemberFunc can be stored in a view of function type F.
		template<class MemberFunc, class F, class Ret, class... Args>
		inline constexpr bool is_valid_member_function_v =
		  (is_same_function_v<F, MemberFunc> || is_member_invocable_r_v<Ret, MemberFunc, Args...>) &&
		  is_member_function_v<MemberFunc> &&
		  (!is_noexcept_function_v<F> || (is_noexcept_function_v<F> && is_noexcept_function_v<MemberFunc>));

		/// @brief True if Functor (const if IsConst) can be stored in a view of function type F.
		template<class Functor, bool IsConst, class F, class Ret, class... Args>
		inline constexpr bool is_valid_functor_v =
		  (is_same_function_v<F, Functor> || std::is_invocable_r_v<Ret, Functor, Args...>) && is_functor_v<Functor> &&
		  (!is_noexcept_function_v<F> || (is_noexcept_function_v<F> && is_noexcept_function_v<Functor>)) &&
		  // a static operator() (C++23) and std::function can be called on a const object
		  (!IsConst || is_const_function_v<Functor> || !is_member_function_v<Functor>);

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

		/// @brief Calls func, Ret void drops the result (std::invoke_r of C++23).
		template<class Ret, class Func, class... Args>
		_MSTD_CONSTEXPR20 Ret invoke_r(Func&& func, Args&&... args) noexcept(std::is_nothrow_invocable_v<Func, Args...>) {
				if constexpr (std::is_void_v<Ret>) {
					static_cast<void>(std::invoke(std::forward<Func>(func), std::forward<Args>(args)...));
				}
				else { return std::invoke(std::forward<Func>(func), std::forward<Args>(args)...); }
		}

		/// @brief Storage of a free function pointer or the address of a functor or parent object.
		union function_storage {
			/// @brief Address of a functor or of the parent object of a member function.
			void* object_ptr;
			/// @brief Free function pointer.
			void (*func_ptr)();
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
			/// @brief True if the signature is const: functors and parents are called as const.
			static constexpr bool _is_const = is_const_function_v<F>;

			/// @brief True if FreeFunc can be stored.
			template<class FreeFunc>
			static constexpr bool is_valid_free_function_v = utils::is_valid_free_function_v<FreeFunc, F, Ret, Args...>;

			/// @brief True if MemberFunc can be stored (a const signature needs a const member function).
			template<class MemberFunc>
			static constexpr bool is_valid_member_function_v =
			  utils::is_valid_member_function_v<remove_cvref_t<MemberFunc>, F, Ret, Args...> &&
			  (!_is_const || is_const_function_v<remove_cvref_t<MemberFunc>>);

			/// @brief True for a view with the same return type and arguments (also derived from it).
			/// @{
			template<class OF>
			static std::true_type _is_view(const base_function_view<OF, Ret, std::tuple<Args...>>*);
			static std::false_type _is_view(...);
			/// @}

			/// @brief True if Functor (const if IsConst) can be stored (a const signature needs a const operator()).
			template<class Functor, bool IsConst>
			static constexpr bool is_valid_functor_v =
			  utils::is_valid_functor_v<Functor, IsConst, F, Ret, Args...> && (IsConst || !_is_const) &&
			  !decltype(_is_view(static_cast<const remove_cvref_t<Functor>*>(nullptr)))::value;

			template<class, class, class>
			friend struct base_function_view;

			/// @brief Calls the stored free function.
			template<class FreeFunc>
			static Ret _free_func_invoker(const function_storage& storage,
			  Args... args) noexcept(is_noexcept_function_v<FreeFunc>) {
				return utils::invoke_r<Ret>(reinterpret_cast<FreeFunc>(storage.func_ptr), std::forward<Args>(args)...);
			}

			/// @brief Calls FreeFunc known at compile time.
			template<auto FreeFunc>
			_MSTD_CONSTEXPR_VOID_CAST static Ret _constant_func_invoker(const function_storage&,
			  Args... args) noexcept(is_noexcept_function_v<decltype(FreeFunc)>) {
				return utils::invoke_r<Ret>(FreeFunc, std::forward<Args>(args)...);
			}

			/// @brief Calls MemberFunc on the stored parent (known at compile time, so it can be inlined and compilers see
			/// that it is not virtual).
			template<auto MemberFunc>
			_MSTD_CONSTEXPR_VOID_CAST static Ret _member_func_invoker(const function_storage& storage,
			  Args... args) noexcept(is_noexcept_function_v<decltype(MemberFunc)>) {
				return utils::invoke_r<Ret>(MemberFunc, static_cast<member_parent_t<MemberFunc>*>(storage.object_ptr),
				  std::forward<Args>(args)...);
			}

			/// @brief Calls the stored functor.
			template<class Functor>
			_MSTD_CONSTEXPR_VOID_CAST static Ret _functor_invoker(const function_storage& storage,
			  Args... args) noexcept(is_noexcept_function_v<Functor>) {
				return utils::invoke_r<Ret>(*static_cast<Functor*>(storage.object_ptr), std::forward<Args>(args)...);
			}

			/// @brief Type of invoker functions.
			using _invoker_type = Ret (*)(const function_storage&, Args...) noexcept(is_noexcept_function_v<F>);

			/// @brief Stored callable.
			function_storage _storage {};
			/// @brief Invoker of the stored callable (nullptr if empty).
			_invoker_type _invoker = nullptr;

			/// @brief Stores the free function pointer (an empty view for nullptr, like std::function).
			template<class FreeFunc>
			void _set_free_function(const FreeFunc free_func) noexcept {
				_storage = {};
					if (free_func == nullptr) {
						_invoker = nullptr;
						return;
					}
				_storage.func_ptr = reinterpret_cast<void (*)()>(free_func);
				_invoker		  = &_free_func_invoker<FreeFunc>;
			}

			/// @brief Stores the functor (const for a const signature).
			template<class Functor>
			_MSTD_CONSTEXPR_VOID_CAST void _set_functor(Functor& functor) noexcept {
				using stored_type	= std::conditional_t<_is_const, const Functor, Functor>;
				_storage			= {};
				_storage.object_ptr = const_cast<void*>(static_cast<const void*>(std::addressof(functor)));
				_invoker			= &_functor_invoker<stored_type>;
			}

		public:
			/// @brief Empty view.
			base_function_view() noexcept = default;

			/// @brief Empty view.
			_MSTD_CONSTEXPR_VOID_CAST base_function_view(std::nullptr_t) noexcept : base_function_view() {}

			/// @brief Copy and move constructors (a view is trivially copyable, so it can be passed in registers).
			/// @{
			base_function_view(const base_function_view& other) noexcept = default;
			base_function_view(base_function_view&& other) noexcept		 = default;
			/// @}

			/// @brief View of the callable of other, e.g. of function_view<int(int) noexcept> (not of the view, which can be
			/// destroyed first).
#if _MSTD_HAS_CXX20
			template<class OF>
			requires (!std::is_same_v<OF, F> && (!is_noexcept_function_v<F> || is_noexcept_function_v<OF>))
#else
			template<class OF,
			  std::enable_if_t<!std::is_same_v<OF, F> && (!is_noexcept_function_v<F> || is_noexcept_function_v<OF>), bool> = true>
#endif
			_MSTD_CONSTEXPR_VOID_CAST base_function_view(const base_function_view<OF, Ret, std::tuple<Args...>>& other) noexcept
				: _storage(other._storage), _invoker(other._invoker) {
			}

			/// @brief Destructor.
			~base_function_view() noexcept = default;

			/// @brief Empties the view.
			_MSTD_CONSTEXPR_VOID_CAST base_function_view& operator=(std::nullptr_t) noexcept {
				reset();
				return *this;
			}

			/// @brief Copy and move assignment.
			/// @{
			base_function_view& operator=(const base_function_view& other) noexcept = default;
			base_function_view& operator=(base_function_view&& other) noexcept		= default;
			/// @}

			/// @brief Stores the callable of other (see the constructor).
#if _MSTD_HAS_CXX20
			template<class OF>
			requires (!std::is_same_v<OF, F> && (!is_noexcept_function_v<F> || is_noexcept_function_v<OF>))
#else
			template<class OF,
			  std::enable_if_t<!std::is_same_v<OF, F> && (!is_noexcept_function_v<F> || is_noexcept_function_v<OF>), bool> = true>
#endif
			_MSTD_CONSTEXPR_VOID_CAST base_function_view& operator=(
			  const base_function_view<OF, Ret, std::tuple<Args...>>& other
			) noexcept {
				return *this = base_function_view(other);
			}

#pragma region FREE_FUNCTIONS
			/// @brief View of a free function (pointer or reference), empty for a null pointer.
#if _MSTD_HAS_CXX20
			template<class FreeFunc>
			requires (is_valid_free_function_v<std::decay_t<FreeFunc>>)
#else
			template<class FreeFunc, std::enable_if_t<is_valid_free_function_v<std::decay_t<FreeFunc>>, bool> = true>
#endif
			base_function_view(FreeFunc&& free_func) noexcept {
				_set_free_function<std::decay_t<FreeFunc>>(free_func);
			}

			/// @brief View of FreeFunc known at compile time.
#if _MSTD_HAS_CXX20
			template<auto FreeFunc>
			requires (is_valid_free_function_v<decltype(FreeFunc)>)
#else
			template<auto FreeFunc, std::enable_if_t<is_valid_free_function_v<decltype(FreeFunc)>, bool> = true>
#endif
			_MSTD_CONSTEXPR_VOID_CAST base_function_view(member_t<FreeFunc>) noexcept
				: _invoker(&_constant_func_invoker<FreeFunc>) {
				static_assert(FreeFunc != nullptr, "function_view: null function");
				// the invoker knows the function, the pointer tells apart functions merged by the linker (operator==), a
				// reinterpret_cast is not allowed in constant evaluation
					if (!_MSTD_IS_CONSTANT_EVALUATED_VOID_CAST()) { _storage.func_ptr = reinterpret_cast<void (*)()>(FreeFunc); }
			}

			/// @brief Stores a free function (pointer or reference), empties the view for a null pointer.
#if _MSTD_HAS_CXX20
			template<class FreeFunc>
			requires (is_valid_free_function_v<std::decay_t<FreeFunc>>)
#else
			template<class FreeFunc, std::enable_if_t<is_valid_free_function_v<std::decay_t<FreeFunc>>, bool> = true>
#endif
			base_function_view& operator=(FreeFunc&& free_func) noexcept {
				_set_free_function<std::decay_t<FreeFunc>>(free_func);
				return *this;
			}

#pragma endregion

#pragma region MEMBER_FUNCTIONS
			/// @brief View of MemberFunc called on parent (const for a const member function), parent must not be null.
#if _MSTD_HAS_CXX20
			template<auto MemberFunc>
			requires (is_valid_member_function_v<decltype(MemberFunc)>)
#else
			template<auto MemberFunc, std::enable_if_t<is_valid_member_function_v<decltype(MemberFunc)>, bool> = true>
#endif
			_MSTD_CONSTEXPR_VOID_CAST base_function_view(member_t<MemberFunc>, member_parent_t<MemberFunc>* parent) noexcept
				: _invoker(&_member_func_invoker<MemberFunc>) {
				assert(parent != nullptr && "function_view: null parent of a member function");
				_storage.object_ptr = const_cast<void*>(static_cast<const volatile void*>(parent));
			}

			/// @brief View of MemberFunc called on parent (const for a const member function).
#if _MSTD_HAS_CXX20
			template<auto MemberFunc>
			requires (is_valid_member_function_v<decltype(MemberFunc)>)
#else
			template<auto MemberFunc, std::enable_if_t<is_valid_member_function_v<decltype(MemberFunc)>, bool> = true>
#endif
			_MSTD_CONSTEXPR_VOID_CAST base_function_view(const member_t<MemberFunc> tag,
			  member_parent_t<MemberFunc>& parent) noexcept
				: base_function_view(tag, std::addressof(parent)) {
			}

			/// @brief Temporary parents are not allowed (they would dangle).
#if _MSTD_HAS_CXX20
			template<auto MemberFunc>
			requires (is_valid_member_function_v<decltype(MemberFunc)>)
#else
			template<auto MemberFunc, std::enable_if_t<is_valid_member_function_v<decltype(MemberFunc)>, bool> = true>
#endif
			base_function_view(member_t<MemberFunc>, std::remove_cv_t<member_parent_t<MemberFunc>>&& parent) = _MSTD_DELETE(
			  "a temporary parent would dangle: pass a pointer or an lvalue"
			);

#pragma endregion

#pragma region FUNCTORS
			/// @brief View of a functor (it has to outlive the view, a const signature calls it as const).
#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, false> || (_is_const && is_valid_functor_v<Functor, true>))
#else
			template<class Functor,
			  std::enable_if_t<is_valid_functor_v<Functor, false> || (_is_const && is_valid_functor_v<Functor, true>), bool> =
				true>
#endif
			_MSTD_CONSTEXPR_VOID_CAST base_function_view(Functor& functor) noexcept {
				_set_functor(functor);
			}

			/// @brief View of a const functor (it has to outlive the view).
#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, true>)
#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, true>, bool> = true>
#endif
			_MSTD_CONSTEXPR_VOID_CAST base_function_view(const Functor& functor) noexcept {
				_set_functor(functor);
			}

			/// @brief Temporary functors are not allowed (they would dangle).
#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, true>)
#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, true>, bool> = true>
#endif
			base_function_view(Functor&& functor) noexcept = _MSTD_DELETE("a temporary functor would dangle");

			/// @brief Stores a functor (it has to outlive the view, a const signature calls it as const).
#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, false> || (_is_const && is_valid_functor_v<Functor, true>))
#else
			template<class Functor,
			  std::enable_if_t<is_valid_functor_v<Functor, false> || (_is_const && is_valid_functor_v<Functor, true>), bool> =
				true>
#endif
			_MSTD_CONSTEXPR_VOID_CAST base_function_view& operator=(Functor& functor) noexcept {
				_set_functor(functor);
				return *this;
			}

			/// @brief Stores a const functor (it has to outlive the view).
#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, true>)
#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, true>, bool> = true>
#endif
			_MSTD_CONSTEXPR_VOID_CAST base_function_view& operator=(const Functor& functor) noexcept {
				_set_functor(functor);
				return *this;
			}

			/// @brief Temporary functors are not allowed (they would dangle).
#if _MSTD_HAS_CXX20
			template<class Functor>
			requires (is_valid_functor_v<Functor, true>)
#else
			template<class Functor, std::enable_if_t<is_valid_functor_v<Functor, true>, bool> = true>
#endif
			base_function_view& operator=(Functor&& functor) noexcept = _MSTD_DELETE("a temporary functor would dangle");
#pragma endregion

			/// @brief Empties the view.
			_MSTD_CONSTEXPR_VOID_CAST void reset() noexcept {
				_storage = {};
				_invoker = nullptr;
			}

			/// @brief Calls the stored callable (asserts in debug builds that the view is not empty).
			_MSTD_CONSTEXPR_VOID_CAST Ret invoke(Args... args) const noexcept(is_noexcept_function_v<F>) {
				assert(_invoker != nullptr && "function_view: call of an empty view");
				return _invoker(_storage, std::forward<Args>(args)...);
			}

			/// @brief Same as invoke().
			_MSTD_CONSTEXPR_VOID_CAST Ret operator()(Args... args) const noexcept(is_noexcept_function_v<F>) {
				return invoke(std::forward<Args>(args)...);
			}

			/// @brief True if the view is not empty.
			[[nodiscard]] _MSTD_CONSTEXPR_VOID_CAST explicit operator bool() const noexcept { return _invoker != nullptr; }

			/// @brief True if the view is empty.
			[[nodiscard]] _MSTD_CONSTEXPR_VOID_CAST bool operator!() const noexcept { return _invoker == nullptr; }

			/// @brief True if both views store the same callable (MSVC /OPT:ICF merges functions with identical code, then
			/// views of such different functions compare equal too). A view created from a view with another signature (const,
			/// noexcept) differs from the ones created directly.
			[[nodiscard]] _MSTD_CONSTEXPR_VOID_CAST bool operator==(const base_function_view& other) const noexcept {
					if (_invoker != other._invoker) { return false; }

					if (_invoker == nullptr) { return true; }

					// in constant evaluation only functors and member functions (object_ptr) can be stored
					if (_MSTD_IS_CONSTANT_EVALUATED_VOID_CAST()) { return _storage.object_ptr == other._storage.object_ptr; }

				return std::memcmp(&_storage, &other._storage, sizeof(_storage)) == 0;
			}

			/// @brief Negation of operator==.
			[[nodiscard]] _MSTD_CONSTEXPR_VOID_CAST bool operator!=(const base_function_view& other) const noexcept
#if _MSTD_HAS_CXX20
			  = default;
#else
			{
				return !operator==(other);
			}
#endif

			/// @brief True if the view is empty.
			[[nodiscard]] _MSTD_CONSTEXPR_VOID_CAST bool operator==(std::nullptr_t) const noexcept { return _invoker == nullptr; }

			/// @brief True if the view is not empty.
			[[nodiscard]] _MSTD_CONSTEXPR_VOID_CAST bool operator!=(std::nullptr_t) const noexcept { return _invoker != nullptr; }
		};

		/// @brief base_function_view for function type F.
		template<class F>
		using base_function_view_t = base_function_view<F, function_return_t<F>, function_args_t<F>>;

		/// @brief True if F is a function type usable in function_view (const allowed, no volatile or ref qualifiers).
		template<class F>
		inline constexpr bool is_valid_function_view_function_v =
		  mstd::is_function_v<F> && !is_volatile_function_v<F> && !is_parent_ref_function_v<F> && !is_parent_moved_function_v<F>;

#if _MSTD_HAS_CXX20
		/// @brief Concept of is_valid_function_view_function_v (C++20).
		template<class F> concept valid_function_view_function = is_valid_function_view_function_v<F>;
#endif
	} // namespace utils

/**
 * @brief Non-owning, trivially copyable reference to a free function, member function or functor.
 *
 * The referenced object (functor or parent) has to outlive the view. Like std::function_ref of C++26, but it can be
 * empty, compared and reassigned.
 * @tparam F function type, e.g. int(float), void(int) noexcept or int(int) const (the functor or parent is called as
 * const)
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
		_MSTD_CONSTEXPR_VOID_CAST function_view(std::nullptr_t) noexcept : _base(nullptr) {}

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
		requires (!std::is_same_v<remove_cvref_t<Func>, function_view> && can_be_noexcept_v<remove_cvref_t<Func>> &&
				  std::is_constructible_v<_base, Func&>)
#else
		template<class Func, std::enable_if_t<!std::is_same_v<remove_cvref_t<Func>, function_view> &&
												can_be_noexcept_v<remove_cvref_t<Func>> && std::is_constructible_v<_base, Func&>,
							   bool> = true>
#endif
		_MSTD_CONSTEXPR_VOID_CAST function_view(Func&& func) noexcept : _base(func) {
		}

		/// @brief View of MemberFunc called on parent (const for a const member function).
#if _MSTD_HAS_CXX20
		template<auto MemberFunc>
		requires (can_be_noexcept_v<decltype(MemberFunc)> &&
				  std::is_constructible_v<_base, member_t<MemberFunc>, utils::member_parent_t<MemberFunc>*>)
#else
		template<auto MemberFunc,
		  std::enable_if_t<can_be_noexcept_v<decltype(MemberFunc)> &&
							 std::is_constructible_v<_base, member_t<MemberFunc>, utils::member_parent_t<MemberFunc>*>,
			bool> = true>
#endif
		_MSTD_CONSTEXPR_VOID_CAST function_view(const member_t<MemberFunc> tag,
		  utils::member_parent_t<MemberFunc>* parent) noexcept
			: _base(tag, parent) {
		}

		/// @brief View of MemberFunc called on parent (a reference, temporaries are not allowed).
#if _MSTD_HAS_CXX20
		template<auto MemberFunc>
		requires (can_be_noexcept_v<decltype(MemberFunc)> &&
				  std::is_constructible_v<_base, member_t<MemberFunc>, utils::member_parent_t<MemberFunc>&>)
#else
		template<auto MemberFunc,
		  std::enable_if_t<can_be_noexcept_v<decltype(MemberFunc)> &&
							 std::is_constructible_v<_base, member_t<MemberFunc>, utils::member_parent_t<MemberFunc>&>,
			bool> = true>
#endif
		_MSTD_CONSTEXPR_VOID_CAST function_view(const member_t<MemberFunc> tag,
		  utils::member_parent_t<MemberFunc>& parent) noexcept
			: _base(tag, parent) {
		}

		/// @brief Temporary parents are not allowed (they would dangle).
#if _MSTD_HAS_CXX20
		template<auto MemberFunc>
		requires (is_member_function_v<decltype(MemberFunc)>)
#else
		template<auto MemberFunc, std::enable_if_t<is_member_function_v<decltype(MemberFunc)>, bool> = true>
#endif
		function_view(member_t<MemberFunc>, std::remove_cv_t<utils::member_parent_t<MemberFunc>>&& parent) = _MSTD_DELETE(
		  "a temporary parent would dangle: pass a pointer or an lvalue"
		);

		/// @brief View of FreeFunc known at compile time, e.g. function_view<int(int)>(mstd::member<&function>).
#if _MSTD_HAS_CXX20
		template<auto FreeFunc>
		requires (is_free_function_v<decltype(FreeFunc)> && can_be_noexcept_v<decltype(FreeFunc)>)
#else
		template<auto FreeFunc,
		  std::enable_if_t<is_free_function_v<decltype(FreeFunc)> && can_be_noexcept_v<decltype(FreeFunc)>, bool> = true>
#endif
		_MSTD_CONSTEXPR_VOID_CAST function_view(const member_t<FreeFunc> tag) noexcept : _base(tag) {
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
	  FreeFunc&& free_func
	) noexcept {
		return free_func;
	}

/// @brief View of a functor (it has to outlive the view), the signature of its operator() is deduced.
#if _MSTD_HAS_CXX20
	template<class Functor>
	requires (is_functor_v<remove_cvref_t<Functor>>)
#else
	template<class Functor, std::enable_if_t<is_functor_v<remove_cvref_t<Functor>>, bool> = true>
#endif
	[[nodiscard]] _MSTD_CONSTEXPR_VOID_CAST function_view<utils::function_view_signature_t<remove_cvref_t<Functor>>>
	  make_function_view(Functor& functor) noexcept {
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
	void make_function_view(Functor&& functor) = _MSTD_DELETE("a temporary functor would dangle");

/// @brief View of the free function FreeFunc known at compile time, e.g. make_function_view<&function>().
#if _MSTD_HAS_CXX20
	template<auto FreeFunc>
	requires (is_free_function_v<decltype(FreeFunc)>)
#else
	template<auto FreeFunc, std::enable_if_t<is_free_function_v<decltype(FreeFunc)>, bool> = true>
#endif
	[[nodiscard]] _MSTD_CONSTEXPR_VOID_CAST function_view<utils::function_view_signature_t<decltype(FreeFunc)>>
	  make_function_view() noexcept {
		return member<FreeFunc>;
	}

/// @brief View of MemberFunc called on parent, e.g. make_function_view<&type::function>(&object).
#if _MSTD_HAS_CXX20
	template<auto MemberFunc>
	requires (is_member_function_v<decltype(MemberFunc)>)
#else
	template<auto MemberFunc, std::enable_if_t<is_member_function_v<decltype(MemberFunc)>, bool> = true>
#endif
	[[nodiscard]] _MSTD_CONSTEXPR_VOID_CAST function_view<utils::function_view_signature_t<decltype(MemberFunc)>>
	  make_function_view(utils::member_parent_t<MemberFunc>* parent) noexcept {
		return { member<MemberFunc>, parent };
	}

/// @brief Deduction guides (like std::function_ref): the signature of a free function or of a member function
/// (without cv and ref qualifiers, with noexcept).
/// @{
#if _MSTD_HAS_CXX20
	template<class FreeFunc>
	requires (std::is_function_v<FreeFunc>)
#else
	template<class FreeFunc, std::enable_if_t<std::is_function_v<FreeFunc>, bool> = true>
#endif
	function_view(FreeFunc*) -> function_view<utils::function_view_signature_t<FreeFunc>>;

	template<auto Func>
	function_view(member_t<Func>) -> function_view<utils::function_view_signature_t<decltype(Func)>>;

	template<auto MemberFunc, class Parent>
	function_view(member_t<MemberFunc>, Parent*) -> function_view<utils::function_view_signature_t<decltype(MemberFunc)>>;

	template<auto MemberFunc, class Parent>
	function_view(member_t<MemberFunc>, Parent&) -> function_view<utils::function_view_signature_t<decltype(MemberFunc)>>;
	/// @}
} // namespace mstd

/// @}

#endif

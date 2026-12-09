#pragma once

#include <tuple>
#include <type_traits>
#include <optional>

template<typename T>
struct IsTupleImpl : std::false_type {};

template<typename... Args>
struct IsTupleImpl<std::tuple<Args...>> : std::true_type {};

template<typename T>
concept Tuple = IsTupleImpl<std::remove_cvref_t<T>>::value;

template<typename C>
concept PushBackable = requires(C c, typename C::value_type && v) {
	c.push_back(std::forward<typename C::value_type>(v));
};

template<typename C>
concept Insertable = requires(C c, typename C::value_type && v) {
	c.insert(std::forward<typename C::value_type>(v));
};

template<typename C>
concept Appendable = PushBackable<C> || Insertable<C>;

template<typename... Args>
inline constexpr bool AlwaysTrue = true;

template<typename... Args>
inline constexpr bool AlwaysFalse = false;

template<typename T>
struct IsOptionalImpl : std::false_type {};

template<typename T>
struct IsOptionalImpl<std::optional<T>> : std::true_type {};

template<typename T>
concept Optional = IsOptionalImpl<std::remove_cvref_t<T>>::value;

template<typename T>
struct TUnwrappedImpl {
	using Type = T;
};

template<typename T>
struct TUnwrappedImpl<std::optional<T>> {
	using Type = T;
};

template<typename T>
using TUnwrapped = TUnwrappedImpl<std::remove_cvref_t<T>>::Type;

template<typename T>
struct TFunctionTraits {};

template<typename T>
	requires requires { &std::remove_cvref_t<T>::operator(); }
struct TFunctionTraits<T> : public TFunctionTraits<decltype(&std::remove_cvref_t<T>::operator())> {};

template<typename R, typename... Args>
struct TFunctionTraits<R(Args...)> {
	using TResultType = R;
	using TArgsTuple = std::tuple<Args...>;
	static constexpr size_t Arity = sizeof...(Args);

	template<size_t N>
	using TArgType = typename std::tuple_element_t<N, TArgsTuple>;
};

template<typename R, typename... Args>
struct TFunctionTraits<R(*)(Args...)> : public TFunctionTraits<R(Args...)> {};

template<typename C, typename R, typename... Args>
struct TFunctionTraits<R(C::*)(Args...) const> : public TFunctionTraits<R(Args...)> {};

template<typename C, typename R, typename... Args>
struct TFunctionTraits<R(C::*)(Args...)> : public TFunctionTraits<R(Args...)> {};

template<typename Func>
using TFuncRes = typename TFunctionTraits<std::remove_cvref_t<Func>>::TResultType;

template<typename Func>
	requires(TFunctionTraits<std::remove_cvref_t<Func>>::Arity > 0)
using TFuncArg = std::conditional_t<
	TFunctionTraits<std::remove_cvref_t<Func>>::Arity == 1,
	typename TFunctionTraits<std::remove_cvref_t<Func>>::template TArgType<0>,
	typename TFunctionTraits<std::remove_cvref_t<Func>>::TArgsTuple
>;

template <typename T>
concept IsFunction = requires {
	typename TFunctionTraits<std::remove_cvref_t<T>>::TResultType;
};

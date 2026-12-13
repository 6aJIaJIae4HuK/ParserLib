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

template<typename T>
using TTupledType = std::conditional_t<Tuple<T>, T, std::tuple<T>>;

template<typename... Ts>
using TFlattenTuple = decltype(std::tuple_cat(std::declval<TTupledType<Ts>>()...));

template<typename T>
concept FlatTuple = Tuple<T> && []<size_t... Is>(std::index_sequence<Is...>) {
	return (!Tuple<std::tuple_element_t<Is, std::remove_cvref_t<T>>> && ...);
}(std::make_index_sequence<std::tuple_size_v<std::remove_cvref_t<T>>>());

template<typename T>
concept EitherNonTupleOrFlatTuple = !Tuple<T> || FlatTuple<T>;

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
using TUnwrapped = typename TUnwrappedImpl<std::remove_cvref_t<T>>::Type;

template<typename T>
struct TFunctionTraits {};

template<typename T>
struct TCallOperatorTraits {};

template<typename C, typename R, typename... Args>
struct TCallOperatorTraits<R(C::*)(Args...) const> : TFunctionTraits<R(Args...)> {};

template<typename C, typename R, typename... Args>
struct TCallOperatorTraits<R(C::*)(Args...)> : TFunctionTraits<R(Args...)> {};

template<typename T>
	requires requires { &std::remove_cvref_t<T>::operator(); }
struct TFunctionTraits<T> : public TCallOperatorTraits<decltype(&std::remove_cvref_t<T>::operator())> {};

template<typename R, typename... Args>
struct TFunctionTraits<R(Args...)> {
	using TResultType = R;
	using TArgsTuple = std::tuple<std::remove_cvref_t<Args>...>;
	static constexpr size_t Arity = sizeof...(Args);

	template<size_t N>
	using TArgType = typename std::tuple_element_t<N, TArgsTuple>;
};

template<typename R, typename... Args>
struct TFunctionTraits<R(*)(Args...)> : public TFunctionTraits<R(Args...)> {};

template<typename R, typename... Args>
struct TFunctionTraits<R(&)(Args...)> : public TFunctionTraits<R(Args...)> {};

template<typename C, typename R, typename... Args>
struct TFunctionTraits<R(C::*)(Args...) const> {
	using TResultType = R;
	using TArgsTuple = std::tuple<C, std::remove_cvref_t<Args>...>;
	static constexpr size_t Arity = sizeof...(Args) + 1;

	template<size_t N>
	using TArgType = typename std::tuple_element_t<N, TArgsTuple>;
};

template<typename C, typename R, typename... Args>
struct TFunctionTraits<R(C::*)(Args...)> {
	using TResultType = R;
	using TArgsTuple = std::tuple<C, std::remove_cvref_t<Args>...>;
	static constexpr size_t Arity = sizeof...(Args) + 1;

	template<size_t N>
	using TArgType = typename std::tuple_element_t<N, TArgsTuple>;
};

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

template<typename Func>
	requires(IsFunction<Func>)
decltype(auto) Wrap(Func&& func) {
	return [func = std::forward<Func>(func)](TFuncArg<Func> args) -> decltype(auto) {
		if constexpr (Tuple<TFuncArg<Func>>) {
			return std::apply(func, std::move(args));
		} else {
			return std::invoke(func, std::move(args));
		}
	};
}

template<typename Func>
using TWrappedFunc = decltype(Wrap(std::declval<Func>()));

template<typename Func>
using TTransformSrc = TFuncArg<Func>;

template<typename Func>
using TTransformDst = TUnwrapped<TFuncRes<TWrappedFunc<Func>>>;

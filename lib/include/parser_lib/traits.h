#pragma once

#include <tuple>
#include <type_traits>
#include <optional>
#include <variant>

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

template<typename T>
struct TIsVariantImpl : std::false_type {};

template<typename... Ts>
struct TIsVariantImpl<std::variant<Ts...>> : std::true_type {};

template<typename T>
concept Variant = TIsVariantImpl<std::remove_cvref_t<T>>::value;

template<typename T>
using TVaredType = std::conditional_t<Variant<T>, std::remove_cvref_t<T>, std::variant<std::remove_cvref_t<T>>>;

template<typename T>
concept FlatVariant = Variant<T> && []<size_t... Is>(std::index_sequence<Is...>) {
	return (!Variant<std::variant_alternative_t<Is, std::remove_cvref_t<T>>> && ...);
}(std::make_index_sequence<std::variant_size_v<std::remove_cvref_t<T>>>());

template<typename T, typename... Ts>
inline constexpr size_t CountOfT = (size_t(std::is_same_v<std::remove_cvref_t<T>, std::remove_cvref_t<Ts>>) + ... + 0);

template<FlatVariant T>
struct TIsUniqueVariantImpl;

template<typename T>
concept UniqueVariant = FlatVariant<T> && TIsUniqueVariantImpl<T>::value;

template<typename T>
struct TIsUniqueVariantImpl<std::variant<T>> : std::true_type {};

template<typename T, typename... Ts>
struct TIsUniqueVariantImpl<std::variant<T, Ts...>> : std::bool_constant<UniqueVariant<std::variant<Ts...>> && CountOfT<T, Ts...> == 0> {};

template<typename T>
concept EitherNonVariantOrFlatVariant = !Variant<T> || FlatVariant<T>;

template<typename T>
concept EitherNonVariantOrUniqueVariant = !Variant<T> || UniqueVariant<T>;

template<FlatVariant T1, FlatVariant T2>
struct TCombineVariantsImpl {};

template<typename... Ts, typename... Vs>
struct TCombineVariantsImpl<std::variant<Ts...>, std::variant<Vs...>> {
	using Type = std::variant<Ts..., Vs...>;
};

template<EitherNonVariantOrFlatVariant T1, EitherNonVariantOrFlatVariant T2>
using TCombineVariants = typename TCombineVariantsImpl<TVaredType<T1>, TVaredType<T2>>::Type;

template<EitherNonVariantOrUniqueVariant... Ts>
struct TUniqueVariantImpl;

template<EitherNonVariantOrUniqueVariant... Ts>
using TUniqueVariant = typename TUniqueVariantImpl<Ts...>::Type;

template<typename T>
	requires(!Variant<T>)
struct TUniqueVariantImpl<T> {
	using Type = T;
};

template<EitherNonVariantOrUniqueVariant T, EitherNonVariantOrUniqueVariant... Ts>
	requires(!Variant<T>)
struct TUniqueVariantImpl<T, Ts...> {
private:
	using U = TUniqueVariant<Ts...>;
	using C = TCombineVariants<T, U>;
public:
	using Type = std::conditional_t<UniqueVariant<C>, C, U>;
}; 

template<typename T, EitherNonVariantOrUniqueVariant... Ts>
	requires(!Variant<T>)
struct TUniqueVariantImpl<std::variant<T>, Ts...> {
private:
	using U = TUniqueVariant<Ts...>;
	using C = TCombineVariants<T, U>;
public:
	using Type = std::conditional_t<UniqueVariant<C>, C, U>;
};

template<typename T, typename... Ts, EitherNonVariantOrUniqueVariant... Us>
	requires(!Variant<T> && (!Variant<Ts> && ...))
struct TUniqueVariantImpl<std::variant<T, Ts...>, Us...> {
private:
	using U = TUniqueVariant<Us...>;
	using C = TCombineVariants<T, U>;
	using V = std::variant<Ts...>;
public:
	using Type = std::conditional_t<
		UniqueVariant<C>,
		TUniqueVariant<V, T, U>,
		TUniqueVariant<V, U>
	>;
};

static_assert(std::is_same_v<TUniqueVariant<int>, int>);
static_assert(std::is_same_v<TUniqueVariant<int, int>, int>);
static_assert(std::is_same_v<TUniqueVariant<int, double, int>, std::variant<double, int>>);
static_assert(UniqueVariant<std::variant<int, double>>);
static_assert(std::is_same_v<TCombineVariants<int, int>, std::variant<int, int>>);
static_assert(!UniqueVariant<std::variant<int, int>>);
static_assert(!UniqueVariant<TCombineVariants<int, int>>);
static_assert(std::is_same_v<TCombineVariants<std::variant<double>, int>, std::variant<double, int>>);
static_assert(std::is_same_v<TUniqueVariant<std::variant<double>, int>, std::variant<double, int>>);
static_assert(std::is_same_v<TUniqueVariant<std::variant<int, double>, int>, std::variant<double, int>>);
// static_assert(UniqueVariant<TUniqueVariant<std::variant<int, double>, std::variant<float, int>>>);
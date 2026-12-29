#pragma once

#include <tuple>
#include <type_traits>
#include <optional>
#include <variant>
#include <functional>

template<typename T>
struct IsTupleImpl : std::false_type {};

template<typename... Args>
struct IsTupleImpl<std::tuple<Args...>> : std::true_type {};

template<typename T>
concept Tuple = IsTupleImpl<std::remove_cvref_t<T>>::value;

template<typename T>
concept NonTuple = !Tuple<T>;

template<typename T>
using TTupledType = std::conditional_t<Tuple<T>, T, std::tuple<T>>;

template<typename T>
struct IsFlatTupleImpl : std::false_type {};

template<typename... Args>
struct IsFlatTupleImpl<std::tuple<Args...>>
	: std::bool_constant<(NonTuple<Args> && ...)> {
};

template<typename T>
concept FlatTuple = IsFlatTupleImpl<std::remove_cvref_t<T>>::value;

template<typename T>
concept EitherNonTupleOrFlatTuple = NonTuple<T> || FlatTuple<T>;

template<EitherNonTupleOrFlatTuple T>
decltype(auto) AsTuple(T&& t) {
	if constexpr (Tuple<T>) {
		return std::apply([](auto&&... elems) -> decltype(auto) {
			return std::forward_as_tuple(std::forward<decltype(elems)>(elems)...);
		}, std::forward<T>(t));
	} else {
		return std::forward_as_tuple(std::forward<T>(t));
	}
}

template<NonTuple T>
T&& DoFlatTuple(T&& t) {
	return std::forward<T>(t);
}

template<EitherNonTupleOrFlatTuple... Ts>
	requires(sizeof...(Ts) > 1 || (sizeof...(Ts) == 1 && (FlatTuple<Ts> && ...)))
decltype(auto) DoFlatTuple(Ts&&... ts) {
	auto cat = std::tuple_cat(AsTuple(std::forward<Ts>(ts))...);
	if constexpr (std::tuple_size_v<decltype(cat)> == 1) {
		return std::get<0>(std::move(cat));
	} else {
		return cat;
	}
}

template<EitherNonTupleOrFlatTuple... Ts>
using TFlattenTuple = decltype(DoFlatTuple(std::declval<Ts>()...));

static_assert(std::is_same_v<TFlattenTuple<char>, char&&>);
static_assert(std::is_same_v<TFlattenTuple<char, char>, std::tuple<char&&, char&&>>);
static_assert(std::is_same_v<TFlattenTuple<std::tuple<char&&, char&&>, char>, std::tuple<char&&, char&&, char&&>>);

template<size_t Idx>
struct TTupleItemGetterTag {};

template<size_t Idx>
static const TTupleItemGetterTag<Idx> GetItem;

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
concept Predicate = IsFunction<Func> && std::is_same_v<TFuncRes<Func>, bool>;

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
concept NotVariant = !Variant<T>;

template<typename T>
using TVaredType = std::conditional_t<Variant<T>, std::remove_cvref_t<T>, std::variant<std::remove_cvref_t<T>>>;

template<typename T>
inline constexpr bool IsFlatVariantImpl = false;

template<typename... Ts>
inline constexpr bool IsFlatVariantImpl<std::variant<Ts...>> = (NotVariant<Ts> && ...);

template<typename T>
concept FlatVariant = Variant<T> && IsFlatVariantImpl<std::remove_cvref_t<T>>;

template<typename T, typename... Ts>
inline constexpr size_t CountOfT = (size_t(std::is_same_v<std::remove_cvref_t<T>, std::remove_cvref_t<Ts>>) + ... + 0);

template<typename T, typename... Ts>
inline constexpr bool IsUniqueInTypes = (CountOfT<T, Ts...> == 1);

template<typename T>
struct TIsUniqueVariantImpl : public std::false_type {};

template<typename... Ts>
struct TIsUniqueVariantImpl<std::variant<Ts...>> : public std::bool_constant<(IsUniqueInTypes<Ts, Ts...> && ...)> {};

template<typename T>
concept UniqueVariant = FlatVariant<T> && TIsUniqueVariantImpl<T>::value;

template<typename T>
concept EitherNonVariantOrFlatVariant = NotVariant<T> || FlatVariant<T>;

template<typename T>
concept EitherNonVariantOrUniqueVariant = NotVariant<T> || UniqueVariant<T>;

template<UniqueVariant T, UniqueVariant V>
struct TUniqueMergeImpl {};

template<typename... Ts, NotVariant V>
struct TUniqueMergeImpl<std::variant<Ts...>, std::variant<V>> {
	using Type = std::conditional_t<
		IsUniqueInTypes<V, V, Ts...>,
		std::variant<Ts..., V>,
		std::variant<Ts...>
	>;
};

template<typename... Ts, NotVariant V1, NotVariant V2, NotVariant... Vs>
struct TUniqueMergeImpl<std::variant<Ts...>, std::variant<V1, V2, Vs...>> : public TUniqueMergeImpl<typename TUniqueMergeImpl<std::variant<Ts...>, std::variant<V1>>::Type, std::variant<V2, Vs...>> {};

template<EitherNonVariantOrUniqueVariant T, EitherNonVariantOrUniqueVariant V>
using TUniqueMerge = typename TUniqueMergeImpl<TVaredType<T>, TVaredType<V>>::Type;

template<EitherNonVariantOrUniqueVariant... Ts>
struct TUniqueVariantImpl;

template<NotVariant T>
struct TUniqueVariantImpl<T> {
	using Type = T;
};

template<UniqueVariant T>
struct TUniqueVariantImpl<T> {
	using Type = std::conditional_t<std::variant_size_v<T> == 1, std::variant_alternative_t<0, T>, T>;
};

template<EitherNonVariantOrUniqueVariant T1, EitherNonVariantOrUniqueVariant T2, EitherNonVariantOrUniqueVariant... Ts>
struct TUniqueVariantImpl<T1, T2, Ts...> {
	using Type = typename TUniqueVariantImpl<TUniqueMerge<T1, T2>, Ts...>::Type;
};

template<EitherNonVariantOrUniqueVariant... Ts>
using TUniqueVariant = typename TUniqueVariantImpl<Ts...>::Type;

static_assert(std::is_same_v<TUniqueVariant<int>, int>);
static_assert(std::is_same_v<TUniqueMerge<int, int>, std::variant<int>>);
static_assert(std::is_same_v<TUniqueVariant<int, int>, int>);
static_assert(std::is_same_v<TUniqueVariant<int, double, int>, std::variant<int, double>>);
static_assert(UniqueVariant<std::variant<int, double>>);
static_assert(!UniqueVariant<std::variant<int, int>>);
static_assert(std::is_same_v<TUniqueVariant<std::variant<double>, int>, std::variant<double, int>>);
static_assert(std::is_same_v<TUniqueVariant<std::variant<int, double>, int>, std::variant<int, double>>);
static_assert(UniqueVariant<TUniqueVariant<std::variant<int, double>, std::variant<float, int>>>);
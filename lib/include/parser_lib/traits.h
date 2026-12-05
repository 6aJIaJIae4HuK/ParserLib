#pragma once

#include <tuple>
#include <type_traits>
#include <functional>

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
inline constexpr bool AlwaysTrue = false;

template<typename... Args>
inline constexpr bool AlwaysFalse = false;

template<typename Func, typename Src>
	requires std::is_invocable_v<Func, Src>
using TFuncRes = std::remove_cvref_t<std::invoke_result_t<Func, Src&&>>;
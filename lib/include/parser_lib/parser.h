#pragma once

#include "traits.h"

#include <string_view>
#include <optional>
#include <memory>
#include <vector>

// Result of successful parsing
// Value - value (duh!)
// Remaining - what remains from parsed string
template<typename T>
struct TParseResult {
	T Value;
	std::string_view Remaining;
};

// Interface of parser
// Parser expected to be stateless, reusable
template<typename T>
	requires(!std::is_reference_v<T>)
class IParser {
public:
	using TValueType = T;

	using TResultType = TParseResult<T>;

	// Parsing given string
	// Would using words
	// "parse failed"            <=> !Parse(sv).has_value()
	// "parsed x and remains y"  <=> Parse(sv).has_value() && Parse(sv)->Value == x && Parse(sv)->Remaining == y
	// Holds invariant "String without remaining parses to same value" (except peeking parsers):
	//     given Parse(sv).has_value():
	//     sv == a + Parse(sv).Remaining => Parse(a).Value == Parse(sv) && Parse(a).Remaining == ""
	virtual std::optional<TResultType> Parse(std::string_view sv) const = 0;

	virtual ~IParser() = default;
};

template<typename T>
using TParserPtr = std::unique_ptr<IParser<T>>;

using TUnitType = std::tuple<>;

static constexpr TUnitType Unit = std::make_tuple();

// Parser doing nothing but pass
inline TParserPtr<TUnitType> Noop();

// Parser checks whether sv starts with char/chars
inline TParserPtr<TUnitType> StartsWith(char c);
inline TParserPtr<TUnitType> StartsWith(std::string_view sv);

// Parser consuming prefix char/chars
inline TParserPtr<char> Consume(char c);
inline TParserPtr<std::string_view> Consume(std::string_view sv);

// Parser consuming any char
inline TParserPtr<char> ConsumeAny();

// Parser consuming until first occurrence of c (excluding c)
inline TParserPtr<std::string_view> ConsumeUntil(char c);

// Parser consuming while condition is true
template<Predicate Func>
inline TParserPtr<std::string_view> ConsumeWhile(Func&& f);

// Parser consuming exactly x chars
inline TParserPtr<std::string_view> ConsumeExactly(size_t cnt);

// Parser which success only if there is nothing left from string
inline TParserPtr<TUnitType> Eof();

// Parser which can be parse empty
template<typename T>
inline TParserPtr<std::optional<T>> Maybe(TParserPtr<T> parser);

// Parser repeating consume multiple (maybe zero) times
template<Appendable Cont>
TParserPtr<Cont> Many(TParserPtr<typename Cont::value_type> parser);

// Overload for defaulting to std::vector<T>
template<typename T>
TParserPtr<std::vector<T>> Many(TParserPtr<T> parser);

// Parser repeating consume multiple (not zero) times
template<Appendable Cont>
TParserPtr<Cont> AtLeastOne(TParserPtr<typename Cont::value_type> parser);

// Overload for defaulting to std::vector<T>
template<typename T>
TParserPtr<std::vector<T>> AtLeastOne(TParserPtr<T> parser);

// Parser joined by sep
template<Appendable Cont>
TParserPtr<Cont> ParseJoined(TParserPtr<typename Cont::value_type> parser, std::string_view sep);

// Overload for defaulting to std::vector<T>
template<typename T>
TParserPtr<std::vector<T>> ParseJoined(TParserPtr<T> parser, std::string_view sep);

// Helper operator for transforming
// writing like parser >> func
// works for free functions, functor objects (lambdas as well), member functions
// Since >> is left-associative operator it can be used as parser >> func1 >> func2 >> ....
template<typename Func>
	requires(IsFunction<Func>)
TParserPtr<TTransformDst<Func>> operator>>(TParserPtr<TTransformSrc<Func>> parser, Func&& func);

template<size_t Idx, typename... Ts>
	requires(Idx < sizeof...(Ts))
TParserPtr<std::tuple_element_t<Idx, std::tuple<Ts...>>> operator>>(TParserPtr<std::tuple<Ts...>> parser, TTupleItemGetterTag<Idx> func);

// Sequence parser returns tuple of items
template<EitherNonTupleOrFlatTuple... Ts>
TParserPtr<TFlattenTuple<Ts...>> Seq(TParserPtr<Ts>... parsers);

// Helper operator for sequencing
// writing like parser1 * parser2
// can be used as p1 * p2 * p3 * p4 (result would be same as Seq(p1, p2, p3, p4))
template<EitherNonTupleOrFlatTuple T1, EitherNonTupleOrFlatTuple T2>
TParserPtr<TFlattenTuple<T1, T2>> operator*(TParserPtr<T1> parser1, TParserPtr<T2> parser2);

// Alternate parser returns variant
template<EitherNonVariantOrFlatVariant... Ts>
TParserPtr<TUniqueVariant<Ts...>> OneOf(TParserPtr<Ts>... parsers);

// Helper operator for alternatives
// writing like p1 + p2 + p3 + p4 (result would be same as OneOf(p1, p2, p3, p4))
template<EitherNonVariantOrFlatVariant T1, EitherNonVariantOrFlatVariant T2>
TParserPtr<TUniqueVariant<T1, T2>> operator+(TParserPtr<T1> parser1, TParserPtr<T2> parser2);

// Helper for lazy construction (useful for recursive grammars)
template<typename T, typename Func>
	requires(std::is_invocable_r_v<TParserPtr<T>, Func>)
TParserPtr<T> Lazy(Func&& func);

#include "symbol_parser.inl.h"
#include "many_parser.inl.h"
#include "transform_parser.inl.h"
#include "sequence_parser.inl.h"
#include "alternate_parser.inl.h"
#include "lazy_parser.inl.h"
#include "maybe_parser.inl.h"
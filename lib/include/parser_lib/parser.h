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
	static_assert(!Optional<T>);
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

// Parser consuming exactly x chars
inline TParserPtr<std::string_view> ConsumeExactly(size_t cnt);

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

// Transforming parser:
// If we have parser for Src and function Src -> Dst
// then we can construct parser for Dst
// If Dst is optional<T> then parser constructs for T
template<typename Dst, typename Func, typename Src>
	requires(std::is_invocable_r_v<Dst, Func, Src&&>)
TParserPtr<TUnwrapped<Dst>> Transform(TParserPtr<Src> parser, Func&& func);

// Transforming parser with auto deduce return type
template<typename Func, typename Src>
	requires(std::is_invocable_v<Func, Src>)
TParserPtr<TTransformedDst<Func, Src>> Transform(TParserPtr<Src> parser, Func&& func);

// Helper operator for transforming
// for writing like parser >>= func
template<typename Func, typename Src>
	requires(std::is_invocable_v<Func, Src>)
TParserPtr<TTransformedDst<Func, Src>> operator>>=(TParserPtr<Src> parser, Func&& func);

#include "symbol_parser.inl.h"
#include "many_parser.inl.h"
#include "transform_parser.inl.h"
